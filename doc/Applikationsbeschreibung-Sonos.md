<!-- SPDX-License-Identifier: AGPL-3.0-only -->
<!-- Copyright (C) 2025 Michael Geramb -->

# Applikationsbeschreibung Sonos

Die Anwendung besteht aus der Definition der Sonos Tonquellen und der Sonos Lautsprecher.

<!-- DOC -->
# Sonos Lautsprecher

In diesem Abschnitt werden die Sonos Lautsprecher definiert.
Es müssen alle Sonos Lautsprecher definiert werden, ausgenommen Stereopaare.
Bei Stereopaaren wird nur einer der Lautsprecher definiert.

<!-- DOC -->
## Allgemein 

In diesem Abschnitt werden die Basiseinstellungen des Moduls vorgenommen.

<!-- DOC -->
## Inbetriebnahme

Auf dieser Seite sucht das Gerät die Sonos-Lautsprecher im Netz und trägt sie in die Kanäle ein. Das Gerät muss dazu mit dieser Applikation programmiert und mit dem Netzwerk verbunden sein.

**Lautsprecher suchen** startet die Suche im Gerät. Sie dauert einige Sekunden. Danach zeigt die Tabelle je Lautsprecher den Raumnamen aus der Sonos-App, das Modell, die IP-Adresse und die Gruppe. Stereopaare und Surround-Sets erscheinen als ein Lautsprecher.

In der Spalte **Kanal** wird gewählt, in welchen Kanal der Lautsprecher eingetragen wird. Steht die IP-Adresse schon in einem Kanal, ist dieser vorbelegt. Die übrigen Lautsprecher bekommen den nächsten freien Kanal. Mit "–" wird ein Lautsprecher nicht übernommen.

**In Kanäle übernehmen** schreibt die IP-Adresse in die gewählten Kanäle. Deaktivierte Kanäle werden mit der Verwendung "Einzel- und Gruppensteuerung" aktiviert. Eine leere Beschreibung erhält den Raumnamen. Ist ein Kanal in zwei Zeilen gewählt, wird nichts übernommen. Anschließend muss das Gerät neu programmiert werden.

Die Lautsprecher sollten im Router eine feste IP-Adresse bekommen, weil die Kanäle die IP-Adresse speichern.

Die Tabelle wird nur im ETS-Projekt gespeichert und nicht in das Gerät geladen.

## Kanalauswahl

Auf dieser Seite werden die Lautsprecher aktiviert. Jede Zeile steht für einen Kanal mit Verwendung und Beschreibung. Nur aktivierte Kanäle erscheinen als eigene Seite.

Es müssen alle Sonos Lautsprecher definiert werden. Stereopaare zählen als ein Lautsprecher.

Hinweis:
Die Liste aller Sonos ist notwendig, damit die Gruppenumschaltungen richtig erfolgen.
Soll ein Lautsprecher nicht über KNX gesteuert werden, kann dieser als "Nur Gruppenteilnehmer" definiert werden.

<!-- DOC -->
### Verwendung

Einstellung:

- **Deaktiviert**
der Kanal wird nicht verwendet (nur in der Kanalauswahl wählbar)

- **Einzelsteuerung**
der Kanal wird zum Steueren eines einzeln Lautsprechers verwendet.

- **Gruppensteuerung**
der Kanal wird zur Steuerung einer Sonosgruppe verwendet.

- **Einzel- und Gruppensteurung**
der Kanal wird zum Steuern eines einzeln Lautsprechers und zur Steuerung einer Gruppe verwendet.

- **Nur Gruppenteilnehmer**
Der Lautsprecher wird über KNX nicht verwendet. 
Die Konfiguration dient dazu, dass der Lautsprecher als Gruppenteilnehmer verwendet werden kann.

### Beschreibung

Name des Sonos Lautsprecher.
Erleichert die KNX Konfiguration da beispielsweise die Objekte und Kanäle den Namen verwenden.

### Suspendiert

Der Kanal wird deaktivert, die Konfiguration bleibt jedoch erhalten

<!-- DOC -->
### Sonos-IP

Die IP-Adresse des Sonos-Lautsprechers

<!-- DOC -->
### Freigabe Gruppenobjekt

Wenn einzelne Sonos zeitweise durch Aktoren vom Stromnetz getrennt werden, muss das Freigabe Gruppenobjekt verwendet werden damit die Sonos Steuerung den betroffen Lautsprecher nicht anfrägt. 
Ansonsten kommt es zu Fehlern durch lange blockierende Aufrufe in der Steuerung.

Wir diese Option aktiviert, wird das Gruppenobjekt 'Kanal aktivieren' eingeblendet. 
Diese muss mit der Gruppenadresse die den Sonoslautsprecher über den Aktor einschaltet verbunden werden.

0 bedeutet das der Kanal inaktiv ist
1 bedeutet das der Kanal aktiv ist

