# Eingebaute Gongs

Die Gongs in `gongs.txt` werden von `tools/gen_gongs.py` in die Firmware eingebettet (Reihenfolge und Namen aus `gongs.txt`).
Alle Klänge sind gemeinfrei (CC0) und dürfen frei weitergegeben werden.

| Datei | Herkunft | Lizenz |
|---|---|---|
| zweiklang.mp3 | Eigene Synthese (Sinus-Zweiklang G5 → Es5), erzeugt mit `tools/synth_gong.py` (Variante "zweiklang_sinus_wie_bisher") | CC0 |
| tuerklingel-elektronisch.mp3 | Joseph SARDIN, BigSoundBank, "Doorbell 2" – https://bigsoundbank.com/doorbell-2-s0160.html | CC0 |
| tuerklingel-klassisch.mp3 | Dorian CLAIR, BigSoundBank, "Doorbell 6" – https://bigsoundbank.com/doorbell-6-s2365.html | CC0 |

Umwandlung (ffmpeg): Stille am Anfang entfernt, Lautheit auf -16 LUFS angeglichen, mono, 44,1 kHz, MP3 64 kbit/s:

    ffmpeg -i <quelle> -af "silenceremove=start_periods=1:start_threshold=-50dB,loudnorm=I=-16:TP=-1.5:LRA=11" -ac 1 -ar 44100 -c:a libmp3lame -b:a 64k -map_metadata -1 -id3v2_version 0 -write_xing 0 <ziel>.mp3
