# Tools/Debug+Test

Dieser Ordner enthält optionale Zusatz-Skripte rund um den Heizkalender. Sie sind
für den Betrieb nicht zwingend nötig, erleichtern aber Diagnose, Wartung und
Auswertung.

**Diese Skripte werden im Allgemeinden auf der CCU manuell per „Skript testen" ausgeführt.**

## Logging und Auswertung

| Skript | Zweck |
| :--- | :--- |
| `Tool-Log des Heizkalenders ausgeben` | Gibt das Systemprotokoll des Heizkalenders (HK-Log/HK1-Log/HK2-Log) aus. |
| `Tool-Log der Heizkurvenkontrolle ausgeben` | Gibt die Protokolleinträge der Heizkurvenkontrolle aus (Start/Ziel/Ende der Heizphasen). |
| `Tool-Raumvariablen als Tabelle` | Listet alle `HKG-Raum-*`-Variablen als Markdown-Tabelle auf. |

## Diagnose

| Skript | Zweck |
| :--- | :--- |
| `Tool-Diagnose Raumzuordnung ChurchTools` | Prüft die Zuordnung von ChurchTools-Ressourcen zu Raumvariablen. |
| `Tool-Diagnose Geraetereferenzen` | Prüft die in den Raumvariablen referenzierten Aktoren/Geräte. |

## Wartung und Betrieb

| Skript | Zweck |
| :--- | :--- |
| `Tool-Heizgruppen eTRV Modus setzen` | Sonderfall: setzt `CONTROL_MODE` direkt auf allen `HmIP-eTRV`-Einzelthermostaten, nicht auf der Gruppenadresse. Nur nötig wenn ein Thermostat nach einem Firmware-Update den Gruppenmodus nicht übernommen hat. |
| `Tool-HMIPServer Neustart` | Startet den HMIPServer (Java-Prozess) neu. Nötig nach dem Anlegen, Umbenennen oder Löschen von Diagrammen, da sonst ein interner Fehler (RRD already closed) dazu führt, dass Diagramme keine Daten mehr anzeigen. Kann auch als zeitgesteuertes CCU-Programm (z.B. nächtlich) eingesetzt werden. |

## CloudMatic-Diagramme

Skripte zum Sichern, Dumpen und Wiederherstellen der CloudMatic-Diagrammdaten:
`Tool-CloudMatic Diagramm Daten sichern`, `Tool-CloudMatic Diagramm-Dump`,
`Tool-CloudMatic Diagramm-Load`.

## Sonstige Hilfsmittel

### Kontrollierter HK4-Frostschutztest

`Test-HK4-Frostschutzbedarf.hsc` ist eine separate Testkopie von Skript 4.
Für `HKG-Raum-UG-Raum-1` ersetzt sie einen vorhandenen Temperaturmesswert
ausschließlich intern durch 2,4 °C. Der echte Sensorwert bleibt unverändert;
die anderen Räume werden mit ihren echten Messwerten geprüft. Bei fehlendem
Sensor oder Temperaturdatenpunkt wird kein Testmesswert verwendet.

Die Testkopie behält den Stand vom 05.12.2026 mit einer Schwelle von 5 °C.
Das produktive Skript 4 im Branch `ccu/egn` verwendet seit der lokalen
Anpassung vom 07.12.2026 dagegen 7 °C. Die Testkopie prüft diese neue Schwelle nicht.

Vor dem Test Programm 4 deaktivieren, Skript 3 aktiv lassen und sicherstellen,
dass UG-Raum 1 Aus ist und keine aktive Kalenderphase hat. Die vier HK4-Variablen
müssen eingerichtet sein. Für einen neuen Alarm darf der Zielraum noch nicht in
`HK4-Frostschutz` enthalten sein.

Das Testskript über „Skript testen“ ausführen. Es schreibt echte HK4-Anforderungen,
Protokolle und gegebenenfalls einen nativen Alarm. Der nächste Skript-3-Lauf kann
dadurch echte Aktoren einschalten. Aktorzustand und Wärmeversorgung kontrollieren.
Den produktiven Programmcode von Skript 4 nicht durch die Testkopie ersetzen.

Zum Beenden das unveränderte produktive Skript 4 einmal manuell ausführen.
Bei einem echten Messwert ab 7 °C (örtliche Fassung `ccu/egn`) entfällt der Testbedarf; Skript 3 beendet ihn,
sofern kein Kalenderbedarf oder Dauer-Ein besteht. Andere Anforderungen erhalten,
die Liste nicht pauschal leeren. Den Alarm separat in der CCU-WebUI quittieren
und Programm 4 danach wieder aktivieren. Bei weiterhin kaltem Raum bleibt
echter Frostschutzbedarf bestehen.

### Weitere Skripte

`Sammlung-Hilfs-Skripte` enthält einige hilfreiche Skript Snippets.

Weitere Werkzeuge für seltene oder umgebungsspezifische Aufgaben sowie eine Sammlung von
Test-Skripten:

- `Tool-Test Raumvariable auslesen`
- `Tool-Test Raumvariable setzen`
- `Test-Temperatur Verschiebung berechnen`
- `Tool-Test Thermostatgruppe auslesen`
- `Tool-Test Thermostatgruppe schalten`

> [!WARNING]
> Die Skripte `Tool-Alle Systemvariablen löschen` und `Tool-Alle Systemvariablen und Programme löschen` entfernen unwiderruflich Daten aus der CCU.<br>
> Diese Skripte sollten nur mit Bedacht und nach einem Backup verwenden werden. Sie dienen dazu Testmaschinen zu säubern oder zu bereinigen, ohne die Gerätezuordnungen zu beeinflussen.<br>
> **Diese Programme sind wirklich nur mit äußerster Vorsicht und Expertenwissen zu benutzen.**<br>
> Um eine versehentliche Nutzung zu verhindern wurde der `quit`-Befehl am Anfang der Skripte ergänzt. Dieser muss vor der Ausführung bewusst entfernt werden.
