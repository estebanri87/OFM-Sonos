// ---------------------------------------------------------------------------------------
// Inbetriebnahme: Sonos-Lautsprecher vom Gerät im Netz suchen lassen und Kanälen zuordnen.
// Seite und Tabelle: SonosModule.commissioning.parts.xml (tools/gen_commissioning.py).
//
// Gegenstelle im Gerät: SonosModule::processFunctionProperty, objectIndex 0xA5,
// propertyId 1. Erstes Datenbyte ist das Kommando:
//   1 = Suche starten  -> [0,0]
//   2 = Status         -> [0,0] läuft, [0,1,Fehler,Anzahl]
//                         Fehler 0 keiner, 1 kein Netzwerk, 2 kein Lautsprecher, 3 Anlage nicht abfragbar
//   3 = Zeile abholen  -> [3,Index] liefert [0, IP (4 Byte), Gruppe, führt, Name, Modell]
// Texte kommen als Länge + UTF-8. Das Abholen läuft über BASE_invokeFunctionPropertyWrapper
// (OGM-Common), weil eine Zeile länger als ein Telegramm sein kann.
//
// Die ETS-Skript-Engine ist ES3-nah: kein Array.indexOf, keine verschachtelten Literale.
// ---------------------------------------------------------------------------------------

var SON_COMM_OBJECT = 0xA5;
var SON_COMM_PROPERTY = 1;
var SON_COMM_ROWS = 16;
var SON_COMM_CHANNELS = 15;
var SON_COMM_SEARCH_TIMEOUT_MS = 60000;
var SON_COMM_NAME_BYTES = 20;
// PT-SONSonosChannelUsage: Einzel- und Gruppensteuerung
var SON_COMM_DEFAULT_USAGE = 4;

function SON_commSleep(milliseconds) {
    var currentTime = new Date().getTime();
    while (currentTime + milliseconds >= new Date().getTime()) {
    }
}

function SON_commPad(n) {
    return (n < 10 ? "0" : "") + n;
}

function SON_commParam(device, name) {
    return device.getParameterByName("SON_" + name);
}

// Längenbyte + UTF-8 ab pos. Gibt {text, next} zurück; 4-Byte-Zeichen (Emoji) entfallen.
function SON_commText(resp, pos) {
    var len = resp[pos];
    var end = pos + 1 + len;
    var text = "";
    var i = pos + 1;
    while (i < end) {
        var c = resp[i];
        if (c < 0x80) {
            text += String.fromCharCode(c);
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < end) {
            text += String.fromCharCode(((c & 0x1F) << 6) | (resp[i + 1] & 0x3F));
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < end) {
            text += String.fromCharCode(((c & 0x0F) << 12) | ((resp[i + 1] & 0x3F) << 6) | (resp[i + 2] & 0x3F));
            i += 3;
        } else {
            i += 1;
        }
    }
    return { text: text, next: end };
}

// Kürzt einen Text auf maxBytes UTF-8-Byte (so zählt die ETS die Länge von Textparametern).
function SON_commFit(text, maxBytes) {
    var bytes = 0;
    for (var i = 0; i < text.length; i++) {
        var c = text.charCodeAt(i);
        var n = c < 0x80 ? 1 : (c < 0x800 ? 2 : 3);
        if (bytes + n > maxBytes) return text.substring(0, i);
        bytes += n;
    }
    return text;
}

function SON_commClearTable(device) {
    for (var r = 1; r <= SON_COMM_ROWS; r++) {
        var row = "Comm" + SON_commPad(r);
        SON_commParam(device, row + "Name").value = "";
        SON_commParam(device, row + "Model").value = "";
        SON_commParam(device, row + "Ip").value = "";
        SON_commParam(device, row + "Group").value = "";
        SON_commParam(device, row + "Channel").value = 0;
    }
}

// Kanal, in dem die IP-Adresse schon steht; 0 = keiner.
function SON_commChannelOfIp(device, ip) {
    for (var ch = 1; ch <= SON_COMM_CHANNELS; ch++) {
        if (("" + SON_commParam(device, "CH" + ch + "SonosIPAddress").value) == ip) return ch;
    }
    return 0;
}

// Nach der Suche: vorhandene Zuordnungen übernehmen, den Rest auf freie Kanäle verteilen.
function SON_commPreselect(device, count) {
    var used = [];
    var r, ch;
    for (ch = 1; ch <= SON_COMM_CHANNELS; ch++) {
        used[ch] = SON_commParam(device, "CH" + ch + "SonosChannelUsage").value != 0;
    }
    for (r = 1; r <= count; r++) {
        ch = SON_commChannelOfIp(device, SON_commParam(device, "Comm" + SON_commPad(r) + "Ip").value);
        if (ch > 0) {
            SON_commParam(device, "Comm" + SON_commPad(r) + "Channel").value = ch;
            used[ch] = true;
        }
    }
    for (r = 1; r <= count; r++) {
        var channel = SON_commParam(device, "Comm" + SON_commPad(r) + "Channel");
        if (channel.value != 0) continue;
        for (ch = 1; ch <= SON_COMM_CHANNELS; ch++) {
            if (!used[ch]) {
                channel.value = ch;
                used[ch] = true;
                break;
            }
        }
    }
}

