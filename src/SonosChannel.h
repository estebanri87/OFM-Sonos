#pragma once
#include "OpenKNX.h"
#include "SonosApi.h"
#include "WiFi.h"
#include <memory>
#include "SonosChannelPlayHandle.h"
class SonosModule;

// Zustand eines Kanals für die Webseite. Nur zwischengespeicherte Werte, keine Abfrage beim Lautsprecher.
struct SonosChannelStatus
{
    bool online = false;
    bool locked = false;
    uint8_t playState = 0;     // SonosApiPlayState
    bool volumeKnown = false;  // erst nach der ersten Rückmeldung des Lautsprechers
    uint8_t volume = 0;
    bool mute = false;
    uint32_t coordinatorIp = 0; // 0 = unbekannt, eigene IP = spielt allein oder führt die Gruppe
    char title[96] = "";
};

class SonosChannel : public OpenKNX::Channel, protected SonosApiNotificationHandler
{
    private:
        bool _locked = false;
        bool _online = false;
        bool _enabled = false;
        bool _forcePing = false;
        unsigned long _lastPingTime = 0;
        SonosModule& _sonosModule;
        SonosSpeaker* _sonosSpeaker = nullptr;
        String _name;
        bool _singleControl;
        bool _groupControl;
        SonosTrackInfo _lastTrackInfo;
        SonosApiPlayState _lastPlayState;
        unsigned long _stopCounter = 0;
        unsigned long _waitForSetNotifiationHandler = 0;
        unsigned int _playAndTrackChangeCounter = 1;
#if ARDUINO_ARCH_ESP32
        // Die Rückmeldungen kommen aus dem Server-Task der Sonos-Bibliothek, gelesen wird im loop().
        portMUX_TYPE _statusMux = portMUX_INITIALIZER_UNLOCKED;
        SonosChannelStatus _status;
        volatile uint32_t _statusSeq = 1;
        volatile uint8_t _webCommand = 0;
        // Die Bibliothek merkt sich nur den Zeiger auf die URL und sendet sie später;
        // deshalb muss die URL hier bis zur nächsten Benachrichtigung erhalten bleiben.
        std::string _notificationUrl;
        // Titeldaten und Wiedergabemodus für KNX (UTF-8). Geschrieben in den Rückmeldungen
        // (Server-Task), gesendet im loop(); geschützt durch _statusMux.
        struct KnxMeta
        {
            char title[64];
            char artist[64];
            char album[64];
            uint8_t playMode; // SonosApiPlayMode, 0xFF = noch unbekannt
        };
        KnxMeta _knxMeta = {"", "", "", 0xFF};
        volatile bool _knxMetaDirty = false;
        char _sentTitle[15] = "";
        char _sentArtist[15] = "";
        char _sentAlbum[15] = "";
        void storeKnxMeta(const char* title, const char* artist, const char* album);
        void storeKnxPlayMode(uint8_t playMode);
        void copyKnxMetaFrom(SonosChannel& source);
        void sendKnxMeta();
        void sendKnxText(GroupObject& ko, const char* utf8, char* sent);
#endif
        void notificationVolumeChanged(SonosSpeaker* speaker, uint8_t volume) override;
        void notificationMuteChanged(SonosSpeaker* speaker, boolean mute) override;
        void notificationGroupVolumeChanged(SonosSpeaker* speaker, uint8_t volume) override;
        void notificationGroupMuteChanged(SonosSpeaker* speaker, boolean mute) override;
        void notificationPlayStateChanged(SonosSpeaker* speaker, SonosApiPlayState playState) override;
        void notificationGroupCoordinatorChanged(SonosSpeaker* speaker) override;
        void notificationTrackChanged(SonosSpeaker* speaker, SonosTrackInfo& trackInfo) override;
        void notificationPlayModeChanged(SonosSpeaker* speaker, SonosApiPlayMode playMode) override;
        void joinChannel(uint8_t channelNumber);
        void joinNextPlayingGroup();
        bool delegateCoordination(bool rejoinGroup);   
        void online(bool online); 
        void updateLockState(bool initialize = false);
#if ARDUINO_ARCH_ESP32 
        void playNotification(byte notificationNumber);
#endif
    protected:
        void loop() override;
        void processInputKo(GroupObject &ko) override;
    public:
        SonosChannel(SonosModule& sonosModule, uint8_t _channelIndex /* this parameter is used in macros, do not rename */, SonosApi& sonosApi);
        void setup() override;
        const IPAddress speakerIP();
        const std::string name() override;
        const std::string logPrefix() override;
        bool processCommand(const std::string cmd, bool diagnoseKo);     
        std::shared_ptr<SonosChannelPlayHandle> start(const char* uri, const char* title, const char* imageUrl, const char* fileUrlPrefix, bool startPlaying);
        void start(const std::shared_ptr<SonosChannelPlayHandle>& playHandler);
        void joinToGroupCoordinatorOf(SonosChannel* channel);
        void unjoin();
        // Aktion eines Ablaufs (PT_SONSEQAction), außer "Benachrichtigung abspielen"
        void sequenceAction(uint8_t action, uint8_t value);
        void play(bool play = true);
        void pause();   
        void shuffle(bool shuffle);
        void repeat(bool repeat);
        void setVolumeRelative(int8_t relativeVolume);
        void setVolume(uint8_t volume);
        void setGroupVolumeRelative(int8_t relativeVolume);
        void setGroupVolume(uint8_t volume);
        uint8_t getGroupVolume();
        void togglePause();
        void nextTrack();
        void previousTrack();
        SonosApiPlayState getPlayState();
        TagPlayState isPlaying(SonosChannelPlayHandle* playHandler);
        uint8_t getChannelIndex();
        bool isOnline() const;
#if ARDUINO_ARCH_ESP32
        enum WebCommand : uint8_t { WebNone = 0, WebTogglePause = 1, WebNotification = 2 };
        void status(SonosChannelStatus& out);
        // zählt bei jeder Änderung des Zustands hoch
        uint32_t statusSeq() const { return _statusSeq; }
        // Auftrag der Webseite; wird im loop() des Kanals ausgeführt, weil er auf den Lautsprecher wartet
        void requestWebCommand(WebCommand command) { _webCommand = command; }
#endif

};