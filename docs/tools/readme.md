# Tools

Dieser Ordner enthält optionale Zusatz-Skripte rund um den Heizkalender. Sie sind
für den Betrieb nicht zwingend nötig, erleichtern aber Diagnose, Wartung und
Auswertung.

Diese Skripte können als eigenes Programm in der CCU installiert werden.

## Wartung und Betrieb

| Skript | Zweck |
| :--- | :--- |
| `Tool-CloudMatic Diagramm Daten sichern` | Mit diesem Skript lassen sich aufgezeichnete CloudMatic Daten in entsprechenden Textdateien für eine spätere Auswertung archivieren.<br>Nutzung macht nur Sinn, wenn CloudMatic Diagramm Daten über einen längeren Zeitpunkt ausgewertet werden sollen. |
| `Tool-Heizgruppen Modus zurücksetzen` | Setzt ausgewählte `HmIP-HEATING`-Heizgruppen auf den konfigurierten Modus Manuell (`CONTROL_MODE=1`) oder Auto (`CONTROL_MODE=0`). Auch der Urlaubsmodus wird auf den gewünschten Zielmodus zurückgesetzt. Ist der Zielmodus bereits aktiv, wird kein erneuter Modusbefehl gesendet. Die Heizgruppe überträgt den Modus auf die zugehörigen Thermostate.<br>Das Programm sollte nachts einmal laufen. |
| `Tool-Gestörte Kommunikation beheben` | Behebt Kommunikationsstörungen (UNREACH) und überträgt ausstehende Konfigurationsdaten (CONFIG_PENDING) an Geräte. Eignet sich als nächtliches Wartungsprogramm.<br>Das Programm sollte stündlich einmal laufen. |
| `Tool-Servicemeldungen automatisch bestätigen` | Bestätigt Servicemeldungen der CCU automatisch. Eignet sich als automatisches Wartungsprogramm.<br>Für die Installation des Programmes sollte folgender Trigger verwendet werden:<br>Wenn "Systemzustand" "Servicemeldungen" im Wertebereich "größer als" 0 bei Aktualisierung auslösen |
| `Tool-Uptime loggen` | Protokolliert die Laufzeit der CCU.<br>Das Programm sollte alle 3h einmal laufen. |

Beim Tool `Tool-Heizgruppen Modus zurücksetzen` legt `RaumListe` die
Gruppenauswahl und den gewünschten Modus je Gruppe fest. Ist die feste Vorgabe
im Skript leer, wird die optionale Zeichenketten-Systemvariable
`Tool-Heizgruppen-Modus-Zurücksetzen` mit dem konfigurierten Namenspräfix gelesen.
Sie kann bei Bedarf manuell angelegt werden; die Init-Skripte legen sie nicht an.
Das Format lautet beispielsweise `Heizgruppe-Saal=0;Heizgruppe-Büro=1;*=0`.

Die Werte der Liste sind boolesche Vorgaben, keine direkten Gerätemoduswerte:
`Heizgruppe=0` bedeutet Manuell (`CONTROL_MODE=1`), `Heizgruppe=1` bedeutet Auto
(`CONTROL_MODE=0`). Ein konkreter Gruppeneintrag hat Vorrang vor der Wildcard.
`*=0` setzt alle übrigen Gruppen auf Manuell, `*=1` auf Auto. Ohne passenden
Eintrag oder Wildcard bleibt eine Gruppe unverändert.

Sind die feste Liste und die optionale Systemvariable leer beziehungsweise fehlt
die Variable, werden alle passenden Heizgruppen nach `automode` im Skript
behandelt: `false` bedeutet Manuell (Standard), `true` bedeutet Auto.
Für vom Heizkalender gesteuerte Gruppen ist Manuell vorgesehen, damit kein
thermostateigenes Wochenprogramm die Solltemperaturvorgaben übersteuert.

Im Dateikopf der Programme finden sich weitere Informationen und Hinweise.

Die folgenden Programme sollten zusätzlich installiert werden, um einen vollkommen unbeaufsichtigten Betrieb zu ermöglichen:

- `Tool-Heizgruppen Modus zurücksetzen`
- `Tool-Gestörte Kommunikation beheben`
- `Tool-Servicemeldungen automatisch bestätigen`

## Sonstige Hilfsmittel

Weitere Werkzeuge für seltene oder umgebungsspezifische Aufgaben:

| Skript | Zweck |
| :--- | :--- |
| `Tool-WakeOnLAN BeamerPC` | Beispiel Programm mit dem man einen oder mehrere Rechner über ein Skript aufwecken kann. Dieses Programm könnte zum Beispiel über die CloudMatic angestoßen werden. |

> [!WARNING]
`Tool-Reboot` startet die CCU neu. Das Skript muss unbedingt mit einem zeitlichen Trigger versehen werden. Geschieht dies nicht, dann kann dies zu einem endlosen Reboot der CCU führen.
Am Skriptanfang wurde aus Sicherheitsgründen auch ein zusätzlicher `quit` Befehl eingebaut um eine versehentliche Nutzung auszuschließen. Der `quit` Befehl muss entfernt werden um dieses Skript zu benutzen.