<!-- DOC -->
### Ueberwachung des Online Status abschalten 

Über ein Ping-Telegram (ICMP) alle 15 Sekunden wird der Online Status überwacht.
Dies ist wichtig, da bei Aufrufen von Lautsprechern die Offline sind es zur starken Beeinträchtigung des Systems kommt.

Wenn die Überwachung deaktivert wird, muss entweder sicher gestellt sein das die Lautsprecher immer mit Strom versorgt sind und Online sind.
Alternativ kann man bei zum Beispiel gewohlten Abschalten der Stromversorgung des Lautsprechers durch einen Aktor auch das Freigabe Gruppenobjekt verwendet werden. 

Ist das Freigabe Gruppenobjekt auf Abschalten (0), wird der Ping ebenfalls deaktiviert.

<!-- DOC -->
### Relative-Lautstaerkeänderung

Die relative Lautstärkeänderung in Prozent bei Verwendung des Eingangs "Lautstärke Verringern/Erhöhen"

<!-- DOC -->
### Relative Gruppen Lautstärkeänderung

Die relative Lautstärkeänderung der Gruppe in Prozent bei Verwendung des Eingangs "Gruppenlautstärke Verringern/Erhöhen"

### Benachrichtigungen am Lautsprecher

Benachrichtigungen werden über **Abläufe** ausgelöst (Kanal "Sonos Benachrichtigungen"). Das frühere Objekt "Standard Benachrichtigung starten" und der Parameter "Standard Benachrichtung Nr" sind entfallen; ein Ablauf mit nur diesem Lautsprecher ersetzt sie.

Das Objekt "Benachrichtigung Nr starten" (1 Byte, spielt die gesendete Nummer auf diesem Lautsprecher) gibt es weiterhin. Es ist standardmäßig ausgeblendet und wird über "Objekt „Benachrichtigung Nr“ anzeigen" eingeblendet.

### Titelwechsel über

* **zwei getrennte KOs** (Standard): je ein Objekt *Nächster Titel* und *Vorheriger Titel*, jeweils mit 1 auslösen.
* **ein kombiniertes KO**: ein Objekt *Vorheriger/Nächster Titel*, 0 = vorheriger, 1 = nächster (DPT 1.008).

### Objekte anzeigen

Selten gebrauchte Objekte lassen sich je Lautsprecher ausblenden. Standard ist *Ja*, alle sind sichtbar.

* Einzelsteuerung: Stoppen, Lautstärke Verringern/Erhöhen, Zufallswiedergabe und Wiederholen mit Status
* Gruppensteuerung: Gruppenlautstärke Verringern/Erhöhen, Gruppe Mute mit Status
* Allgemein: Kanal Nr beitreten, Tonquellen Nr aktivieren mit Status, Titel/Künstler/Album

Die relative Lautstärkeänderung wird nur angezeigt, wenn das zugehörige Objekt sichtbar ist. Die Objektnummern bleiben gleich.

## Titelsprung, Zufallswiedergabe, Wiederholen und Titeldaten

Bei Einzelsteuerung (und Einzel- und Gruppensteuerung) gibt es zusätzlich:

| Gruppenobjekt | DPT | Funktion |
|---|---|---|
| Nächster Titel | 1.017 | Eine 1 springt zum nächsten Titel |
| Vorheriger Titel | 1.017 | Eine 1 springt zum vorherigen Titel |
| Zufallswiedergabe | 1.001 | Ein/Aus |
| Zufallswiedergabe Status | 1.001 | Rückmeldung |
| Wiederholen | 1.001 | Ein = alle Titel wiederholen, Aus = nicht wiederholen |
| Wiederholen Status | 1.001 | Ein, wenn ein Titel oder alle Titel wiederholt werden |

Bei allen Verwendungen außer "Nur Gruppenteilnehmer" gibt es die Texte Titel, Künstler und Album (DPT 16.001, höchstens 14 Zeichen, längere Texte werden abgeschnitten). Bei Radiosendern steht im Titel meist "Künstler - Titel" des laufenden Stücks, Künstler und Album bleiben dann leer.

Titelsprung, Zufallswiedergabe und Wiederholen wirken auf die ganze Gruppe. Ein Lautsprecher, der Mitglied einer Gruppe ist, übernimmt Titeldaten und Status vom führenden Lautsprecher, sofern dieser ebenfalls als Kanal angelegt ist.

## Webseite

Ist der Webserver des Geräts aktiv, zeigt die Seite "Sonos" je Kanal IP-Adresse, Online-Status, Wiedergabe, Titel, Lautstärke und Gruppe. Die Werte ändern sich ohne Neuladen.

"Lautsprecher suchen" sucht die Lautsprecher im Netz und zeigt, welche bereits einem Kanal zugeordnet sind. Zum Testen gibt es je Kanal "Play/Pause" und "Benachrichtigung" (spielt die Standard-Benachrichtigung).

