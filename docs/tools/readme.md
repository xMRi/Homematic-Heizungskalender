# Tools

Dieser Ordner enthält optionale Zusatz-Skripte rund um den Heizkalender. Sie sind
für den Betrieb nicht zwingend nötig, erleichtern aber Diagnose, Wartung und
Auswertung.

Die Wartungs- und Betriebsskripte können als eigene Programme in der CCU installiert werden.

## Wartung und Betrieb

| Skript | Zweck |
| :--- | :--- |
| `Tool-CloudMatic Diagramm Daten sichern` | Mit diesem Skript lassen sich aufgezeichnete CloudMatic Daten in entsprechenden Textdateien für eine spätere Auswertung archivieren.<br>Nutzung macht nur Sinn, wenn CloudMatic Diagramm Daten über einen längeren Zeitpunkt ausgewertet werden sollen. |
| `Tool-Heizgruppen Modus zurücksetzen` | Setzt ausgewählte `HmIP-HEATING`-Heizgruppen auf den konfigurierten Modus Manuell (`CONTROL_MODE=1`) oder Auto (`CONTROL_MODE=0`). Auch der Urlaubsmodus wird auf den gewünschten Zielmodus zurückgesetzt. Ist der Zielmodus bereits aktiv, wird kein erneuter Modusbefehl gesendet. Die Heizgruppe überträgt den Modus auf die zugehörigen Thermostate.<br>Das Programm sollte nachts einmal laufen. |
| `Tool-Reboot` | Führt konfigurierte aktive Programme vor dem verzögerten CCU-Neustart aus. |
| `Tool-Nach dem Reboot` | Schreibt nach dem CCU-Neustart bei aktiviertem Logging die Markierung „Reboot“ in vorhandene HK-, HK1-, HK2- und HK3-Logvariablen. Führt anschließend die konfigurierten aktiven Programme aus.<br>Für die Ausführung beim Neustart als aktives CCU-Programm ohne Startbedingung installieren. |
| `Tool-Gestörte Kommunikation beheben` | Versucht, Geräte mit UNREACH oder CONFIG_PENDING durch erneute Statusabrufe anzusprechen. Eine erfolgreiche Kommunikation oder Konfigurationsübertragung wird dabei nicht bestätigt.<br>Das Programm sollte stündlich einmal laufen. |
| `Tool-Servicemeldungen automatisch bestätigen` | Bestätigt Servicemeldungen der CCU automatisch. Eignet sich als automatisches Wartungsprogramm.<br>Für die Installation des Programmes sollte folgender Trigger verwendet werden:<br>Wenn "Systemzustand" "Servicemeldungen" im Wertebereich "größer als" 0 bei Aktualisierung auslösen |
| `Tool-Uptime loggen` | Protokolliert die Laufzeit der CCU.<br>Das Programm sollte alle 3h einmal laufen. |

### Optionale Systemvariablen anlegen

Führe `Tools/Tool-Init-Variablen.hsc` einmal in der CCU-WebUI unter
**Skript testen** aus. Das Skript legt diese Zeichenketten an:

| Systemvariable | Startwert |
| :--- | :--- |
| `Tool-Reboot` | `HK-Systemprotokoll sichern;Tool-CloudMatic Diagramm Daten sichern` |
| `Tool-Nach-dem-Reboot` | `Tool-Heizgruppen Modus zurücksetzen` |
| `Tool-Heizgruppen-Modus-Zurücksetzen` | Leer. Das Heizgruppen-Tool verwendet dann `automode`. |

Die Startwerte kannst du vor dem ersten Lauf unter `vl` ändern. Semikolons
trennen dort die drei Startwerte. Kommas innerhalb eines Startwerts werden
beim Anlegen zu Semikolons. Lass `vrp` für die festen Namen der
Reboot-Variablen leer. Falls das Heizgruppen-Tool einen Präfix verwendet,
ergänze diesen direkt am dritten Namen unter `nm`.

Vorhandene Werte bleiben erhalten und können in der WebUI bearbeitet werden.
Trenne dort die Einträge durch Semikolons. Programmnamen müssen einschließlich
der Leerzeichen mit den Namen in der WebUI übereinstimmen. Verwende bei einer
Installation mit Namenspräfix auch in der Programmliste den vollständigen
Namen von `HK-Systemprotokoll sichern`.

### Programme vor und nach dem Neustart

`Tool-Reboot` führt seine Zusatzprogramme vor dem Neustart aus,
`Tool-Nach dem Reboot` danach. Eine feste `listeProgramme` im Skript hat
Vorrang. Ist sie leer, liest das Tool die entsprechende Systemvariable.
Ohne befüllte Liste werden keine Zusatzprogramme ausgeführt. Dazu zählt
auch die Protokollsicherung vor dem Neustart.

Für die alte feste Vorgabe entferne das führende `!` an der kommentierten
Beispieldeklaration und kommentiere die leere Deklaration aus. Die Tools
führen nur vorhandene, aktive CCU-Programme aus.

### Heizgruppen konfigurieren

Das interne CCU-Systemgerät mit der Adresse `System` wird vor der
Gerätetypabfrage übersprungen. Es ist keine Heizgruppe und hat keine
XML-RPC-Adresse; die Abfrage würde sonst eine Warnung zur leeren
Schnittstellenadresse erzeugen. Gruppenauswahl und Moduskorrektur bleiben
unverändert.

Beim Tool `Tool-Heizgruppen Modus zurücksetzen` legt `RaumListe` die
Gruppenauswahl und den gewünschten Modus je Gruppe fest. Ist die feste Vorgabe
im Skript leer, wird die optionale Zeichenketten-Systemvariable
`Tool-Heizgruppen-Modus-Zurücksetzen` mit dem konfigurierten Namenspräfix gelesen.
Die Variable kann mit dem oben beschriebenen Init-Skript angelegt werden.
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

Beim Tool `Tool-Gestörte Kommunikation beheben` erzwingt die lokale Vorgabe
`log=1` das Logging. Mit `log=0` wird die Einstellung aus `HK-Logging` übernommen,
das Logging also nicht zwingend abgeschaltet. Fehlt `HK-Log`, wird nicht
protokolliert. Die beiden Systemvariablennamen erhalten den konfigurierten Präfix.

Das Kommunikations-Tool begrenzt die Kanal-Statusabrufe pro Skriptlauf getrennt
auf fünf bei `UNREACH` (`max=5`) und fünf bei `CONFIG_PENDING` (`maxCfg=5`). Gezählt
werden Kanalaufrufe, nicht Geräte; ein Gerät mit mehreren Kanälen kann das gesamte
Budget eines Zweigs verbrauchen. Die [verlinkte Originalanleitung](https://www.christian-luetgens.de/homematic/hardware/funkstoerungen/servicemeldungen/Servicemeldungen.htm)
begründet die Fünfergrenze für `UNREACH` mit dem Schutz vor erneuter Duty-Cycle-Belastung. Es
handelt sich nicht um eine feste CCU- oder Gerätebeschränkung. Ein stündlicher
Folgelauf setzt nicht hinter dem zuletzt geprüften Kanal fort. Dauerhaft gestörte
Geräte können das Budget erneut verbrauchen; eine schrittweise Prüfung aller
Geräte ist deshalb nicht garantiert. Grenzen und Auswahlstrategie bleiben
unverändert.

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
