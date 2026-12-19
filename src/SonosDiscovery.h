#pragma once
#ifdef ARDUINO_ARCH_ESP32
#include <Arduino.h>
#include <IPAddress.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

// Ein im Netz gefundener Lautsprecher (ein Raum; Stereopaare und Surround-Sets zählen als einer).
struct SonosFoundSpeaker
{
    uint32_t ip = 0;       // wie IPAddress::operator uint32_t
    char name[33] = "";    // Raumname aus der Sonos-App, UTF-8
    char model[25] = "";   // z.B. "Sonos One"
    uint8_t group = 0;     // laufende Nummer der Gruppe, ab 1
    bool coordinator = false;
};

// Sucht die Sonos-Lautsprecher im lokalen Netz: SSDP M-SEARCH, danach liefert der erste
// Antwortende über GetZoneGroupState die ganze Anlage. Die Suche läuft in einem eigenen
// Task, weil sie mehrere Sekunden auf das Netz wartet; Webseite und ETS-Skript fragen
// nur den Stand ab.
class SonosDiscovery
{
  public:
    static const uint8_t MaxSpeakers = 32;
    enum Error : uint8_t
    {
        None = 0,
        NoNetwork = 1,
        NoSpeaker = 2,  // niemand hat auf die Suche geantwortet
        NoTopology = 3, // Lautsprecher gefunden, aber die Anlage ließ sich nicht abfragen
    };

    // false: es läuft bereits eine Suche
    bool start();
    bool running() const { return _running; }
    Error error() const { return _error; }
    // zählt bei jeder beendeten Suche hoch
    uint32_t seq() const { return _seq; }
    uint8_t count();
    bool get(uint8_t index, SonosFoundSpeaker &out);
    // Raumname zur IP aus der letzten Suche, sonst false
    bool nameOf(uint32_t ip, char *out, size_t outLen);

  private:
    static void taskEntry(void *self);
    void run();

    SemaphoreHandle_t _mutex = nullptr;
    SonosFoundSpeaker _found[MaxSpeakers];
    uint8_t _count = 0;
    volatile bool _running = false;
    volatile Error _error = None;
    volatile uint32_t _seq = 0;
};
#endif
