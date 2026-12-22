#ifdef ARDUINO_ARCH_ESP32
#include "SonosGroupNotification.h"
#include "SonosApi.h"
#include "WebSocketsClient.h"

// Die Lautsprecher holen den Klang wenige Millisekunden nach dem Befehl ab. Kommt so lange kein
// Abruf mehr, gilt er als ausgeblieben.
static const uint32_t FetchTimeoutMs = 1000;
// Der Webserver bedient einen Abruf nach dem anderen; vorsichtig geschätzte Übertragung in Byte je ms
static const uint32_t FetchBytesPerMs = 200;

bool SonosGroupNotification::start(const std::vector<IPAddress> &speakers, const std::string &url, uint8_t volume, bool ownServer)
{
    if (_busy || speakers.empty())
        return false;
    _speakers = speakers;
    _url = url;
    _volume = volume;
    _ownServer = ownServer;
    _running = true;
    _busy = true;
    if (xTaskCreate(taskEntry, "SonosGroupNotify", 8192, this, 1, nullptr) != pdPASS)
    {
        _running = false;
        _busy = false;
        return false;
    }
    return true;
}

void SonosGroupNotification::taskEntry(void *self)
{
    ((SonosGroupNotification *)self)->run();
    ((SonosGroupNotification *)self)->_busy = false;
    vTaskDelete(nullptr);
}

void SonosGroupNotification::fetched(uint32_t ip, size_t size)
{
    if (!_busy || _fetchCount >= MaxFetches)
        return;
    _fetchedIp[_fetchCount] = ip;
    _fetchUntil = millis() + FetchTimeoutMs + size / FetchBytesPerMs;
    _fetchCount = _fetchCount + 1;
}

bool SonosGroupNotification::hasFetched(uint32_t ip) const
{
    for (uint8_t i = 0; i < _fetchCount; i++)
        if (_fetchedIp[i] == ip)
            return true;
    return false;
}

void SonosGroupNotification::run()
{
    const uint32_t started = millis();
    _fetchCount = 0;
    _fetchUntil = millis();
    std::vector<Target> targets;
    for (const IPAddress &ip : _speakers)
    {
        // blockiert kurz; deshalb hier im Task
        String uid = SonosSpeaker::getUID(ip);
        if (uid.length() > 0)
            targets.push_back({ip, uid});
    }
    targets = send(targets);

    _sent = (uint8_t)targets.size();
    _total = (uint8_t)_speakers.size();
    _durationMs = millis() - started;
    _seq = _seq + 1;
    _running = false;

    if (!_ownServer)
        return;
    targets = waitForFetch(targets);
    if (targets.empty())
        return;
    _repeated = (uint8_t)targets.size();
    send(targets);
    _missing = (uint8_t)waitForFetch(targets).size();
    _repeatSeq = _repeatSeq + 1;
}

// Verbindet alle Lautsprecher und schickt ihnen dann den Abspielbefehl. Liefert die, die ihn bekommen haben.
std::vector<SonosGroupNotification::Target> SonosGroupNotification::send(const std::vector<Target> &targets)
{
    const uint32_t started = millis();
    std::vector<WebSocketsClient *> connections;
    for (const Target &t : targets)
    {
        auto ws = new WebSocketsClient();
        ws->setExtraHeaders("X-Sonos-Api-Key: 123e4567-e89b-12d3-a456-426655440000");
        ws->beginSSL(t.ip.toString().c_str(), 1443, "/websocket/api", "", "v1.api.smartspeaker.audio");
        connections.push_back(ws);
    }

    // Verbindungen aufbauen: der TLS-Aufbau läuft je Lautsprecher etwa 0,5 s im ersten loop().
    // Wer bis zur Frist nicht verbunden ist, wird ausgelassen.
    const uint32_t deadline = 2000 + 1000 * (uint32_t)connections.size();
    while (millis() - started < deadline)
    {
        bool all = true;
        for (auto ws : connections)
        {
            if (!ws->isConnected())
            {
                ws->loop();
                all = all && ws->isConnected();
            }
        }
        if (all)
            break;
        delay(2);
    }

    // Abspielbefehl an alle verbundenen Lautsprecher, direkt hintereinander. Jede Verbindung wird sofort
    // nach ihrem Befehl geschlossen: die Lautsprecher holen den Klang gleich danach vom Webserver dieses
    // Geräts, und der ESP32 hat nur 16 Sockets (sonst bekommt nur der letzte Lautsprecher den Klang).
    std::vector<Target> sent;
    for (size_t i = 0; i < targets.size(); i++)
    {
        if (connections[i]->isConnected())
        {
            String text;
            text += "[{\"namespace\":\"audioClip:1\",\"command\":\"loadAudioClip\",\"playerId\":\"";
            text += targets[i].uid;
            text += "\",\"sessionId\":null,\"cmdId\":null},{\"name\": \"Sonos TS Notification\", \"appId\": \"openknx\", \"streamUrl\": \"";
            text += _url.c_str();
            text += "\", \"volume\":";
            text += _volume;
            text += "}]";
            if (connections[i]->sendTXT(text))
                sent.push_back(targets[i]);
        }
        delete connections[i];
    }
    return sent;
}

// Wartet, bis alle den Klang abholen oder keine Abrufe mehr kommen. Liefert die, die ihn nicht abgeholt haben.
std::vector<SonosGroupNotification::Target> SonosGroupNotification::waitForFetch(const std::vector<Target> &targets)
{
    const uint32_t started = millis();
    std::vector<Target> missing;
    while (true)
    {
        missing.clear();
        for (const Target &t : targets)
            if (!hasFetched((uint32_t)t.ip))
                missing.push_back(t);
        const uint32_t now = millis();
        if (missing.empty() || (now - started >= FetchTimeoutMs && (int32_t)(now - _fetchUntil) >= 0))
            break;
        delay(2);
    }
    return missing;
}
#endif
