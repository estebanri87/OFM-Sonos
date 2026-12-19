#if defined(OPENKNX_WEBSERVER) && defined(ARDUINO_ARCH_ESP32)

#include "SonosWebPage.h"
#include "NetworkModule.h"
#include "OpenKNX/Network/Webserver/WebRequest.h"
#include "OpenKNX/Network/Webserver/WebResponse.h"
#include "OpenKNX/Network/Webserver/Webserver.h"
#include "SonosChannel.h"
#include "SonosDiscovery.h"
#include "SonosModule.h"

using namespace OpenKNX::Network;

namespace
{
    std::string htmlEscape(const std::string &s)
    {
        std::string r;
        r.reserve(s.size());
        for (char c : s)
        {
            switch (c)
            {
                case '&': r += "&amp;"; break;
                case '<': r += "&lt;"; break;
                case '>': r += "&gt;"; break;
                case '"': r += "&quot;"; break;
                case '\'': r += "&#39;"; break;
                default: r += c; break;
            }
        }
        return r;
    }

    std::string jsonEscape(const std::string &s)
    {
        std::string r;
        r.reserve(s.size());
        for (char c : s)
        {
            if (c == '"' || c == '\\') r += '\\';
            if ((uint8_t)c < 0x20) continue; // Steuerzeichen haben in der Anzeige nichts verloren
            r += c;
        }
        return r;
    }

    void sendHtml(WebResponse &res, const std::string &html)
    {
        res.setContentType("text/html; charset=UTF-8");
        res.setLayout(true);
        res.setActiveMenu("/son");
        res.send(html.c_str());
    }

    void sendBack(WebResponse &res, const char *message)
    {
        std::string html = "<div class='container'><meta http-equiv='refresh' content='1;url=/son'>";
        html += "<h1>Sonos</h1><p>" + std::string(message) + "</p><p><a href='/son'>Zurück</a></p></div>";
        sendHtml(res, html);
    }

    const char *playStateText(uint8_t playState)
    {
        switch (playState)
        {
            case SonosApiPlayState::Stopped: return "Gestoppt";
            case SonosApiPlayState::Transitioning: return "Wechselt";
            case SonosApiPlayState::Playing: return "Wiedergabe";
            case SonosApiPlayState::Paused_Playback: return "Pause";
            default: return "-";
        }
    }

    // Die Zellen einer Kanalzeile, die sich im Betrieb ändern. Dieselben Texte gehen als
    // HTML in die Seite und als JSON über den UI-Socket.
    struct RowText
    {
        std::string online, onlineClass, play, title, volume, group;
    };

    std::string ipText(uint32_t ip)
    {
        return std::string(IPAddress(ip).toString().c_str());
    }

    RowText rowText(SonosModule &module, SonosChannel &channel)
    {
        SonosChannelStatus s;
        channel.status(s);
        RowText t;
        t.online = s.online ? "online" : "offline";
        t.onlineClass = s.online ? "green" : "red";
        t.play = s.online ? playStateText(s.playState) : "-";
        t.title = s.online ? s.title : "";
        if (s.online && s.volumeKnown)
            t.volume = std::to_string(s.volume) + " %" + (s.mute ? " (stumm)" : "");
        else
            t.volume = "-";
        const uint32_t ownIp = channel.speakerIP();
        if (!s.online || s.coordinatorIp == 0)
            t.group = "-";
        else if (s.coordinatorIp == ownIp)
            t.group = "eigene";
        else
        {
            char name[33];
            t.group = "bei " + (module.discovery().nameOf(s.coordinatorIp, name, sizeof(name)) ? std::string(name) : ipText(s.coordinatorIp));
        }
        return t;
    }
} // namespace

void SonosWebPage::setup()
{
    openknxNetwork.webserver.addMenuItem("Sonos", "/son", 60);
    openknxNetwork.webserver.addRoute(WEB_GET, "/son", [this](WebRequest &req, WebResponse &res) { handleStatus(req, res); });
    openknxNetwork.webserver.addRoute(WEB_GET, "/son/scan", [this](WebRequest &req, WebResponse &res) { handleScan(req, res); });
    openknxNetwork.webserver.addRoute(WEB_GET, "/son/cmd", [this](WebRequest &req, WebResponse &res) { handleCommand(req, res); });
    // Neu verbundene Seite: alle Zeilen einmal senden. Hier nur merken, gesendet wird im loop().
    openknxNetwork.webserver.ui.receiveMessage([this](const char *key, const char *data, size_t len) {
        (void)data;
        (void)len;
        if (strcmp(key, "connect") == 0) _sendAll = true;
    });
}