<!-- DOC HelpContext="SonosTonquellen" -->
# Sonos Tonquellen

Es können mehrere Tonquellen definiert werden, die über ein Objekt abgespielt werden könnnen.

Die Tonquellen werden auf der Seite Kanalauswahl aktiviert. Die Nummer der Tonquelle ist die Nummer, die über das Objekt zur Quellenwahl gesendet wird.

<!-- DOCEND -->
### Tonquelle

Defintion einer Tonquelle.

<!-- DOC -->
### Quellenart

Folgene Option stehen zur Auswahl:

- Inaktiv
- Radio Stream
- Http
- Musikbibliothek Datei
- Musikbibliothek Verzeichnis
- Line In
- TV In (Nur mit Playbar)
- Sonos Playlist
- Sonos Uri

### Radio Stream

<!-- DOC HelpContext="StreamUrl" -->
### Streaming Url

Die URL des Radio Streams.

z.B.: https://orf-live.ors-shoutcast.at/wie-q2a

<!-- DOC HelpContext="StreamTitle" -->
### Name 

Name der Radiostation.

z.B. Radio Wien

<!-- DOC HelpContext="StreamImageUrl" -->
### Logobild URL

Die URL des Logobildes des Radiosenders.

Dieser Parameter is optional.

z.B.:
https://cdn-profiles.tunein.com/s44255/images/logod.jpg

<!-- DOC -->
## Http

Wiedergabe einer über HTTP abrufbaren Audio Datei (z.B. MP3). 

<!-- DOC HelpContext="HTTPUrl" -->
### URL

Die URL der Audio Datei (z.B. MP3).

<!-- DOC -->
## Musikbibliothek Datei

Wiedergabe einer Datei aus der Musikbibliothek

<!-- DOC HelpContext="Netzwerkdatei" -->
### Netzwerk Dateipfad

Der UNC Pfad der Datei in der Musikbibliothek.

Hinweis: Es können nur UNC Pfade verwenden werden, die in die Musikbibliothek importiert wurden.

<!-- DOC -->
## Musikbibliothek Verzeichnis

<!-- DOC HelpContext="Verzeichnis" -->
### Neztwerk Verzeichnis

Der UNC Pfad eines Verzecichnises in der Musikbibliothek.
Beispielsweise das Verzeichnis eines Albums.

Hinweis: Es können nur UNC Pfade verwenden werden, die in die Musikbibliothek importiert wurden.

<!-- DOC HelpContext="VerzeichnisZufallswiedergabe" -->
### Zufallswiedergabe

Die Dateien im Verzeichnis werden in zufälliger Reihenfolge abgespielt wenn die Option aktiviert ist.

<!-- DOC -->
## Line In

Schaltet auf den Line In Eingang um.

<!-- DOC -->
## TV In (Nur mit Playbar)

Schaltet auf den TV Eingang.
Diese Option funktioniert nur am Sonos Playbar.

<!-- DOC -->
## Sonos Playlist

Spielt eine Sonos Playliste ab.

<!-- DOC HelpContext="Playlist" -->
## Name der Playlist

Name der Playliste.

<!-- DOC HelpContext="PlaylistZufallswiedergabe" -->
### Zufallswiedergabe

Die Titel in der Playliste werden in zufälliger Reihenfolge abgespielt wenn die Option aktiviert ist.

<!-- DOC -->
## Sonos Uri

Diese Einstellung ist nur für Experten. 
Es können die Sonos eigenen Schemas verwendet werden.

<!-- DOC HelpContext="SonosUri" -->
### Sonos URI

Sonos interne URI.

<!-- DOC HelpContext="SonosTitle" -->
### Name

Name der für die Tonquellenanzeige verwendet wird.

<!-- DOC HelpContext="SonsosImageUrl" -->
### Logobild URL

Url für das Logo das Angezeigt werden soll.
Dieser Parameter ist optional.

<!-- DOC HelpContext="SonosZufallswiedergabe" -->
### Zufallswiedergabe

Stellt die Sonos URI mehrere Titel bereit, werden diese bei aktivierter Option in zufälliger Reihenfolge wiedergegeben.

<!-- DOC HelpContext="SonosBenachrichtigungen" -->
# Sonos Benachrichtigung

Der Kanal "Sonos Benachrichtigungen" hat zwei Teile, aufgebaut wie die Auslöser im AppControl Server:

- **Benachrichtigungen & Klänge**: die Bibliothek der Klänge, eine Tabelle mit je einer Zeile (Name, S = suspendiert, Quelle, Gong / Datei / URL, Lautstärke). "Verfügbare Benachrichtigungen" legt die Anzahl fest.
- **Abläufe**: bis zu 15 Abläufe mit je einem Objekt "&lt;Name&gt;: Auslösen" und einer eigenen Seite.

