#pragma once
#ifdef ARDUINO_ARCH_ESP32
#include <Arduino.h>
#include <IPAddress.h>
#include <string>
#include <vector>

// Spielt eine Benachrichtigung auf mehreren Lautsprechern gleichzeitig.
// Jeder Lautsprecher nimmt Audioclips nur über eine eigene Verbindung an (Port 1443, TLS).
// Ein eigener Task baut alle Verbindungen auf und schickt den Abspielbefehl erst, wenn alle
// stehen, damit die Räume gemeinsam starten. Die Bibliothek kennt nur eine Verbindung
// gleichzeitig, deshalb steht das hier und nicht in SonosApiPlayNotification.
//
// Klänge vom Webserver dieses Geräts: Ist beim Abholen kein Socket frei, wird die Verbindung des
// Lautsprechers abgewiesen und er bleibt stumm. Wer den Klang nicht abholt, bekommt den Befehl
// deshalb einmal neu.
class SonosGroupNotification
{
  public:
    // false: es läuft bereits eine Gruppen-Benachrichtigung
    // ownServer: die Adresse zeigt auf den Webserver dieses Geräts, das Abholen lässt sich prüfen
    bool start(const std::vector<IPAddress> &speakers, const std::string &url, uint8_t volume, bool ownServer);
    // true, bis der Abspielbefehl an alle verschickt ist
    bool running() const { return _running; }
    // true, bis auch das Abholen geprüft und eine Wiederholung beendet ist
    bool busy() const { return _busy; }
    // Vom Webserver: ein Lautsprecher holt gerade einen Klang mit dieser Größe ab
    void fetched(uint32_t ip, size_t size);
    // Ergebnis der letzten beendeten Benachrichtigung; zählt bei jedem Ende hoch
    uint32_t seq() const { return _seq; }
    uint8_t sent() const { return _sent; }
    uint8_t total() const { return _total; }
    uint32_t durationMs() const { return _durationMs; }
    // Ergebnis der letzten Wiederholung; zählt bei jedem Ende einer Wiederholung hoch
    uint32_t repeatSeq() const { return _repeatSeq; }
    uint8_t repeated() const { return _repeated; }
    uint8_t missing() const { return _missing; }

  private:
    struct Target
    {
        IPAddress ip;
        String uid; // Kennung des Lautsprechers (RINCON_...)
    };
    static void taskEntry(void *self);
    void run();
    std::vector<Target> send(const std::vector<Target> &targets);
    std::vector<Target> waitForFetch(const std::vector<Target> &targets);
    bool hasFetched(uint32_t ip) const;

    std::vector<IPAddress> _speakers;
    std::string _url;
    uint8_t _volume = 0;
    bool _ownServer = false;
    volatile bool _running = false;
    volatile bool _busy = false;
    volatile uint32_t _seq = 0;
    volatile uint8_t _sent = 0;
    volatile uint8_t _total = 0;
    volatile uint32_t _durationMs = 0;
    volatile uint32_t _repeatSeq = 0;
    volatile uint8_t _repeated = 0;
    volatile uint8_t _missing = 0;
    // Abrufe seit dem Start; schreibt nur der Webserver-Task
    static const uint8_t MaxFetches = 32;
    volatile uint32_t _fetchedIp[MaxFetches] = {};
    volatile uint8_t _fetchCount = 0;
    volatile uint32_t _fetchUntil = 0; // bis dahin ist mit weiteren Abrufen zu rechnen
};
#endif
