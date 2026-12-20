#pragma once
#if defined(OPENKNX_WEBSERVER) && defined(ARDUINO_ARCH_ESP32)
#include "knxprod.h"
#include <cstdint>
#include <string>

class SonosModule;

namespace OpenKNX
{
    namespace Network
    {
        class WebRequest;
        class WebResponse;
    } // namespace Network
} // namespace OpenKNX

// Statusseite /son im WebInterface von OFM-Network: Zustand je Lautsprecher, Suche im Netz
// und zwei Testknöpfe. Live-Daten gehen über den gemeinsamen UI-Socket (Schlüssel "son").
class SonosWebPage
{
  public:
    explicit SonosWebPage(SonosModule &module)
        : _module(module) {}

    void setup();
    // Vom Modul-loop() aufgerufen: sendet geänderte Kanäle an offene Seiten.
    void loop();

  private:
    void handleStatus(OpenKNX::Network::WebRequest &req, OpenKNX::Network::WebResponse &res);
    void handleScan(OpenKNX::Network::WebRequest &req, OpenKNX::Network::WebResponse &res);
    void handleCommand(OpenKNX::Network::WebRequest &req, OpenKNX::Network::WebResponse &res);
    // Ton für eine Benachrichtigung: Datei aus dem Dateisystem bzw. eingebauter Gong
    void handleMedia(OpenKNX::Network::WebRequest &req, OpenKNX::Network::WebResponse &res);
    void handleGong(OpenKNX::Network::WebRequest &req, OpenKNX::Network::WebResponse &res);
    std::string rowJson(uint8_t channelIndex);

    SonosModule &_module;
    uint32_t _sentSeq[SON_ChannelCount] = {};
    uint32_t _sentScanSeq = 0;
    uint32_t _lastSentMs = 0;
    volatile bool _sendAll = false;
};

#endif