## Abläufe

Die Übersicht "Abläufe" zeigt je Ablauf den Namen und mit **Info holen** eine Kurzbeschreibung, z. B. "Klingel » Küche, 3 s · Besucher Haustür » Küche".

Auf der Seite eines Ablaufs:

- **Bei EIN (1) starten? / Bei AUS (0) starten?**: bei welchem Wert des Objekts "Auslösen" der Ablauf startet.
- **Wiederholungsfilter** (wie im Logikmodul): ob ein Telegramm mit demselben Wert wie das vorige den Ablauf erneut startet: alle, nur EIN-, nur AUS- oder keine Wiederholungen.
- **Anzahl Schritte** (bis 8), nacheinander ausgeführt:
  - **Aktion**: Benachrichtigung abspielen, Pause, Fortsetzen, Stopp, Lautstärke setzen, Stumm, Stumm aus, Tonquelle wechseln, Gruppe beitreten, Aus Gruppe lösen oder **Warten**.
  - **Wert** (neben der Aktion): Nr. der Benachrichtigung aus der Tabelle, Lautstärke in %, Nr. der Tonquelle aus "Sonos Tonquellen" oder der Lautsprecher, dessen Gruppe beigetreten wird; bei "Warten" die Zeit mit Zeitbasis (Sekunde(n), Minute(n), Stunde(n)).
  - **Lautsprecher**: unter dem Schritt stehen die aktiven Lautsprecher-Kanäle mit ihrer Beschreibung (Kanäle mit Verwendung "Deaktiviert" werden nicht angezeigt). Angehakte Lautsprecher starten gleichzeitig: das Gerät baut zu jedem eine eigene Verbindung auf und schickt den Abspielbefehl erst, wenn alle stehen.

Kommt ein Auslöser, während ein anderer Ablauf läuft, wird er danach ausgeführt.

Beispiele:

| Ablauf | Auslöser | Schritte |
|---|---|---|
| Besucher Haustür | bei EIN | Benachrichtigung Klingel » Küche · Warten 3 s · Benachrichtigung Besucher Haustür » Küche |
| Verzögerung aktiv | bei EIN | Pause » Küche · Warten 3 s · Benachrichtigung Verzögerung aktiv » Wohnzimmer |
| Alarmanlage deaktiviert | bei AUS, keine Wiederholungen | Benachrichtigung Alarmanlage deaktiviert » Wohnzimmer |

<!-- DOC HelpContext="SonosBenachrichtigung" -->
## Benachrichtung

Die Nummer der Benachrichtigung (Zeile in der Tabelle) wird in den Abläufen bei "Benachrichtigung abspielen" gewählt und ist die Nummer, die über das Objekt "Benachrichtigung Nr starten" eines Lautsprechers gesendet wird.


<!-- DOC HelpContext="BenachrichtigungQuelle" -->
#### Quelle

Woher der Ton der Benachrichtigung kommt:

- **URL**: Adresse einer MP3-Datei im Netz oder im Internet (wie bisher).
- **Datei auf dem Gerät**: Eine MP3-Datei, die über die Webseite des Geräts (Menü "Dateimanager") hochgeladen wurde. Eingetragen wird nur der Dateiname, z. B. waschmaschine.mp3. Die Adresse setzt das Gerät selbst mit seiner aktuellen IP-Adresse zusammen. Funktioniert ohne Internetverbindung.
- **Gong (eingebaut)**: Ein Klang, der in der Firmware enthalten ist. Funktioniert ohne Internetverbindung und ohne Datei.

Für "Datei auf dem Gerät" und "Gong" muss der Webserver des Geräts aktiv sein, die Lautsprecher holen den Ton dort ab.

Tipp für Ansagen wie "Waschmaschine fertig": Die Ansage einmal mit einem Text-zu-Sprache-Werkzeug erzeugen, als MP3 speichern (mono, 64 kbit/s reicht) und hochladen.

#### Dateiname

Nur bei Quelle "Datei auf dem Gerät": Name der hochgeladenen MP3-Datei, z. B. waschmaschine.mp3.

#### Gong

Nur bei Quelle "Gong (eingebaut)": Auswahl des eingebauten Klangs.

<!-- DOC HelpContext="NotificationUrl" -->
#### URL

URL auf eine MP3-Datei.

Beispiele:

- https://cdn.freesound.org/previews/555/555016_12434214-lq.mp3
- https://cdn.freesound.org/previews/410/410384_2462-lq.mp3
- https://cdn.freesound.org/previews/428/428860_8610345-lq.mp3
- https://cdn.freesound.org/previews/27/27880_208079-lq.mp3

<!-- DOC HelpContext="NotificationVolume" -->
#### Lautstärke

Lautstärke für die Benachrichtigung.