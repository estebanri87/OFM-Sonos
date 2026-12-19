# -*- coding: utf-8 -*-
"""Erzeugt src/SonosModule.commissioning.parts.xml - die Seite "Inbetriebnahme".

Die Seite lässt das Gerät die Sonos-Lautsprecher im Netz suchen (Button, online), zeigt sie
in einer Tabelle und überträgt Name und IP-Adresse in die gewählten Kanäle (Button, offline).
Logik: src/SonosModule.script.js, Gegenstelle im Gerät: SonosModule::processFunctionProperty.

Alle Parameter dieser Seite sind speicherlos (kein <Memory>): sie leben nur im ETS-Projekt
und werden nie ins Gerät geladen.

Aufruf: python tools/gen_commissioning.py
"""
import io
import os

# Muss zu SON_COMM_ROWS / SON_COMM_CHANNELS in SonosModule.script.js passen.
ROWS = 16
NUM_CHANNELS = 15

P = "%"
AID = P + "AID" + P
TT = P + "TT" + P
PS = AID + "_PS-nnn"

# Parameter-Nummern: 9rrcc Tabellenzellen, 990xx Sonstiges. Der Bereich 01000-30999 gehört
# den Kanälen (Kanalnummer + dreistellige Parameternummer).
STATUS = 99001
RESULT = 99002
COUNT = 99003

# (Spaltenname, Überschrift, Breite, Parametertyp, editierbar)
COLUMNS = [
    ("Name", "Raum", "28%", "SONCommName", True),
    ("Model", "Modell", "22%", "SONCommModel", False),
    ("Ip", "IP-Adresse", "18%", "SONCommIp", True),
    ("Group", "Gruppe", "14%", "SONCommGroup", False),
    ("Channel", "Kanal", "18%", "SONCommChannel", True),
]


def pid(n):
    return AID + "_P-" + TT + "%05d" % n


def pref(n):
    return pid(n) + "_R-" + TT + "%05d01" % n


def cell(r, c):
    return 90000 + r * 100 + c


def text_type(name, size_bytes, pattern=None):
    pat = ' Pattern="%s"' % pattern if pattern else ""
    return ['              <ParameterType Id="%s_PT-%s" Name="%s">' % (AID, name, name),
            '                <TypeText SizeInBit="%d"%s />' % (size_bytes * 8, pat),
            '              </ParameterType>']


def parameter_types():
    lines = []
    lines += text_type("SONCommName", 32)
    lines += text_type("SONCommModel", 24)
    lines += text_type("SONCommIp", 15, r"^$|^([0-9]{1,3}\.){3}[0-9]{1,3}$")
    lines += text_type("SONCommGroup", 12)
    lines += text_type("SONCommStatus", 120)
    lines += text_type("SONCommResult", 2048)
    lines += ['              <ParameterType Id="%s_PT-SONCommCount" Name="SONCommCount">' % AID,
              '                <TypeNumber SizeInBit="8" Type="unsignedInt" minInclusive="0" maxInclusive="255" />',
              '              </ParameterType>',
              '              <ParameterType Id="%s_PT-SONCommChannel" Name="SONCommChannel">' % AID,
              '                <TypeRestriction Base="Value" SizeInBit="8" UIHint="DropDown">',
              '                  <Enumeration Text="–" Value="0" Id="%s_PT-SONCommChannel_EN-0" />' % AID]
    for c in range(1, NUM_CHANNELS + 1):
        lines.append('                  <Enumeration Text="Sonos %d" Value="%d" Id="%s_PT-SONCommChannel_EN-%d" />' % (c, c, AID, c))
    lines += ['                </TypeRestriction>', '              </ParameterType>']
    return lines


def parameter(n, name, ptype, text, value, access=None):
    acc = ' Access="%s"' % access if access else ""
    # Reine Inbetriebnahme-Hilfen, keine Gerätekonfiguration: nicht in den Konfigurationstransfer.
    return '              <Parameter Id="%s" Name="%s" ParameterType="%s_PT-%s" Text="%s" Value="%s"%s op:configTransfer="never" />' % (
        pid(n), name, AID, ptype, text, value, acc)


def parameters():
    lines = [
        parameter(STATUS, "CommStatus", "SONCommStatus", "Status", "", "None"),
        parameter(RESULT, "CommResult", "SONCommResult", "Übernahme-Resultat", "", "Read"),
        parameter(COUNT, "CommCount", "SONCommCount", "Anzahl Lautsprecher", "0", "None"),
    ]
    for r in range(1, ROWS + 1):
        for c, (col, header, _width, ptype, editable) in enumerate(COLUMNS, 1):
            value = "0" if ptype == "SONCommChannel" else ""
            lines.append(parameter(cell(r, c), "Comm%02d%s" % (r, col), ptype, header, value, None if editable else "Read"))
    return lines


def parameter_refs():
    numbers = [STATUS, RESULT, COUNT]
    for r in range(1, ROWS + 1):
        numbers += [cell(r, c) for c in range(1, len(COLUMNS) + 1)]
    return ['              <ParameterRef Id="%s" RefId="%s" />' % (pref(n), pid(n)) for n in numbers]


def table_block():
    bid = AID + "_PB-" + TT + "CT1"
    lines = ['                    <ParameterBlock Id="%s" Name="SONCommTable" Inline="true" Layout="Table" HelpContext="SON-Inbetriebnahme">' % bid,
             '                      <Rows>']
    for r in range(1, ROWS + 1):
        lines.append('                        <Row Id="%s_R-%d" Name="R%d" Text="%d" />' % (bid, r, r, r))
    lines += ['                      </Rows>', '                      <Columns>']
    for c, (_col, header, width, _ptype, _editable) in enumerate(COLUMNS, 1):
        lines.append('                        <Column Id="%s_C-%d" Name="C%d" Text="%s" Width="%s" />' % (bid, c, c, header, width))
    lines.append('                      </Columns>')
    for r in range(1, ROWS + 1):
        for c in range(1, len(COLUMNS) + 1):
            lines.append('                      <ParameterRefRef RefId="%s" Cell="%d,%d" />' % (pref(cell(r, c)), r, c))
    lines.append('                    </ParameterBlock>')
    return lines


