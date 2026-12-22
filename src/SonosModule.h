#pragma once
#include "OpenKNX.h"
#include "ChannelOwnerModule.h"
#include "LedFunctionSonosOnlineState.h"
#include "SonosApi.h"
#include "SonosDiscovery.h"
#include "SonosGroupNotification.h"
#include "SonosWebPage.h"
#if USE_ESP_ASNC_WEB_SERVER
#include <ESPAsyncWebServer.h>
#endif
#ifndef OPENKNX_DUALCORE
#error Sonos Module requires OPENKNX_DUALCORE
#endif
#ifndef OPENKNX_PING
#error "Sonos Module requires OPENKNX_PING"
#endif
class SonosChannel;
class ConsoleWriterStream;

class SonosModule : public SonosChannelOwnerModule
{
    ConsoleWriterStream* _debugWriter = nullptr;
    SonosApi _sonosApi;
    LedFunctionSonosOnlineState _statusLedSonosOnlineState;
    bool _channelSetupCalled = false;
    volatile bool _channelSetup1Called = false;
    bool _networkConnected = false;
    SonosDiscovery _discovery;
#ifdef ARDUINO_ARCH_ESP32
    SonosGroupNotification _groupNotification;
    uint32_t _loggedGroupSeq = 0;
    uint32_t _loggedRepeatSeq = 0;
    // Abläufe: Warteschlange der ausgelösten Abläufe (Index 0..14) und Zustand des laufenden
    static const uint8_t SeqQueueSize = 8;
    uint8_t _seqQueue[SeqQueueSize];
    uint8_t _seqQueueLength = 0;
    int8_t _seqRunning = -1;
    uint8_t _seqStep = 0;
    bool _seqStepStarted = false;
    uint32_t _seqStepStart = 0;
    uint32_t _seqWaitMs = 0;
    uint8_t _seqLastValue[SONSEQ_ChannelCount]; // 0, 1 oder 0xFF = noch kein Telegramm
    void triggerSequence(uint8_t sequenceIndex);
    void runSequences();
    void startSequenceStep(uint8_t sequenceIndex, uint8_t step);
#endif
#if defined(OPENKNX_WEBSERVER)
    SonosWebPage _webPage{*this};
#endif
  public:
    // Suche nach Lautsprechern im Netz, genutzt von Webseite und ETS-Inbetriebnahme
    SonosDiscovery& discovery() { return _discovery; }

    void setup() override;
    void setup1() override;

    const std::string name() override;
    const std::string version() override;
    void processInputKo(GroupObject &ko) override;
    void processBeforeRestart() override;
    void processBeforeTablesUnload() override;
    void showInformations() override;
    void savePower() override;
    bool restorePower() override;
    void loop() override;
    void loop1() override;
    void showHelp() override;
    bool processCommand(const std::string cmd, bool diagnoseKo) override;
    // Gegenstelle des ETS-Inbetriebnahmeskripts (SonosModule.script.js)
    bool processFunctionProperty(uint8_t objectIndex, uint8_t propertyId, uint8_t length, uint8_t *data, uint8_t *resultData, uint8_t &resultLength) override;
    SonosChannel* getChannel(uint8_t channelIndex);
#ifdef ARDUINO_ARCH_ESP32
    // Vom Webserver: ein Lautsprecher holt einen Klang ab
    void notificationFetched(uint32_t ip, size_t size) { _groupNotification.fetched(ip, size); }
    // URL und Lautstärke einer Benachrichtigung; false, wenn sie nicht verfügbar, suspendiert
    // oder ohne Webserver nicht abspielbar ist
    static bool notificationSource(uint8_t notificationNumber, std::string &url, uint8_t &volume);
#endif
    bool isInitialized();

  protected:
    OpenKNX::Channel* createChannel(uint8_t _channelIndex /* this parameter is used in macros, do not rename */) override; 
};

extern SonosModule openknxSonosModule;