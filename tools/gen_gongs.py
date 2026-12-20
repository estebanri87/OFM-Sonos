# -*- coding: utf-8 -*-
"""Bettet die Gongs aus src/gongs/ in die Firmware ein.

Welche Gongs eingebaut werden, in welcher Reihenfolge und unter welchem Namen, steht in
src/gongs/gongs.txt (eine Zeile je Gong: "Dateiname | Name"). Die Dateien selbst tragen
sprechende Namen ohne Nummern. Erlaubt sind .mp3, .wav und .flac; Sonos spielt alle drei.

Erzeugt:
- src/SonosGongs.h: die Klangdaten als Arrays (nur von SonosWebPage.cpp eingebunden)
- die Liste PT-SONNOTGong in src/SonosModule.Notifications.share.xml (zwischen GONGS BEGIN/END)

Höchstens 16 Gongs (4-Bit-Parameter). Der Parameterwert ist der Index ab 0; die Webseite
und die URL /son/gong?n= zählen ab 1.

Aufruf: python tools/gen_gongs.py
"""
import io
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "src")
GONG_DIR = os.path.join(SRC, "gongs")
HEADER = os.path.join(SRC, "SonosGongs.h")
SHARE = os.path.join(SRC, "SonosModule.Notifications.share.xml")
MIME = {".mp3": "audio/mpeg", ".wav": "audio/wav", ".flac": "audio/flac"}
MAX_GONGS = 16


LIST = os.path.join(GONG_DIR, "gongs.txt")


def gongs():
    if not os.path.isfile(LIST):
        return []
    result = []
    with io.open(LIST, "r", encoding="utf-8") as fh:
        for line in fh:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            if "|" not in line:
                raise SystemExit("Zeile ohne '|' in gongs.txt: %s" % line)
            file, name = [part.strip() for part in line.split("|", 1)]
            ext = os.path.splitext(file)[1].lower()
            if ext not in MIME:
                raise SystemExit("Nicht unterstütztes Format: %s" % file)
            with open(os.path.join(GONG_DIR, file), "rb") as f:
                data = f.read()
            result.append((name, MIME[ext], data))
    if len(result) > MAX_GONGS:
        raise SystemExit("Zu viele Gongs: %d (max. %d)" % (len(result), MAX_GONGS))
    return result


def c_string(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def write_header(items):
    out = ["// Erzeugt von tools/gen_gongs.py - nicht von Hand bearbeiten.",
           "#pragma once",
           "#include <stddef.h>",
           "#include <stdint.h>",
           "",
           "struct SonosGong",
           "{",
           "    const char* name;",
           "    const char* mime;",
           "    const uint8_t* data;",
           "    size_t length;",
           "};",
           ""]
    for i, (name, mime, data) in enumerate(items, 1):
        out.append("static const uint8_t SonosGongData%d[] = {" % i)
        for off in range(0, len(data), 24):
            out.append("    " + ", ".join("0x%02X" % b for b in data[off:off + 24]) + ",")
        out.append("};")
        out.append("")
    out.append("static const uint8_t SonosGongCount = %d;" % len(items))
    if items:
        out.append("static const SonosGong SonosGongs[] = {")
        for i, (name, mime, data) in enumerate(items, 1):
            # Name in UTF-8 für die Webseite
            out.append("    {%s, %s, SonosGongData%d, sizeof(SonosGongData%d)}," % (c_string(name), c_string(mime), i, i))
        out.append("};")
    else:
        out.append("static const SonosGong SonosGongs[1] = {{nullptr, nullptr, nullptr, 0}};")
    out.append("")
    with io.open(HEADER, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(out))


def xml_escape(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace('"', "&quot;")


def write_enumeration(items):
    with io.open(SHARE, "r", encoding="utf-8", newline="") as fh:
        text = fh.read()
    nl = "\r\n" if "\r\n" in text else "\n"
    m = re.search(r"([ \t]*)<!-- GONGS BEGIN -->.*?<!-- GONGS END -->", text, re.S)
    if not m:
        raise SystemExit("Markierungen GONGS BEGIN/END nicht gefunden")
    indent = m.group(1)
    lines = [indent + "<!-- GONGS BEGIN -->"]
    if items:
        for i, (name, mime, data) in enumerate(items, 1):
            lines.append(indent + '<Enumeration Text="%s" Value="%d" Id="%%ENID%%" />' % (xml_escape(name), i - 1))
    else:
        lines.append(indent + '<Enumeration Text="(kein Gong eingebaut)" Value="0" Id="%ENID%" />')
    lines.append(indent + "<!-- GONGS END -->")
    text = text[:m.start()] + nl.join(lines) + text[m.end():]
    with io.open(SHARE, "w", encoding="utf-8", newline="") as fh:
        fh.write(text)


def main():
    items = gongs()
    write_header(items)
    write_enumeration(items)
    total = sum(len(d) for _, _, d in items)
    print("%d Gong(s), zusammen %d Byte" % (len(items), total))
    for i, (name, mime, data) in enumerate(items, 1):
        print("  %2d  %-30s %-11s %7d Byte" % (i, name, mime, len(data)))


if __name__ == "__main__":
    main()
