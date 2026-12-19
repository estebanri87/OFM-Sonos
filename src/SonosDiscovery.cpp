#ifdef ARDUINO_ARCH_ESP32
#include "SonosDiscovery.h"
#include "NetworkModule.h"
#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <string>
#include <vector>

namespace
{
    const uint16_t SonosPort = 1400;
    const size_t MaxResponse = 96 * 1024; // GetZoneGroupState einer großen Anlage

    // Die vier Zeichen, die Sonos in Attributen und im eingebetteten XML maskiert.
    std::string unescapeXml(const std::string &in)
    {
        std::string out;
        out.reserve(in.size());
        for (size_t i = 0; i < in.size(); i++)
        {
            if (in[i] == '&')
            {
                if (in.compare(i, 4, "&lt;") == 0) { out += '<'; i += 3; continue; }
                if (in.compare(i, 4, "&gt;") == 0) { out += '>'; i += 3; continue; }
                if (in.compare(i, 6, "&quot;") == 0) { out += '"'; i += 5; continue; }
                if (in.compare(i, 6, "&apos;") == 0) { out += '\''; i += 5; continue; }
                if (in.compare(i, 5, "&amp;") == 0) { out += '&'; i += 4; continue; }
            }
            out += in[i];
        }
        return out;
    }

    // Wert von name="..." innerhalb eines Start-Tags
    std::string attribute(const std::string &tag, const char *name)
    {
        std::string key = std::string(" ") + name + "=\"";
        size_t a = tag.find(key);
        if (a == std::string::npos) return "";
        a += key.size();
        size_t e = tag.find('"', a);
        if (e == std::string::npos) return "";
        return unescapeXml(tag.substr(a, e - a));
    }

    // Inhalt von <name>...</name>
    std::string element(const std::string &xml, const char *name)
    {
        std::string open = std::string("<") + name + ">";
        size_t a = xml.find(open);
        if (a == std::string::npos) return "";
        a += open.size();
        size_t e = xml.find(std::string("</") + name + ">", a);
        if (e == std::string::npos) return "";
        return unescapeXml(xml.substr(a, e - a));
    }

    // Inhalt einer Antwort mit "Transfer-Encoding: chunked" zusammensetzen: entfernt die
    // Längenzeilen der Stücke, der Kopf bleibt stehen.
    void dechunk(std::string &response)
    {
        size_t headerEnd = response.find("\r\n\r\n");
        if (headerEnd == std::string::npos) return;
        std::string header = response.substr(0, headerEnd);
        for (char &c : header) c = (char)tolower((unsigned char)c);
        if (header.find("transfer-encoding: chunked") == std::string::npos) return;
        std::string body;
        size_t pos = headerEnd + 4;
        while (pos < response.size())
        {
            size_t lineEnd = response.find("\r\n", pos);
            if (lineEnd == std::string::npos) break;
            size_t size = strtoul(response.c_str() + pos, nullptr, 16);
            if (size == 0) break;
            pos = lineEnd + 2;
            if (pos + size > response.size()) size = response.size() - pos; // abgeschnittene Antwort
            body.append(response, pos, size);
            pos += size + 2; // Daten + CRLF
        }
        response.resize(headerEnd + 4);
        response += body;
    }

    // Blockierende HTTP-Anfrage an einen Lautsprecher; liefert die ganze Antwort (Kopf + Inhalt).
    bool httpRequest(IPAddress ip, const std::string &request, std::string &response, uint32_t timeoutMs)
    {
        WiFiClient client;
        if (!client.connect(ip, SonosPort, 2000)) return false;
        client.write((const uint8_t *)request.data(), request.size());
        response.clear();
        uint32_t last = millis();
        uint8_t buffer[512];
        while (millis() - last < timeoutMs && response.size() < MaxResponse)
        {
            int n = client.available();
            if (n > 0)
            {
                n = client.read(buffer, n > (int)sizeof(buffer) ? sizeof(buffer) : n);
                if (n > 0)
                {
                    response.append((const char *)buffer, n);
                    last = millis();
                }
            }
            else if (!client.connected())
                break;
            else
                delay(5);
        }
        client.stop();
        if (response.compare(0, 12, "HTTP/1.1 200") != 0) return false;
        dechunk(response);
        return true;
    }