function SON_btnCommSearch(device, online, progress, context) {
    var status = SON_commParam(device, "CommStatus");
    online.connect();
    try {
        progress.setText("Sonos: Starte die Suche …");
        progress.setProgress(2);
        var resp = online.invokeFunctionProperty(SON_COMM_OBJECT, SON_COMM_PROPERTY, [1]);
        if (!resp || resp.length < 2 || resp[0] !== 0) {
            throw new Error("Sonos: Keine Antwort vom Gerät. Ist es mit dieser Applikation programmiert?");
        }

        var done = null;
        var waited = 0;
        while (!done && waited < SON_COMM_SEARCH_TIMEOUT_MS) {
            if (progress.isCanceled()) return;
            SON_commSleep(1000);
            waited += 1000;
            progress.setProgress(2 + Math.floor(48 * waited / SON_COMM_SEARCH_TIMEOUT_MS));
            progress.setText("Sonos: Suche läuft (" + Math.floor(waited / 1000) + " s) …");
            try {
                resp = online.invokeFunctionProperty(SON_COMM_OBJECT, SON_COMM_PROPERTY, [2]);
            } catch (e) {
                continue;
            }
            if (resp && resp.length >= 4 && resp[0] === 0 && resp[1] === 1) done = resp;
        }
        if (!done) {
            status.value = "Zeitüberschreitung bei der Suche.";
            throw new Error("Sonos: Die Suche wurde nicht rechtzeitig fertig.");
        }
        if (done[2] !== 0) {
            if (done[2] == 1) status.value = "Das Gerät hat keine Netzwerkverbindung.";
            else if (done[2] == 2) status.value = "Kein Lautsprecher hat geantwortet. Lautsprecher und Gerät müssen im selben Netz sein.";
            else status.value = "Lautsprecher gefunden, aber die Anlage ließ sich nicht abfragen.";
            throw new Error("Sonos: " + status.value);
        }

        var found = done[3];
        var count = found > SON_COMM_ROWS ? SON_COMM_ROWS : found;
        SON_commClearTable(device);
        for (var r = 1; r <= count; r++) {
            if (progress.isCanceled()) return;
            resp = BASE_invokeFunctionPropertyWrapper(SON_COMM_OBJECT, SON_COMM_PROPERTY, [3, r - 1], device, online, progress);
            if (!resp || resp.length < 9 || resp[0] !== 0) {
                throw new Error("Sonos: Ungültige Antwort beim Abholen von Eintrag " + r + ".");
            }
            var row = "Comm" + SON_commPad(r);
            SON_commParam(device, row + "Ip").value = resp[1] + "." + resp[2] + "." + resp[3] + "." + resp[4];
            SON_commParam(device, row + "Group").value = resp[5] + (resp[6] ? " (führt)" : "");
            var t = SON_commText(resp, 7);
            SON_commParam(device, row + "Name").value = SON_commFit(t.text, 32);
            t = SON_commText(resp, t.next);
            SON_commParam(device, row + "Model").value = SON_commFit(t.text, 24);
            progress.setProgress(50 + Math.floor(48 * r / count));
            progress.setText("Sonos: Lautsprecher " + r + " von " + count + " …");
        }
        SON_commParam(device, "CommCount").value = count;
        SON_commPreselect(device, count);

        var text = found + " Lautsprecher gefunden.";
        if (found > count) text += " Die Tabelle zeigt die ersten " + count + ", der Rest steht auf der Webseite des Geräts.";
        status.value = text;
        SON_commParam(device, "CommResult").value = "";
        progress.setProgress(100);
        progress.setText("Sonos: " + text);
    } finally {
        online.disconnect();
    }
}