std::string SonosWebPage::rowJson(uint8_t channelIndex)
{
    auto channel = (SonosChannel *)_module.getChannel(channelIndex);
    if (channel == nullptr) return "";
    RowText t = rowText(_module, *channel);
    std::string json = "{\"id\":\"c" + std::to_string(channelIndex + 1) + "\",\"f\":{";
    json += "\"on\":\"" + t.online + "\",\"ps\":\"" + t.play + "\",\"t\":\"" + jsonEscape(t.title) + "\",";
    json += "\"vol\":\"" + t.volume + "\",\"g\":\"" + jsonEscape(t.group) + "\"},";
    json += "\"c\":{\"on\":\"" + t.onlineClass + "\"}}";
    return json;
}

void SonosWebPage::loop()
{
    auto &webserver = openknxNetwork.webserver;
    SonosDiscovery &discovery = _module.discovery();
    if (!webserver.ui.hasClients())
    {
        _sentScanSeq = discovery.seq();
        return;
    }
    if (millis() - _lastSentMs < 500) return;
    _lastSentMs = millis();

    // Suche beendet: die Tabelle der gefundenen Lautsprecher baut der Server, also neu laden.
    if (_sentScanSeq != discovery.seq())
    {
        _sentScanSeq = discovery.seq();
        webserver.ui.sendMessage("son", "{\"reload\":1}");
        return;
    }
    const bool all = _sendAll;
    _sendAll = false;
    for (uint8_t i = 0; i < SON_ChannelCount; i++)
    {
        auto channel = (SonosChannel *)_module.getChannel(i);
        if (channel == nullptr) continue;
        const uint32_t seq = channel->statusSeq();
        if (!all && seq == _sentSeq[i]) continue;
        std::string json = rowJson(i);
        // Sendepuffer voll: beim nächsten Durchlauf weitermachen
        if (!webserver.txFits("son", json.size()))
        {
            if (all) _sendAll = true;
            return;
        }
        webserver.ui.sendMessage("son", json.c_str(), json.size());
        _sentSeq[i] = seq;
    }
}