    // SSDP: IP-Adressen aller Sonos-Geräte, die innerhalb von 2,5 s antworten
    std::vector<uint32_t> ssdpSearch()
    {
        std::vector<uint32_t> ips;
        WiFiUDP udp;
        if (!udp.begin(41900)) return ips;
        static const char search[] = "M-SEARCH * HTTP/1.1\r\n"
                                     "HOST: 239.255.255.250:1900\r\n"
                                     "MAN: \"ssdp:discover\"\r\n"
                                     "MX: 1\r\n"
                                     "ST: urn:schemas-upnp-org:device:ZonePlayer:1\r\n\r\n";
        const uint32_t start = millis();
        uint32_t lastSent = 0;
        uint8_t sent = 0;
        while (millis() - start < 2500)
        {
            // UDP kann verloren gehen: dreimal im Abstand von 400 ms fragen
            if (sent < 3 && (sent == 0 || millis() - lastSent > 400))
            {
                udp.beginPacket(IPAddress(239, 255, 255, 250), 1900);
                udp.write((const uint8_t *)search, sizeof(search) - 1);
                udp.endPacket();
                lastSent = millis();
                sent++;
            }
            if (udp.parsePacket() > 0)
            {
                char packet[400];
                int n = udp.read(packet, sizeof(packet) - 1);
                packet[n > 0 ? n : 0] = 0;
                uint32_t ip = udp.remoteIP();
                if (strstr(packet, "Sonos") != nullptr || strstr(packet, "ZonePlayer") != nullptr)
                {
                    bool known = false;
                    for (uint32_t k : ips) known = known || k == ip;
                    if (!known) ips.push_back(ip);
                }
            }
            else
                delay(10);
        }
        udp.stop();
        return ips;
    }

    void copyText(char *dst, size_t dstLen, const std::string &src)
    {
        size_t n = src.size() < dstLen - 1 ? src.size() : dstLen - 1;
        // kein halbes UTF-8-Zeichen am Ende stehen lassen
        while (n > 0 && ((uint8_t)src[n] & 0xC0) == 0x80) n--;
        memcpy(dst, src.data(), n);
        dst[n] = 0;
    }
} // namespace

bool SonosDiscovery::start()
{
    if (_running) return false;
    if (_mutex == nullptr) _mutex = xSemaphoreCreateMutex();
    if (!openknxNetwork.established())
    {
        _error = NoNetwork;
        _seq = _seq + 1;
        return true;
    }
    _running = true;
    _error = None;
    if (xTaskCreate(taskEntry, "SonosSearch", 8192, this, 1, nullptr) != pdPASS)
    {
        _running = false;
        _error = NoNetwork;
        _seq = _seq + 1;
    }
    return true;
}

void SonosDiscovery::taskEntry(void *self)
{
    ((SonosDiscovery *)self)->run();
    vTaskDelete(nullptr);
}

