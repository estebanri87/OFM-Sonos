#include "SonosModule.h"
#include "SonosChannel.h"
#include "NetworkModule.h"
#include "WiFi.h"
#include "ConsoleWriterStream.h"
#include "OpenKNX/Charset.hpp"
#if defined(ARDUINO_ARCH_ESP32) && defined(BOARD_HAS_PSRAM)
#include <esp_heap_caps.h>
#include <mbedtls/platform.h>

// Benachrichtigungen laufen über TLS (Port 1443). mbedTLS legt seine Puffer im Framework nur im
// internen RAM an; dort ist nach dem Start kein ausreichend großer Block mehr frei
// ("SSL - Memory allocation failed"). Deshalb TLS-Speicher bevorzugt aus dem PSRAM nehmen,
// wie es ESP-IDF mit CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC vorsieht.
static void *sonosTlsCalloc(size_t n, size_t size)
{
    void *p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p != nullptr ? p : heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
#endif

const std::string SonosModule::name()
{
    return "Sonos.Module";
}

const std::string SonosModule::version()
{
    // hides the module in the version output on the console, because the firmware version is sufficient.
    return "";
}
SonosChannel *firstChannel = nullptr;

OpenKNX::Channel *SonosModule::createChannel(uint8_t _channelIndex /* this parameter is used in macros, do not rename */)
{
    if (ParamSON_CHSonosChannelUsage == PT_SONSonosChannelUsage::Disabled)
        return nullptr;
    if (ParamSON_CHChannelDisabled)
        return nullptr;

    auto channel = new SonosChannel(*this, _channelIndex, _sonosApi);
    if (firstChannel == nullptr)
        firstChannel = channel;
    return channel;
}


void SonosModule::setup()
{
#ifdef ARDUINO_ARCH_ESP32
    memset(_seqLastValue, 0xFF, sizeof(_seqLastValue));
#endif
#if defined(ARDUINO_ARCH_ESP32) && defined(BOARD_HAS_PSRAM)
    if (psramFound())
        mbedtls_platform_set_calloc_free(sonosTlsCalloc, heap_caps_free);
#endif
    _sonosApi.setErrorSerial(new ConsoleWriterStream("SonosAPI", true));
    _debugWriter = new ConsoleWriterStream("SonosAPI", false);
#ifdef OPENKNX_SONOS_DEBUG
    _sonosApi.setDebugSerial(_debugWriter);
#endif
    initialize(SON_ChannelCount);
   
    SonosChannelOwnerModule::setup();
    _channelSetupCalled = true;
#if defined(OPENKNX_WEBSERVER)
    _webPage.setup();
#endif
}

// ETS-Inbetriebnahme: 0x9E gehört Common, 0xA0 Logik/Netzwerk, 0xA1 SolarmanPV, 0xA2 IPCamera,
// 0xA3 HueGateway, 0xA4 GoodWe.
static const uint8_t FunctionObject = 0xA5;
static const uint8_t FunctionProperty = 1;

bool SonosModule::processFunctionProperty(uint8_t objectIndex, uint8_t propertyId, uint8_t length, uint8_t *data, uint8_t *resultData, uint8_t &resultLength)
{
    if (objectIndex != FunctionObject || propertyId != FunctionProperty || length < 1)
        return false;
    switch (data[0])
    {
        case 1: // Suche starten; sie läuft in einem eigenen Task, die ETS fragt den Stand ab
            _discovery.start();
            resultData[0] = 0;
            resultData[1] = 0;
            resultLength = 2;
            return true;
        case 2: // Status
            resultData[0] = 0;
            resultData[1] = _discovery.running() ? 0 : 1;
            resultData[2] = _discovery.error();
            resultData[3] = _discovery.count();
            resultLength = 4;
            return true;
        case 3: // einen gefundenen Lautsprecher abholen: IP, Gruppe, führt, Name, Modell
        {
            SonosFoundSpeaker found;
            if (length < 2 || !_discovery.get(data[1], found))
            {
                resultData[0] = 1;
                resultLength = 1;
                return true;
            }
            IPAddress ip(found.ip);
            uint8_t pos = 0;
            resultData[pos++] = 0;
            for (uint8_t i = 0; i < 4; i++)
                resultData[pos++] = ip[i];
            resultData[pos++] = found.group;
            resultData[pos++] = found.coordinator ? 1 : 0;
            const char *texts[] = {found.name, found.model};
            for (const char *text : texts)
            {
                uint8_t textLength = strlen(text);
                resultData[pos++] = textLength;
                memcpy(resultData + pos, text, textLength);
                pos += textLength;
            }
            resultLength = pos;
            return true;
        }
    }
    return false;
}

void SonosModule::setup1()
{
    SonosChannelOwnerModule::setup1();
}

#ifdef ARDUINO_ARCH_ESP32
bool SonosModule::notificationSource(uint8_t notificationNumber, std::string &url, uint8_t &volume)
{
    if (notificationNumber < 1 || notificationNumber > SONNOT_ChannelCount || notificationNumber > ParamSONNOT_NotificationCount)
        return false;
    auto _channelIndex = notificationNumber - 1;
    if (ParamSONNOT_NotificationSuspended)
        return false;
    url.clear();
    uint8_t source = ParamSONNOT_NotificationSource;
    if (source == 0)
        url = ParamSONNOT_NotificationUrlStr;
    else
    {
#ifdef OPENKNX_WEBSERVER
        // Datei bzw. Gong liefert der Webserver dieses Geräts; die Adresse mit der aktuellen IP
        // zusammensetzen, damit die Benachrichtigung auch nach einem IP-Wechsel funktioniert.
        url = std::string("http://") + openknxNetwork.localIP().toString().c_str();
        if (source == 2)
            url += "/son/gong?n=" + std::to_string(ParamSONNOT_NotificationGong + 1);
        else
        {
            // ETS-Text (ISO-8859-15) -> UTF-8 -> URL-kodiert
            std::string file = ParamSONNOT_NotificationFileStr;
            std::string utf8;
            OpenKNX::Charset::encodeUtf8(utf8, file.c_str(), file.size());
            url += "/son/media?f=";
            static const char hex[] = "0123456789ABCDEF";
            for (unsigned char c : utf8)
            {
                if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~' || c == '/')
                    url += (char)c;
                else
                {
                    url += '%';
                    url += hex[c >> 4];
                    url += hex[c & 0x0F];
                }
            }
        }
#else
        logError("Sonos.Module", "Benachrichtigung %d: Quelle Datei/Gong braucht den Webserver", notificationNumber);
        return false;
#endif
    }
    volume = ParamSONNOT_NotificationVolume;
    return true;
}

// Ablauf auslösen: in die Warteschlange, ausgeführt wird er in runSequences()
void SonosModule::triggerSequence(uint8_t sequenceIndex)
{
    for (uint8_t i = 0; i < _seqQueueLength; i++)
        if (_seqQueue[i] == sequenceIndex)
            return; // schon eingereiht
    if (_seqQueueLength >= SeqQueueSize)
    {
        logInfoP("Ablauf %d: Warteschlange voll, ignoriert", sequenceIndex + 1);
        return;
    }
    _seqQueue[_seqQueueLength++] = sequenceIndex;
}

// Schritt starten. Layout je Ablauf: Byte 0 Auslöser, Byte 1 Anzahl Schritte, je Schritt 4 Byte ab
// SONSEQ_SeqStep1Action: Aktion (Bit 7-4), Wert, Räume 1-8, Räume 9-15 (Raum 1 = Bit 7);
// bei "Warten" stehen in den Raum-Bytes Zeitbasis und Zeit wie im OGM-Common-Zeitmuster.
void SonosModule::startSequenceStep(uint8_t sequenceIndex, uint8_t step)
{
    static_assert(SONSEQ_SeqStep2Action - SONSEQ_SeqStep1Action == 4, "Layout der Ablauf-Schritte geändert");
    static_assert(SONSEQ_SeqStep1WaitTime == SONSEQ_SeqStep1Action + 2, "Layout der Ablauf-Schritte geändert");
    static_assert(SONSEQ_SeqStep1Room1 == SONSEQ_SeqStep1Action + 2 && SONSEQ_SeqStep1Room9 == SONSEQ_SeqStep1Room1 + 1 && SONSEQ_SeqStep1Room1Mask == 0x80, "Layout der Räume geändert");
    uint8_t _channelIndex = sequenceIndex;
    uint32_t base = SONSEQ_ParamCalcIndex(SONSEQ_SeqStep1Action + step * 4);
    uint8_t action = knx.paramByte(base) >> 4;
    uint8_t value = knx.paramByte(base + 1);
    uint16_t rooms = (knx.paramByte(base + 2) << 8) | knx.paramByte(base + 3);

    std::vector<SonosChannel *> channels;
    for (uint8_t r = 0; r < SON_ChannelCount && r < getNumberOfChannels(); r++)
    {
        if ((rooms & (0x8000 >> r)) == 0)
            continue;
        auto channel = getChannel(r);
        if (channel != nullptr)
            channels.push_back(channel);
    }
    if (channels.empty())
        return;
    if ((PT_SONSEQAction)action == PT_SONSEQAction::Sound)
    {
        std::string url;
        uint8_t volume;
        if (!notificationSource(value, url, volume))
        {
            logInfoP("Ablauf %d: Klang %d ist nicht verfügbar oder suspendiert", sequenceIndex + 1, value);
            return;
        }
        std::vector<IPAddress> speakers;
        for (auto channel : channels)
        {
            IPAddress ip = channel->speakerIP();
            bool known = false;
            for (auto &s : speakers)
                known = known || s == ip;
            if (!known)
                speakers.push_back(ip);
        }
        logDebugP("Ablauf %d, Schritt %d: Klang %d auf %d Lautsprechern", sequenceIndex + 1, step + 1, value, speakers.size());
        std::string own = std::string("http://") + openknxNetwork.localIP().toString().c_str() + "/son/";
        _groupNotification.start(speakers, url, volume, url.compare(0, own.size(), own) == 0);
        return;
    }
    for (auto channel : channels)
        channel->sequenceAction(action, value);
}

// Bearbeitet den laufenden Ablauf; einer nach dem anderen, Schritte nacheinander mit Wartezeit
void SonosModule::runSequences()
{
    if (_seqRunning < 0)
    {
        if (_seqQueueLength == 0)
            return;
        _seqRunning = _seqQueue[0];
        for (uint8_t i = 1; i < _seqQueueLength; i++)
            _seqQueue[i - 1] = _seqQueue[i];
        _seqQueueLength--;
        _seqStep = 0;
        _seqStepStarted = false;
        logDebugP("Ablauf %d startet", _seqRunning + 1);
    }
    if (!_seqStepStarted)
    {
        uint8_t _channelIndex = _seqRunning;
        if (_seqStep >= ParamSONSEQ_SeqStepCount)
        {
            _seqRunning = -1;
            return;
        }
        uint32_t base = SONSEQ_ParamCalcIndex(SONSEQ_SeqStep1Action + _seqStep * 4);
        auto action = (PT_SONSEQAction)(knx.paramByte(base) >> 4);
        if (action == PT_SONSEQAction::None)
        {
            _seqStep++;
            return;
        }
        // Klang: erst, wenn der vorige samt einer Wiederholung erledigt ist. Warten: zählt ab dem Start des
        // vorigen Klangs, nicht ab dem Beginn seines Verbindungsaufbaus.
        if ((action == PT_SONSEQAction::Sound && _groupNotification.busy()) ||
            (action == PT_SONSEQAction::Wait && _groupNotification.running()))
            return;
        _seqStepStarted = true;
        _seqStepStart = millis();
        _seqWaitMs = 0;
        if (action == PT_SONSEQAction::Wait)
            _seqWaitMs = paramDelay(knx.paramWord(base + 2));
        else
            startSequenceStep(_seqRunning, _seqStep);
        return;
    }
    if (millis() - _seqStepStart >= _seqWaitMs)
    {
        _seqStep++;
        _seqStepStarted = false;
    }
}
#endif

void SonosModule::processBeforeRestart()
{
}
void SonosModule::processBeforeTablesUnload()
{
}

void SonosModule::processInputKo(GroupObject &ko)
{
    // we have to check first, if external KO are used
    auto asap = ko.asap();
    switch (asap)
    {
            // case XXX:
            //     processInputKoDayNight(ko);
            //     break;

        default:
            break;
    }
#ifdef ARDUINO_ARCH_ESP32
    if (asap >= SONSEQ_KoBlockOffset && asap < SONSEQ_KoBlockOffset + SONSEQ_ChannelCount * SONSEQ_KoBlockSize)
    {
        uint8_t _channelIndex = (asap - SONSEQ_KoBlockOffset) / SONSEQ_KoBlockSize;
        if (_channelIndex >= ParamSONSEQ_SequenceCount || ParamSONSEQ_SeqSuspended)
            return;
        uint8_t value = ko.value(DPT_Switch) ? 1 : 0;
        uint8_t last = _seqLastValue[_channelIndex];
        _seqLastValue[_channelIndex] = value;
        if (value ? !ParamSONSEQ_SeqStartOn : !ParamSONSEQ_SeqStartOff)
            return;
        // Wiederholungsfilter wie im Logikmodul: gleicher Wert wie beim letzten Telegramm
        if (last == value)
        {
            auto filter = ParamSONSEQ_SeqRepeatFilter;
            if (filter == PT_SONSEQRepeatFilter::None ||
                (filter == PT_SONSEQRepeatFilter::OnlyOn && value == 0) ||
                (filter == PT_SONSEQRepeatFilter::OnlyOff && value == 1))
                return;
        }
        triggerSequence(_channelIndex);
        return;
    }
#endif
    SonosChannelOwnerModule::processInputKo(ko);
}

bool SonosModule::processCommand(const std::string cmd, bool diagnoseKo)
{
    if (cmd == "son debug")
    {
        _sonosApi.setDebugSerial(_debugWriter);
        return true;
    }
    if (cmd == "son nodebug")
    {
        _sonosApi.setDebugSerial(nullptr);
        return true;
    }
#ifdef ARDUINO_ARCH_ESP32
    if (cmd.rfind("son seq ", 0) == 0)
    {
        int sequence = atoi(cmd.substr(8).c_str());
        if (sequence >= 1 && sequence <= SONSEQ_ChannelCount)
            triggerSequence(sequence - 1);
        return true;
    }
#endif
    if (cmd == "son")
    {
        if (isInitialized())
        {
            for (uint8_t i = 0; i < getNumberOfChannels(); i++)
            {
                auto channel = (SonosChannel*) getChannel(i);
                if (channel != nullptr)
                {
                    logInfoP("Channel %d: %s (%s)", i + 1, channel->speakerIP().toString().c_str(), channel->isOnline() ? "online" : "offline");
                }
                else
                {
                    logInfoP("Channel %d: disabled", i + 1);
                }
            }
        }
        else
        {
            logInfoP("Not initialized");
        }
        return true;
    }
    if (cmd.rfind("son", 0) == 0)
    {
        auto channelString = cmd.substr(3);
        auto pos = channelString.find_first_of(' ');
        if (pos != std::string::npos && pos > 0)
        {
            auto channelNumberString = channelString.substr(0, pos);
            auto channel = atoi(channelNumberString.c_str());
            auto channelCmd = channelString.substr(pos + 1);
            if (channel < 1 || channel > getNumberOfChannels())
            {
                logInfoP("Channel not %d found\r\n", channel);
                return true;
            }
            auto sonosChannel = (SonosChannel*) getChannel(channel - 1);
            if (sonosChannel == nullptr)
            {
                logInfoP("Channel not %d activated\r\n", channel);
                return true;
            }
            return sonosChannel->processCommand(channelCmd, diagnoseKo);
        }
    }
    return false;
}

void SonosModule::showHelp()
{
    openknx.console.printHelpLine("son", "Show sonos channels");
    openknx.console.printHelpLine("son seq <N>", "Run sequence (Ablauf) N");
    openknx.console.printHelpLine("son<CC> uid", "Show sonos UID of channel CC. i.e. son01 uid");
    openknx.console.printHelpLine("son<CC> vol", "Show volume of channel CC. i.e. son01 vol");
    openknx.console.printHelpLine("son<CC> vol <XXX>", "Set volume of channel CC. i.e. son01 vol 17");
    openknx.console.printHelpLine("son<CC> treb", "Get trebl of channel CC. i.e. son01 treb");
    openknx.console.printHelpLine("son<CC> treb <X>", "Set treble (-10/10) of channel CC. i.e. son01 treb 0");
    openknx.console.printHelpLine("son<CC> bass", "Get bass of channel CC. i.e. son01 bass");
    openknx.console.printHelpLine("son<CC> bass <X>", "Set bass (-10/10) of channel CC. i.e. son01 bass 0");
    openknx.console.printHelpLine("son<CC> rvol <XXX>", "Set relative volume of channel CC. i.e. son01 rvol -1");
    openknx.console.printHelpLine("son<CC> ldn", "Show loudness state of channel CC. i.e. son01 ldn");
    openknx.console.printHelpLine("son<CC> ldn <X>", "Set loudness state of channel CC. i.e. son01 ldn 1");
    openknx.console.printHelpLine("son<CC> mute", "Show mute state of channel CC. i.e. son01 mute");
    openknx.console.printHelpLine("son<CC> mute <X>", "Set mute state of channel CC. i.e. son01 mute 1");
    openknx.console.printHelpLine("son<CC> gvol", "Show group volume of channel CC. i.e. son01 gvol");
    openknx.console.printHelpLine("son<CC> rgvol <XXX>", "Set relative group volume of channel CC. i.e. son01 rgvol -1");
    openknx.console.printHelpLine("son<CC> gvol <XXX>", "Set group volume of channel CC. i.e. son01 gvol 17");
    openknx.console.printHelpLine("son<CC> gmute", "Show group mute state of channel CC. i.e. son01 gmute");
    openknx.console.printHelpLine("son<CC> gmute <X>", "Set group mute state of channel CC. i.e. son01 gmute 1");
    openknx.console.printHelpLine("son<CC> track", "Show the track info of channel CC. i.e. son01 track");
    openknx.console.printHelpLine("son<CC> state", "Show the play state of channel CC. i.e. son01 state");
    openknx.console.printHelpLine("son<CC> src <S>", "Start playing of the source number S of channel CC. i.e. son01 src 1");
    openknx.console.printHelpLine("son<CC> play", "Start playing of the current media of channel CC. i.e. son01 play");
    openknx.console.printHelpLine("son<CC> pause", "Pause playing of channel CC. i.e. son01 pause");
    openknx.console.printHelpLine("son<CC> stop", "Stop playing of channel CC. i.e. son01 stop");
    openknx.console.printHelpLine("son<CC> next", "Channel CC go to next song. i.e. son01 next");
    openknx.console.printHelpLine("son<CC> prev", "Channel CC go to previous song. i.e. son01 prev");
    openknx.console.printHelpLine("son<CC> findc", "Find the coordinator of the Channel CC. i.e. son01 findc");
    openknx.console.printHelpLine("son<CC> findnpc", "Find next playing coordinator of the Channel CC. i.e. son01 findnpc");
    openknx.console.printHelpLine("son<CC> joinnext", "Join the Channel CC to the next playing group. i.e. son01 joinnext");
    openknx.console.printHelpLine("son<CC> dele <TT>", "The Channel CC delegates the coordination to channel TT. i.e. son01 dele 02");
    openknx.console.printHelpLine("son<CC> join <TT>", "The Channel CC join group of channel TT. i.e. son01 join 02");
    openknx.console.printHelpLine("son<CC> noti <N>", "The Channel CC plays the notification N. i.e. son01 noti 1");
    openknx.console.printHelpLine("son<CC> led", "Show led state of channel CC. i.e. son01 led");
    openknx.console.printHelpLine("son<CC> led <X>", "Set led state of channel CC. i.e. son01 led 1");
    openknx.console.printHelpLine("son<CC> pl <XXXXX>", "Start playing playlist named XX on channel CC. i.e. son01 pl best");
    openknx.console.printHelpLine("son debug", "Debug sonos api");
    openknx.console.printHelpLine("son nodebug", "Disable sonos api debug messages");
}

void SonosModule::showInformations()
{
}

void SonosModule::savePower()
{
}

bool SonosModule::restorePower()
{
    return true;
}

bool SonosModule::isInitialized()
{
    return _channelSetupCalled && _channelSetup1Called;
}

void SonosModule::loop()
{
    _statusLedSonosOnlineState.loop();
    _networkConnected = openknxNetwork.established();
    _sonosApi.setLANNetworkConnected(_networkConnected, openknxNetwork.localIP());
    // Do not call _sonosApi.loop(); the loop will be called for the speaker to handle deactivated channels
    if (!_networkConnected)
    {
        return;
    }
#ifdef ARDUINO_ARCH_ESP32
    if (_loggedGroupSeq != _groupNotification.seq())
    {
        _loggedGroupSeq = _groupNotification.seq();
        logInfoP("Benachrichtigung auf %d von %d Lautsprechern gestartet (%lu ms)", _groupNotification.sent(), _groupNotification.total(), (unsigned long)_groupNotification.durationMs());
    }
    if (_loggedRepeatSeq != _groupNotification.repeatSeq())
    {
        _loggedRepeatSeq = _groupNotification.repeatSeq();
        logInfoP("Klang nicht abgeholt: auf %d Lautsprechern wiederholt, danach fehlen %d", _groupNotification.repeated(), _groupNotification.missing());
    }
    runSequences();
#endif
    if (!_channelSetupCalled)
    {
        logInfoP("Network connected: %s", openknxNetwork.localIP().toString().c_str());
  
        SonosChannelOwnerModule::setup();
        _channelSetupCalled = true;
    }
    // if (webServer != nullptr)
    //     webServer->handleClient();
    if (!_channelSetup1Called)
    {
        return;
    }
    SonosChannelOwnerModule::loop();
#if defined(OPENKNX_WEBSERVER)
    _webPage.loop();
#endif
}

void SonosModule::loop1()
{
    bool connected = openknxNetwork.established();
    if (!connected)
        return;
    if (!_channelSetup1Called)
    {
        SonosChannelOwnerModule::setup1();
        _channelSetup1Called = true;
    }
    SonosChannelOwnerModule::loop1();
}

SonosChannel* SonosModule::getChannel(uint8_t channelIndex)
{
    return (SonosChannel*) SonosChannelOwnerModule::getChannel(channelIndex);
}

SonosModule openknxSonosModule;