def dynamic():
    lines = [
        '              <ParameterBlock Id="%s_PB-nnn" Name="SonosCommissioning" Text="Inbetriebnahme" Icon="import" HelpContext="SON-Inbetriebnahme">' % AID,
        '                <!-- Versteckt: der Zählparameter muss im Dynamic-Teil stehen, damit die choose-Abfrage greift -->',
        '                <ParameterRefRef RefId="%s" />' % pref(COUNT),
        '                <ParameterSeparator Id="%s" Text="Lautsprecher suchen und zuordnen" UIHint="Headline" />' % PS,
        '                <ParameterSeparator Id="%s" Text="Das Gerät muss mit dieser Applikation programmiert und mit dem Netzwerk verbunden sein. Die Tabelle dieser Seite wird nur im ETS-Projekt gespeichert und nicht in das Gerät geladen." UIHint="Information" />' % PS,
        '                <ParameterSeparator Id="%s" Text="" UIHint="HorizontalRuler" />' % PS,
        '                <ParameterSeparator Id="%s" Text="1. Lautsprecher im Netz suchen" UIHint="Headline" />' % PS,
        '                <Button Id="%s_B-%s00001" Text="Lautsprecher suchen" EventHandler="SON_btnCommSearch" EventHandlerOnline="ConnectionOriented" EventHandlerParameters="{ }" />' % (AID, TT),
        '                <ParameterSeparator Id="%s" Text="{{0:Noch nicht gesucht.}}" TextParameterRefId="%s" />' % (PS, pref(STATUS)),
        '                <ParameterSeparator Id="%s" Text="" UIHint="HorizontalRuler" />' % PS,
        '                <ParameterSeparator Id="%s" Text="2. Kanäle zuordnen" UIHint="Headline" />' % PS,
        '                <ParameterSeparator Id="%s" Text="Je Lautsprecher den Kanal wählen. Lautsprecher, deren IP-Adresse schon in einem Kanal steht, sind nach der Suche vorbelegt, die übrigen mit dem nächsten freien Kanal." UIHint="Information" />' % PS,
        '                <ParameterSeparator Id="%s" Text="Stereopaare und Surround-Sets erscheinen als ein Lautsprecher. Es werden bis zu %d Lautsprecher angezeigt." UIHint="Information" />' % (PS, ROWS),
        '                <choose ParamRefId="%s">' % pref(COUNT),
        '                  <when test="0">',
        '                    <ParameterSeparator Id="%s" Text="Keine Einträge." />' % PS,
        '                  </when>',
        '                  <when test="&gt;0">',
    ]
    lines += table_block()
    lines += [
        '                  </when>',
        '                </choose>',
        '                <ParameterSeparator Id="%s" Text="" UIHint="HorizontalRuler" />' % PS,
        '                <ParameterSeparator Id="%s" Text="3. In Kanäle übernehmen" UIHint="Headline" />' % PS,
        '                <ParameterSeparator Id="%s" Text="Überträgt die IP-Adresse in die gewählten Kanäle. Deaktivierte Kanäle werden mit der Verwendung Einzel- und Gruppensteuerung aktiviert, leere Beschreibungen erhalten den Raumnamen." UIHint="Information" />' % PS,
        '                <ParameterSeparator Id="%s" Text="Ist ein Kanal doppelt gewählt, wird nichts übernommen. Danach das Gerät neu programmieren." UIHint="Information" />' % PS,
        '                <Button Id="%s_B-%s00002" Text="In Kanäle übernehmen" EventHandler="SON_btnCommApply" EventHandlerParameters="{ }" />' % (AID, TT),
        '                <ParameterRefRef RefId="%s" HelpContext="SON-Inbetriebnahme" />' % pref(RESULT),
        '              </ParameterBlock>',
    ]
    return lines


def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src")
    out = ['<?xml version="1.0" encoding="utf-8"?>',
           '<?xml-model href="../../../../Organization/knxprod-support/knx_project_20/knx-editor.xsd" type="application/xml" schematypens="http://www.w3.org/2001/XMLSchema"?>',
           '<!-- Erzeugt von tools/gen_commissioning.py - nicht von Hand ändern. -->',
           '<KNX xmlns:op="http://github.com/OpenKNX/OpenKNXproducer" xmlns="http://knx.org/xml/project/20" CreatedBy="KNX MT" ToolVersion="5.1.255.16695">',
           '  <ManufacturerData>',
           '    <Manufacturer>',
           '      <ApplicationPrograms>',
           '        <ApplicationProgram>',
           '          <Static>',
           '            <ParameterTypes>']
    out += parameter_types()
    out += ['            </ParameterTypes>', '            <Parameters>']
    out += parameters()
    out += ['            </Parameters>', '            <ParameterRefs>']
    out += parameter_refs()
    out += ['            </ParameterRefs>',
            '          </Static>',
            '          <Dynamic>',
            '            <Channel>']
    out += dynamic()
    out += ['            </Channel>',
            '          </Dynamic>',
            '        </ApplicationProgram>',
            '      </ApplicationPrograms>',
            '    </Manufacturer>',
            '  </ManufacturerData>',
            '</KNX>']
    path = os.path.join(root, "SonosModule.commissioning.parts.xml")
    with io.open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out) + "\n")
    print("geschrieben: " + os.path.normpath(path))


if __name__ == "__main__":
    main()
