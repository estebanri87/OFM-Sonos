### Ablauf

**Bei EIN (1) starten? / Bei AUS (0) starten?:** Bei welchem Wert des Objekts „Auslösen“ der Ablauf startet.

**Wiederholungsfilter:** wie im Logikmodul. Legt fest, ob ein Telegramm mit demselben Wert wie das vorige den Ablauf erneut startet: alle Wiederholungen, nur EIN- oder nur AUS-Wiederholungen oder keine (z. B. „Keine Wiederholungen durchlassen“, damit „Alarmanlage deaktiviert“ nur beim Wechsel auf 0 kommt).

**Anzahl Schritte:** bis zu 8, nacheinander ausgeführt.

- **Aktion:** Benachrichtigung abspielen, Pause, Fortsetzen, Stopp, Lautstärke setzen, Stumm, Stumm aus, Tonquelle wechseln, Gruppe beitreten, Aus Gruppe lösen oder **Warten**.
- **Wert:** je nach Aktion der Klang (Nr. aus „Benachrichtigungen & Klänge“), die Lautstärke in %, die Tonquelle (Nr. aus „Sonos Tonquellen“) oder der Lautsprecher, dessen Gruppe beigetreten wird. Bei „Warten“ die Zeit mit Zeitbasis (Sekunde(n), Minute(n), Stunde(n)).
- **Lautsprecher:** unter dem Schritt stehen die aktiven Lautsprecher-Kanäle mit ihrer Beschreibung. Angehakte Lautsprecher starten gleichzeitig.

Beispiel: 1. Benachrichtigung abspielen Klingel, Lautsprecher 1 · 2. Warten 3 Sekunde(n) · 3. Benachrichtigung abspielen Besucher Haustür, Lautsprecher 1.