function SON_btnCommApply(device, online, progress, context) {
    var result = SON_commParam(device, "CommResult");
    var count = parseInt(SON_commParam(device, "CommCount").value);
    if (count === 0) {
        result.value = "Keine Lautsprecher in der Tabelle. Bitte zuerst 'Lautsprecher suchen' ausführen.";
        return;
    }

    // Erst prüfen, dann schreiben: bei einem doppelt gewählten Kanal wird nichts übernommen.
    var rowOfChannel = [];
    var errors = [];
    var r, ch;
    for (r = 1; r <= count; r++) {
        ch = SON_commParam(device, "Comm" + SON_commPad(r) + "Channel").value;
        if (ch == 0) continue;
        if (rowOfChannel[ch] !== undefined) {
            errors.push("Sonos " + ch + " ist in Zeile " + rowOfChannel[ch] + " und Zeile " + r + " gewählt.");
            continue;
        }
        rowOfChannel[ch] = r;
    }
    if (errors.length) {
        result.value = "Nichts übernommen:\n" + errors.join("\n");
        return;
    }

    var lines = [];
    for (ch = 1; ch <= SON_COMM_CHANNELS; ch++) {
        if (rowOfChannel[ch] === undefined) continue;
        var row = "Comm" + SON_commPad(rowOfChannel[ch]);
        var ip = SON_commParam(device, row + "Ip").value;
        var name = SON_commParam(device, row + "Name").value;
        var prefix = "CH" + ch;
        var notes = [];

        var usage = SON_commParam(device, prefix + "SonosChannelUsage");
        if (usage.value == 0) {
            usage.value = SON_COMM_DEFAULT_USAGE;
            // Kanalkopf wird sonst erst über BASE_SyncChannelType nachgezogen
            SON_commParam(device, prefix + "SonosUsageSelect").value = SON_COMM_DEFAULT_USAGE;
            notes.push("Kanal aktiviert");
        }
        var channelName = SON_commParam(device, prefix + "SonosName");
        if (channelName.value === "") {
            channelName.value = SON_commFit(name, SON_COMM_NAME_BYTES);
            notes.push("Beschreibung gesetzt");
        }
        try {
            SON_commParam(device, prefix + "SonosIPAddress").value = ip;
            lines.push("Sonos " + ch + ": " + name + " (" + ip + ") übernommen" + (notes.length ? " (" + notes.join(", ") + ")" : "") + ".");
        } catch (e) {
            lines.push("Sonos " + ch + ": " + name + " - die IP-Adresse ließ sich nicht setzen, bitte " + ip + " von Hand eintragen.");
        }
    }
    result.value = lines.length ? lines.join("\n") : "Kein Kanal gewählt.";
}

// ---------------------------------------------------------------------------
// Benachrichtigungen: Erklärtexte und Sortieren (offline, ohne Verbindung zum Gerät)

function SON_notText(device, nr) {
    var count = device.getParameterByName("SONNOT_NotificationCount").value;
    if (nr < 1 || nr > count)
        return "Benachrichtigung " + nr + " ist nicht verfügbar";
    var name = device.getParameterByName("SONNOT_NotificationName" + nr).value;
    var text = name ? name : "Benachrichtigung " + nr;
    if (device.getParameterByName("SONNOT_NotificationSuspended" + nr).value == 1)
        text += " (suspendiert)";
    return text;
}

function SON_speakerText(device, ch) {
    var usage = device.getParameterByName("SON_CH" + ch + "SonosChannelUsage").value;
    var name = device.getParameterByName("SON_CH" + ch + "SonosName").value;
    var text = name ? name : "Lautsprecher " + ch;
    if (usage == 0)
        text += " (deaktiviert)";
    return text;
}

// Kurzbeschreibung eines Ablaufs, z. B. "Klingel » Küche, 3 s · Besucher Haustür » Küche"
var SON_seqActionText = ["", "", "Pause", "Fortsetzen", "Stopp", "Lautstärke", "Stumm", "Stumm aus", "Tonquelle", "Gruppe von", "Aus Gruppe lösen", "Warten"];

function SON_btnSeqInfo(device, online, progress, context) {
    var seq = context.Seq;
    var pre = "SONSEQ_Seq" + seq;
    var count = device.getParameterByName(pre + "StepCount").value;
    var parts = [];
    for (var s = 1; s <= count; s++) {
        var action = device.getParameterByName(pre + "Step" + s + "Action").value;
        if (action == 0)
            continue;
        if (action == 11) {
            parts.push(device.getParameterByName(pre + "Step" + s + "WaitTime").value + " " + ["s", "min", "h"][device.getParameterByName(pre + "Step" + s + "WaitBase").value]);
            continue;
        }
        var what;
        if (action == 1)
            what = SON_notText(device, device.getParameterByName(pre + "Step" + s + "Sound").value);
        else if (action == 5)
            what = "Lautstärke " + device.getParameterByName(pre + "Step" + s + "Volume").value + " %";
        else if (action == 8)
            what = "Tonquelle " + device.getParameterByName(pre + "Step" + s + "Source").value;
        else if (action == 9)
            what = "Gruppe von " + SON_speakerText(device, device.getParameterByName(pre + "Step" + s + "Room").value);
        else
            what = SON_seqActionText[action];
        var rooms = [];
        for (var r = 1; r <= 15; r++)
            if (device.getParameterByName(pre + "Step" + s + "Room" + r).value == 1)
                rooms.push(SON_speakerText(device, r));
        parts.push(what + " » " + (rooms.length ? rooms.join(", ") : "kein Lautsprecher"));
    }
    device.getParameterByName(pre + "Info").value = SON_commFit(parts.length ? parts.join(" · ") : "keine Schritte", 80);
}