void SonosDiscovery::run()
{
    std::vector<SonosFoundSpeaker> found;
    Error error = None;
    std::vector<uint32_t> ips = ssdpSearch();
    if (ips.empty())
        error = NoSpeaker;
    else
    {
        error = NoTopology;
        static const char body[] = "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
                                   "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
                                   "<s:Body><u:GetZoneGroupState xmlns:u=\"urn:schemas-upnp-org:service:ZoneGroupTopology:1\"></u:GetZoneGroupState></s:Body></s:Envelope>";
        // Jeder Lautsprecher kennt die ganze Anlage; der erste, der antwortet, genügt.
        for (size_t i = 0; i < ips.size() && error != None; i++)
        {
            IPAddress seed(ips[i]);
            std::string request = "POST /ZoneGroupTopology/Control HTTP/1.1\r\nHost: " + std::string(seed.toString().c_str()) + ":1400\r\n"
                                  "Content-Type: text/xml; charset=\"utf-8\"\r\n"
                                  "SOAPACTION: \"urn:schemas-upnp-org:service:ZoneGroupTopology:1#GetZoneGroupState\"\r\n"
                                  "Connection: close\r\nContent-Length: " + std::to_string(sizeof(body) - 1) + "\r\n\r\n" + body;
            std::string response;
            if (!httpRequest(seed, request, response, 5000)) continue;
            // Die Anlage steckt als maskiertes XML im Element ZoneGroupState.
            std::string state = element(response, "ZoneGroupState");
            response.clear();
            response.shrink_to_fit();
            uint8_t group = 0;
            size_t g = 0;
            while ((g = state.find("<ZoneGroup ", g)) != std::string::npos)
            {
                size_t groupEnd = state.find("</ZoneGroup>", g);
                if (groupEnd == std::string::npos) break;
                size_t tagEnd = state.find('>', g);
                std::string coordinator = attribute(state.substr(g, tagEnd - g), "Coordinator");
                bool groupUsed = false;
                size_t m = g;
                while ((m = state.find("<ZoneGroupMember ", m)) != std::string::npos && m < groupEnd)
                {
                    size_t memberEnd = state.find('>', m);
                    std::string member = state.substr(m, memberEnd - m);
                    m = memberEnd;
                    // unsichtbar: zweiter Lautsprecher eines Stereopaars, Sub, Bridge
                    if (attribute(member, "Invisible") == "1") continue;
                    // Location="http://192.168.1.20:1400/xml/device_description.xml"
                    std::string location = attribute(member, "Location");
                    size_t a = location.find("//");
                    size_t e = location.find(':', a == std::string::npos ? 0 : a + 2);
                    IPAddress ip;
                    if (a == std::string::npos || e == std::string::npos || !ip.fromString(location.substr(a + 2, e - a - 2).c_str())) continue;
                    if (found.size() >= MaxSpeakers) break;
                    if (!groupUsed)
                    {
                        groupUsed = true;
                        group++;
                    }
                    SonosFoundSpeaker speaker;
                    speaker.ip = ip;
                    speaker.group = group;
                    speaker.coordinator = attribute(member, "UUID") == coordinator;
                    copyText(speaker.name, sizeof(speaker.name), attribute(member, "ZoneName"));
                    found.push_back(speaker);
                }
                g = groupEnd;
            }
            if (!found.empty()) error = None;
        }
        // Das Modell steht nur in der Gerätebeschreibung des einzelnen Lautsprechers.
        for (SonosFoundSpeaker &speaker : found)
        {
            IPAddress ip(speaker.ip);
            std::string request = "GET /xml/device_description.xml HTTP/1.1\r\nHost: " + std::string(ip.toString().c_str()) + ":1400\r\nConnection: close\r\n\r\n";
            std::string response;
            if (httpRequest(ip, request, response, 3000))
                copyText(speaker.model, sizeof(speaker.model), element(response, "modelName"));
        }
    }

    xSemaphoreTake(_mutex, portMAX_DELAY);
    _count = found.size();
    for (uint8_t i = 0; i < _count; i++) _found[i] = found[i];
    xSemaphoreGive(_mutex);
    _error = error;
    _running = false;
    _seq = _seq + 1;
}

uint8_t SonosDiscovery::count()
{
    return _count;
}

bool SonosDiscovery::get(uint8_t index, SonosFoundSpeaker &out)
{
    if (_mutex == nullptr) return false;
    bool ok = false;
    xSemaphoreTake(_mutex, portMAX_DELAY);
    if (index < _count)
    {
        out = _found[index];
        ok = true;
    }
    xSemaphoreGive(_mutex);
    return ok;
}

bool SonosDiscovery::nameOf(uint32_t ip, char *out, size_t outLen)
{
    if (_mutex == nullptr) return false;
    bool ok = false;
    xSemaphoreTake(_mutex, portMAX_DELAY);
    for (uint8_t i = 0; i < _count && !ok; i++)
    {
        if (_found[i].ip == ip)
        {
            strlcpy(out, _found[i].name, outLen);
            ok = true;
        }
    }
    xSemaphoreGive(_mutex);
    return ok;
}
#endif