void SonosWebPage::handleStatus(WebRequest &req, WebResponse &res)
{
    (void)req;
    SonosDiscovery &discovery = _module.discovery();
    std::string html = "<div class='container'><h1>Sonos</h1>";

    html += "<h2>Lautsprecher</h2>";
    if (!_module.isInitialized())
        html += "<p class='yellow'>Das Modul wartet auf das Netzwerk.</p>";
    html += "<table><thead><tr><th>Kanal</th><th>IP</th><th>Raum</th><th>Status</th><th>Wiedergabe</th><th>Titel</th>"
            "<th>Lautstärke</th><th>Gruppe</th><th>Test</th></tr></thead><tbody>";
    uint8_t shown = 0;
    for (uint8_t i = 0; i < SON_ChannelCount; i++)
    {
        auto channel = (SonosChannel *)_module.getChannel(i);
        if (channel == nullptr) continue;
        shown++;
        RowText t = rowText(_module, *channel);
        const uint32_t ip = channel->speakerIP();
        char room[33] = "";
        discovery.nameOf(ip, room, sizeof(room));
        const std::string n = std::to_string(i + 1);
        html += "<tr id='c" + n + "'><td>" + n + "</td><td>" + ipText(ip) + "</td><td>" + (room[0] ? htmlEscape(room) : "-") + "</td>";
        html += "<td data-f='on' class='" + t.onlineClass + "'>" + t.online + "</td>";
        html += "<td data-f='ps'>" + t.play + "</td><td data-f='t'>" + htmlEscape(t.title) + "</td>";
        html += "<td data-f='vol'>" + t.volume + "</td><td data-f='g'>" + htmlEscape(t.group) + "</td>";
        html += "<td><a href='/son/cmd?ch=" + n + "&amp;c=1'>Play/Pause</a> · <a href='/son/cmd?ch=" + n + "&amp;c=2'>Benachrichtigung</a></td></tr>";
    }
    if (shown == 0)
        html += "<tr><td colspan='9'>Kein Kanal aktiviert. Kanäle werden in der ETS auf dem Tab „Kanalauswahl“ aktiviert.</td></tr>";
    html += "</tbody></table>";
    html += "<p class='gray'>Der Raumname stammt aus der letzten Suche. Titel, Lautstärke und Gruppe erscheinen, sobald der Lautsprecher sie gemeldet hat.</p>";

    html += "<h2>Lautsprecher im Netz</h2>";
    if (discovery.running())
        // Selbst neu laden: endet die Suche, bevor der UI-Socket dieser Seite steht, käme die Nachricht dazu nie an.
        html += "<meta http-equiv='refresh' content='4;url=/son'><p class='yellow'>Suche läuft …</p>";
    else
    {
        html += "<p><a href='/son/scan'>Lautsprecher suchen</a></p>";
        switch (discovery.error())
        {
            case SonosDiscovery::NoNetwork: html += "<p class='red'>Keine Netzwerkverbindung.</p>"; break;
            case SonosDiscovery::NoSpeaker: html += "<p class='red'>Kein Lautsprecher hat geantwortet. Lautsprecher und Gerät müssen im selben Netz sein.</p>"; break;
            case SonosDiscovery::NoTopology: html += "<p class='red'>Lautsprecher gefunden, aber die Anlage ließ sich nicht abfragen.</p>"; break;
            default: break;
        }
    }
    const uint8_t count = discovery.count();
    if (count > 0)
    {
        html += "<table><thead><tr><th>Raum</th><th>Modell</th><th>IP</th><th>Gruppe</th><th>ETS</th></tr></thead><tbody>";
        for (uint8_t i = 0; i < count; i++)
        {
            SonosFoundSpeaker f;
            if (!discovery.get(i, f)) break;
            std::string ets = "<span class='yellow'>nicht konfiguriert</span>";
            for (uint8_t c = 0; c < SON_ChannelCount; c++)
            {
                auto channel = (SonosChannel *)_module.getChannel(c);
                if (channel != nullptr && (uint32_t)channel->speakerIP() == f.ip)
                {
                    ets = "<span class='green'>Kanal " + std::to_string(c + 1) + "</span>";
                    break;
                }
            }
            html += "<tr><td>" + htmlEscape(f.name) + "</td><td>" + htmlEscape(f.model) + "</td><td>" + ipText(f.ip) + "</td>";
            html += "<td>" + std::to_string(f.group) + (f.coordinator ? " (führt)" : "") + "</td><td>" + ets + "</td></tr>";
        }
        html += "</tbody></table>";
        // Kanäle, deren IP in der Anlage nicht vorkommt
        for (uint8_t c = 0; c < SON_ChannelCount; c++)
        {
            auto channel = (SonosChannel *)_module.getChannel(c);
            if (channel == nullptr) continue;
            char name[33];
            if (!discovery.nameOf(channel->speakerIP(), name, sizeof(name)))
                html += "<p class='red'>Kanal " + std::to_string(c + 1) + ": unter " + ipText(channel->speakerIP()) + " wurde kein Lautsprecher gefunden.</p>";
        }
    }

    // base.js wird mit defer geladen: OpenKNX gibt es erst ab DOMContentLoaded.
    html += "<script>document.addEventListener('DOMContentLoaded',function(){OpenKNX.on('son',function(d){"
            "var j=JSON.parse(d);if(j.reload){location.reload();return;}"
            "var r=document.getElementById(j.id);if(!r)return;"
            "for(var k in j.f){var c=r.querySelector('[data-f=\"'+k+'\"]');if(c){c.textContent=j.f[k];if(j.c&&j.c[k])c.className=j.c[k];}}"
            "});});</script>";
    html += "</div>";
    sendHtml(res, html);
}

void SonosWebPage::handleScan(WebRequest &req, WebResponse &res)
{
    (void)req;
    _module.discovery().start();
    sendBack(res, "Die Suche läuft und dauert einige Sekunden.");
}

void SonosWebPage::handleCommand(WebRequest &req, WebResponse &res)
{
    const int channelNumber = atoi(req.getQueryParam("ch").c_str());
    const int command = atoi(req.getQueryParam("c").c_str());
    SonosChannel *channel = nullptr;
    if (channelNumber >= 1 && channelNumber <= SON_ChannelCount)
        channel = (SonosChannel *)_module.getChannel(channelNumber - 1);
    if (channel == nullptr || (command != SonosChannel::WebTogglePause && command != SonosChannel::WebNotification))
    {
        sendBack(res, "Unbekannter Kanal oder Befehl.");
        return;
    }
    if (!channel->isOnline())
    {
        sendBack(res, "Der Lautsprecher ist offline.");
        return;
    }
    channel->requestWebCommand((SonosChannel::WebCommand)command);
    sendBack(res, "Der Befehl wurde an den Lautsprecher gegeben.");
}

#endif
