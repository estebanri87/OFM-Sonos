# OFM-Sonso

This module provides function to control of Sonsos speaker via the unoffical local API.

## Release Notes

- 0.12 Feature: Benachrichtigungen & Klänge als eine Tabelle mit Anzahl, Name, Suspendiert, Quelle und Lautstärke (statt Kanalauswahl und Einzelseiten)
- 0.12 Feature: Abläufe (bis 15): je Ablauf ein Objekt "Auslösen", Auslöser bei 1/0/beiden und nur bei Wertwechsel, bis zu 8 Schritte (Klang, Warten, Pause, Abspielen, Stopp, Lautstärke, Stumm, Tonquelle, Gruppe beitreten/lösen) auf frei wählbaren Lautsprechern; mehrere Lautsprecher starten gleichzeitig
- 0.12 Änderung: Objekt "Standard Benachrichtigung starten" und Parameter "Standard Benachrichtung Nr" entfallen (durch Abläufe ersetzt); "Benachrichtigung Nr starten" standardmäßig ausgeblendet
- 0.9.1 Fix: Gongs und Dateien vom Gerät wurden nicht abgespielt (Adresse der Datei ging verloren)
- 0.9.1 Fix: Benachrichtigungen scheiterten an zu wenig internem RAM für TLS; TLS nutzt jetzt den PSRAM
- 0.9 Feature: Titelwechsel über ein kombiniertes oder zwei getrennte KOs wählbar
- 0.9 Feature: Selten gebrauchte Lautsprecher-Objekte einzeln ausblendbar (Standard: sichtbar)
- 0.8 Feature: Quelle je Benachrichtigung: URL, Datei auf dem Gerät (Upload über den Dateimanager, ohne Internet) oder eingebauter Gong
- 0.8 Feature: Webseite liefert Dateien und Gongs unter /son/media und /son/gong aus und zeigt die eingebauten Gongs zum Anhören
- 0.7 Feature: Gruppenobjekte Nächster Titel, Vorheriger Titel, Zufallswiedergabe, Wiederholen (je mit Status) sowie Titel, Künstler und Album (DPT 16.001)
- 0.7 Change: Anzahl Lautsprecher-Kanäle im OAM NetworkService auf 15 reduziert
- 0.6 Feature: Kanalauswahl nach OpenKNX-Standard für Lautsprecher, Tonquellen und Benachrichtigungen (kein Schieberegler, kein (mehr)-Tab)
- 0.6 Feature: ETS-Seite Inbetriebnahme: Lautsprecher im Netz suchen und in Kanäle übernehmen
- 0.6 Feature: Webseite /son mit Livestatus, Lautsprechersuche und Testknöpfen (mit OPENKNX_WEBSERVER)
- 0.6 Change: Benachrichtigungen müssen in der Kanalauswahl aktiviert werden, deaktivierte werden nicht abgespielt
- 0.5.1 Fix: Disabled sonos online check is still active
- 0.5.1 Debug: Improve error logging
- 0.5.1 Fix: Memory leak in case of errors
- 0.5.1 Fix: Crash on invalid body response from Sonos speaker
- 0.5 Feature: Sonos Speaker Online State LED 
- 0.5 Feature: Online check of Sonos speakers
- 0.4 Fix: Playing feedback does not work if URL contains &amp;amp;
- 0.4 Feature: Freigabe Gruppenobjekt
- 0.4 Fix: Memory layout for long URLs
- 0.3 Fix: Memory layout

## Platforms

* ARDUINO_ARCH_ESP32

## Defines

| Define                        | Default  | Description                           |
|-------------------------------|----------|---------------------------------------|
| OPENKNX_SONOS_DEBUG           | undef    | Enable debug log for SONSO lib        |  

## Application documentation

[Application documentation](doc/Applikationsbeschreibung-Sonos.md) (German)
