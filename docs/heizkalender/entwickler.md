# Entwickler-Dokumentation

Diese Seite richtet sich an Mitwirkende, die am Code des Heizkalenders arbeiten:
an den HomeMatic-Skripten oder an den Installern für Windows und Linux.

## Hilfreiche Tools zur Entwicklung

Die nachfolgenden Tools wurden eingesetzt für die Programmierung des Heizkalenders:

- [NotePad++ als Editor](https://notepad-plus-plus.org/) für Skripte
- [Notepad++ Sprach-Erweiterung - Lexxer Plugin](https://github.com/xMRi/HomematicNPPLexerPlugin) für den Homematic Syntax.
- [Script Developer CCU - SDV 5.0](https://github.com/HMMike/Script-Developer-CCU) für den Test und das Debuggen von Skripten und der Eigenschaften der CCU über die Inspektor Funktion.
    Ich kann die Nutzung dieses Tools jedem Homematic Entwickler nur anraten.
- [Visual Studio 2026](https://visualstudio.microsoft.com/de/vs/community/) für die Entwicklung und Programmierung der `HeizkalenderInstallation.exe`

## Architektur-Überblick

Der Heizkalender besteht aus drei Teilen:

1. **HomeMatic-Skripte** (`.hsc`-Dateien), die direkt auf der CCU laufen.
2. **Heizkalender-Installer** für Windows (MFC oder Qt) und Linux (Qt) zum
   Einrichten und Aktualisieren der Skripte und Systemvariablen auf der CCU.
3. **Heizkalender Addon**, eine optionale Web-Oberfläche, die als CCU-Addon
   installiert wird und Statusanzeige, Log-Auswertung und Grundeinstellungen
   direkt im Browser bietet.

```mermaid
flowchart TD
    subgraph PC["Windows oder Linux"]
        Installer["Heizkalender-Installer"]
    end

    subgraph Extern["Externe Quellen"]
        KAL["Kalender\n(ChurchTools / Google /\nChurchDesk / iCal)"]
        OpenMeteo["Open-Meteo API"]
    end

    subgraph Browser["Browser (Anwender)"]
        Addon["Heizkalender Addon"]
    end

    subgraph CCU["CCU3"]
        SysVar[("Systemvariablen\nHK1-*, HK2-*, HK3-*, HK4-*, HKG-Raum-*")]
        Programme[("Programme\nHK-Skript 1, HK-Skript 2, HK-Skript 3, HK-Skript 4, HK-*")]
        Skript1["HK-Skript 1\n(alle 30 min)"]
        ATSkript["HK-Außentemp.-Skript\n(stündlich)"]
        Skript2["HK-Skript 2\nBerechnet Heiz-/Schaltzeiten\n(alle 5 min)"]
        Skript3["HK-Skript 3\nSchaltskript\n(alle 5 min)"]
        Skript4["HK-Skript 4\nFrostschutzanforderungen\n(alle 30 min)"]
        Aktoren["Thermostate / Aktoren"]
    end

    Installer -->|"richtet ein und aktualisiert\n(bei Installation, Konfiguration\nund Updates)"| SysVar
    Installer -->|"richtet ein und aktualisiert"| Programme
    KAL -->|"Termine"| Skript1
    Skript1 -->|"schreibt HK1-Schaltliste"| SysVar
    OpenMeteo -->|"Außentemperatur"| ATSkript
    ATSkript -->|"schreibt HK2-Aussentemperatur\n+ optional: -Aktuell"| SysVar
    SysVar -->|"liest HK1-Schaltliste"| Skript2
    Skript2 -->|"schreibt HK2-Schaltliste"| SysVar
    SysVar -->|"liest HK2-Schaltliste\nund HK4-Frostschutz"| Skript3
    SysVar -->|"liest HK2-HKG-Liste\nund Raumkonfiguration"| Skript4
    Aktoren -.->|"Ist-Temperatur"| Skript4
    Skript4 -->|"schreibt HK4-Frostschutz\nAlarm und Log"| SysVar
    Skript3 -->|"konfiguriert / schaltet"| Aktoren
    Skript3 -->|"schreibt HKG-Raum-* Status"| SysVar
    Aktoren -.->|"Ist-Temperatur"| Skript2
    SysVar -.->|"liest"| Addon
```

Die Skripte kommunizieren ausschließlich über **Systemvariablen** auf der CCU.
Der Laufzeit-Ablauf:

1. Eine **Skript-1-Variante** liest Termine aus einer externen Quelle
   (ChurchTools, ChurchDesk, iCal oder Google) und schreibt sie in die
   Systemvariable `HK1-Schaltliste`.
2. **HK-Skript 2** läuft alle 5 Minuten, liest `HK1-Schaltliste`, berechnet die Schaltzeiten und speichert diese in `HK2-Schaltliste`.
3. **HK-Skript 3** läuft alle 5 Minuten, liest `HK2-Schaltliste` und die optionale
   Anforderungsliste `HK4-Frostschutz`. Nur dieses Skript schaltet die Aktoren
   und schreibt den Raumstatus.
4. **HK-Skript 4_Frostschutz** prüft bei manuell eingerichtetem, aktivem
   CCU-Programm alle 30 Minuten die Temperaturquellen der HS-Räume und schreibt
   ausschließlich Frostschutzanforderungen, Alarm und Log. Es schaltet selbst
   keine Aktoren und schreibt keinen Raumstatus.
5. Das **Addon** liest dieselben Systemvariablen lesend aus und stellt sie im
   Browser dar; es schreibt nichts in die Skript-Variablen zurück.

Es wird immer nur eine Skript-1-Variante eingesetzt. Alle Skripte eines
Release-Standes gehören zusammen und müssen gemeinsam eingespielt werden.

Die hier genannten Systemvariablennamen sind Basisnamen. Bei einer Installation mit Namenspräfix wird dieser direkt vorangestellt, auch bei Raumvariablen und deren Referenzen in Listen. Das Addon wählt die anzuzeigende Installation über die optionale, manuell gepflegte Zeichenketten-Systemvariable [`HK-Addon-Prefix`](../addon/anwenderhandbuch.md#hk-addon-prefix). Diese Auswahlvariable selbst bleibt unpräfigiert und wird weder vom Installer noch von den Initialisierungsskripten angelegt oder geändert. Fehlend oder leer bedeutet die Installation ohne Präfix; die Auswahl ändert keine Heizungssteuerung.

Die Zeitprogramme werden auf der CCU eingerichtet. Skript 1, 2 und 3 bilden
die Kalenderverarbeitung; Skript 4 aktualisiert unabhängig davon die
Frostschutzanforderungen. Eine im Skriptcode garantierte Ausführungsreihenfolge
oder ein garantierter Heizbeginn ergibt sich daraus nicht. Eine neue oder
entfernte Frostschutzanforderung wirkt beim nächsten regulären Lauf von Skript 3.

## Alarmmeldungen

Die optionalen Alarm-Systemvariablen ergänzen bereits erkannte Fehler oder
neue Frostschutzanforderungen um eine sichtbare Meldung. Kalenderveröffentlichung,
Wetter-Ersatzverhalten und
Protokollsicherung behalten ihre bisherigen Abläufe. Es gibt keinen Alarm
allein wegen eines leeren Kalenders und keine zusätzliche Sensor-Altersprüfung.

`Skripte/HK-Init-Variablen Alarmmeldungen.hsc` legt die vier
Standard-Fehleralarmvariablen manuell an. `Skripte/HK-Init-Skript 4_Frostschutz.hsc`
richtet zusätzlich `HK-Alarm-Frostschutz` ein. Beide verwenden native
`OT_ALARMDP`-Systemalarme mit binärer Alarmbedingung und inaktivem
Startwert an. `AlType(atSystem)` legt den Systemalarmtyp fest;
`AlArm(true)` aktiviert die Alarmüberwachung, während `State(false)` den
Alarmwert zunächst inaktiv hält. Dies beschreibt die gesetzten Eigenschaften,
nicht einen unabhängig nachgewiesenen identischen WebUI-Anlegeweg. Vorhandene Objekte,
Beschreibungstexte und aktive Alarme bleiben erhalten.

Der Windows-Installer richtet die drei bisherigen Alarmvariablen ein. Die vier
neuen HK4-Variablen werden manuell eingerichtet; die Installer-Metaskripte werden
durch diese Erweiterung nicht geändert. Eine spätere Installer-Anpassung ist
mit der Installerpflege abzustimmen. Einen Installationspräfix wie in den
zugehörigen Skripten setzen.

### HK-Alarm-Protokollsicherung

`HK-SystemProtokoll sichern.hsc` setzt den Alarm bei einem nicht verfügbaren
Sicherungsverzeichnis und bei den bereits erkannten Schreibfehlern beim
Dateiwechsel, blockweisen Speichern oder abschließenden Speichern. Die
ursprünglichen Abbrüche und Syslog-Meldungen bleiben bestehen. Ein leeres
Systemprotokoll oder keine neuen Einträge lösen keinen Alarm aus.

Das neue `vrp` im Konfigurationsbereich bezeichnet ausschließlich den
Systemvariablenpräfix. Es ist unabhängig vom vorhandenen Log-Dateipräfix.
Die Alarmtexte benennen den beobachteten Sicherungsfehler, nicht eine
unbelegte Ursache wie einen defekten USB-Stick.
Bei Schreibfehlern steht die betroffene Datei im Alarmtext. Technische
Details aus `stderr` bleiben im Protokoll und werden nicht in den Alarm übernommen.
Bei einem nicht verfügbaren Sicherungsverzeichnis enthält die Meldung dessen Pfad.

### HK-Alarm-Aussentemperatur

`HK-Außentemperatur-Open-Meteo.hsc` setzt den Alarm erst, wenn alle zehn
Abrufversuche ohne verarbeitbare Temperaturdaten beendet wurden. Einzelne
Fehlversuche mit anschließendem Erfolg lösen keinen Alarm aus. Fehlende
Geokoordinaten und das Alter eines vorhandenen Temperaturwerts sind nicht
Teil dieses Alarmfalls. Temperaturwerte, Abrufzeitstempel und die bisherige
Heizungsberechnung werden durch die Alarmierung nicht verändert.

### HK-Alarm-Termineinlesen

Alle `HK-Skript 1 <Varianten> .hsc` setzen den Alarm im bereits vorhandenen Fehlerzweig, nach Log- und DEBUG-Ausgabe und vor dem Abbruch.
Eine gültige leere Antwort löst keinen Alarm aus. Eine etwaige Sonderbefehlsperre
bleibt unverändert.

Tritt beim Einlesen der Termine ein Fehler auf, setzen alle Skriptvarianten die Alarmvariable `HK-Alarm-Termineinlesen`. Bereits eingelesene Termine bleiben erhalten, sofern sie noch nicht abgelaufen sind. Der Heizkalender kann die Heizung für diese Termine weiterhin wie geplant schalten. Ein kurzfristiger Ausfall der Internetverbindung beeinträchtigt den Heizbetrieb daher nicht, solange die anstehenden Termine bereits eingelesen wurden.

### HK-Alarm-Temperaturabfrage

Das `HK-Skript 2` verwendet die gemessene Ist-Temperatur des Raums, um die Vorheizzeit zu berechnen. Nach einem Neustart der CCU kann es einige Zeit dauern, bis der Temperatursensor wieder Funkkontakt hat. Bis dahin liefert die Temperaturabfrage den Wert `0 °C`.

Liegt mehr als eine Stunde nach dem Neustart weiterhin kein Messwert vor, verwendet das Skript für die Berechnung den höheren der beiden Werte aus Außentemperatur und Grundtemperatur des Raums.

Gleichzeitig löst das Skript den Alarm `HK-Alarm-Temperaturabfrage` aus und gibt den Namen des betroffenen Raums an. Sind mehrere Räume betroffen, zeigt der Alarm nur den zuletzt geprüften Raum mit fehlendem Messwert an.

### Wiederholungen und Quittierung

- Ein identischer bereits gesetzter Alarm wird nicht erneut gesetzt; auch
  Beschreibung und ReGa-Aktualisierung bleiben dann unverändert.
- Ein anderer Fehlertext desselben Bereichs ersetzt die Beschreibung des
  bestehenden Alarms, ohne zwischenzeitlich auf FALSE zu wechseln. Die
  vollständige Fehlerhistorie bleibt im Protokoll, nicht im Beschreibungstext.
- Erfolgreiche spätere Skriptläufe setzen den Alarm nicht automatisch zurück.
  Die drei Bereiche besitzen getrennte Variablen und verdecken sich nicht
  durch das Rücksetzen einer gemeinsamen Sammelvariable.
- Quittierung erfolgt über die CCU-WebUI, nicht durch das Addon. Wird der
  Variablenwert danach FALSE und tritt der Fehler weiterhin auf, setzt der
  nächste betreffende Skriptlauf den Alarm erneut. Das genaue
  WebUI-Quittierungsverhalten ist auf der Zielplattform zu prüfen.
- Eine fehlende oder falsch typisierte Alarmvariable verhindert nicht den
  bisherigen Skriptablauf. Eine zusätzliche Diagnose benötigt das vorhandene
  Logging beziehungsweise DEBUG des betreffenden Skripts.

Ab Addon 0.13.0 zeigt ein gemeinsamer [Warnblock](../addon/anwenderhandbuch.md#alarmmeldungen)
die gesetzten Heizkalender-Alarmvariablen lesend an. Er bildet nicht die gesamte
WebUI-Alarmliste mit Behebung und Quittierung ab und versendet keine E-Mail.
Lokale Quellblock-Mocks stehen unter `Tests/Alarmmeldungen-HSC/`; sie ersetzen
keinen CCU-Laufzeitnachweis.

## Systemvariablen-Formate

Die vier zentralen Schnittstellenvariablen haben ein festgelegtes Textformat.
Änderungen am Format erfordern immer eine gleichzeitige Anpassung aller
Skripte, die diese Variable lesen oder schreiben, sowie des Addons, das die
Variablen für die Anzeige im Browser parst.

### HK1-Sonderbefehle-Sperren

Optionale Logik-Systemvariable ausschließlich für `HK-Skript 1_ChurchTools.hsc`.
Ein konfigurierter Namenspräfix wird wie bei den übrigen HK1-Variablen vorangestellt.

| Zustand | Verhalten |
| --- | --- |
| Nicht vorhanden oder Falsch (`0`, „Erlaubt“) | Bestehende Sonderbefehlsauswertung bleibt aktiv. |
| Wahr (`1`, „Gesperrt“) | Die gesamte Sonderbefehlsauswertung wird übersprungen. Jeder Termin erhält den normalen Steuerungswert `0`. |

Die Sperre betrifft `#EIN#`, `#AUS#`, `#RESET#`, `#NORMAL#`, `#GT#`, `#NH#`,
`#NS#` und Temperaturvorgaben. Ein Termin mit `#NH#` oder `#NS#` wird bei aktiver
Sperre als normale Buchung veröffentlicht, statt ausgeschlossen zu werden.
Kalenderabruf, Ressourcenzuordnung und normale Schaltplanung bleiben unverändert.
Andere Kalenderabrufskripte werten diese Variable nicht aus.

Das ChurchTools-Skript liest die Variable einmal je Lauf. Die normale Vorgabe
`cap="0"` bleibt außerhalb des gesperrten Auswertungsblocks erhalten. Bereits
gesetzte Dauerzustände werden durch die Sperre nicht aufgehoben; sie sind vor
der Übernahme bei Bedarf getrennt zurückzusetzen.

`Skripte/HK-Init-Skript 1_ChurchTools.hsc` legt die Variable bei manueller
Einrichtung mit Falsch an. Die Sperre ist eine örtliche Sonderlösung und muss
bei Bedarf ausdrücklich aktiviert werden. Der vorhandene Existenzschutz erhält
bereits gesetzte Werte, auch Wahr. Der Windows-Installer legt die optionale Variable bewusst
nicht an; Installationen ohne sie behalten das bisherige Verhalten. Die
Sperrvariable ändert keine CCU- oder ChurchTools-Zugriffsrechte.

Die Änderung des Standardwerts im manuellen Init-Skript ist mit der
Installerpflege abzustimmen; sie erfordert keine Änderung der Installer-Metaskripte,
solange die Variable dort weiterhin nicht angelegt wird.

Lokale Quelltext- und Modellprüfungen stehen unter
`Tests/ChurchTools-Sonderbefehle-Sperren/`. Sie ersetzen keinen CCU-Laufzeittest.

### HK1-R-Liste

Ordnet jeder Kalender-Ressource einen lesbaren Namen zu. Skript 1 schreibt
diese Variable; Skript 2 und der Installer lesen sie.

```txt
ID1[=Name1];ID2[=Name2];...
```

| Feld | Inhalt |
| :--- | :--- |
| ID | Numerische Ressourcen-ID aus dem Kalendersystem |
| Name | Optionaler Klarname, getrennt durch `=` |

Trennzeichen zwischen Einträgen: `;`. Der Name-Teil kann entfallen; dann steht
nur die ID.

Beispiel: `16=Gr. Saal;17=Kl. Saal;18`

### HK2-HKG-Liste

Ordnet jeder Ressource aus `HK1-R-Liste` eine oder mehrere Raum-Systemvariablen zu.
Die Reihenfolge der Einträge entspricht der Reihenfolge in `HK1-R-Liste`.

Über das `+`-Zeichen lassen sich Räume zu einer Gruppe zusammenschalten: wird die
Ressource gebucht, berechnet Skript 2 die Schaltzeiten für alle Räume der Gruppe; Skript 3 steuert die zugeordneten Aktoren. So kann
z.B. bei einer Buchung des Großen Saals gleichzeitig das Foyer und das Gäste-WC
mitgeheizt werden, ohne dass dafür separate Kalendereinträge nötig sind.

```txt
HKG-Raum-A[+HKG-Raum-B];HKG-Raum-C;...
```

| Trennzeichen | Bedeutung |
| :--- | :--- |
| `;` | Trennt Einträge (je einer pro Ressource) |
| `+` | Verbindet mehrere Raum-Systemvariablen zu einer gemeinsam geschalteten Gruppe |

Beispiel: `HKG-Raum-GrSaal+HKG-Raum-Foyer+HKG-Raum-GaesteWC;HKG-Raum-KlSaal`

**Wichtig:** Die Verknüpfung zwischen `HK1-R-Liste` und `HK2-HKG-Liste` ist rein positionsbasiert.
Skript 1 sucht die ResID in `HK1-R-Liste`, merkt sich den Index und liest an gleicher Position
in `HK2-HKG-Liste` nach. Beide Listen müssen daher immer gleich viele Einträge haben und
in identischer Reihenfolge gepflegt werden.

```mermaid
graph LR
    subgraph HK1-R-Liste
        R0["Pos 0: 3=GroßerSaal"]
        R2["Pos 2: 4=Küche"]
    end

    subgraph HK2-HKG-Liste
        H0["Pos 0: HKG-Raum-GrSaal\n+HKG-Raum-Foyer\n+HKG-Raum-WCs"]
        H2["Pos 2: HKG-Raum-Küche"]
    end

    subgraph HKG-Raum-Variablen
        V1["HKG-Raum-GrSaal"]
        V3["HKG-Raum-Foyer"]
        V4["HKG-Raum-WCs"]
        V5["HKG-Raum-Küche"]
    end

    R0 -->|"gleiche Position"| H0
    R2 -->|"gleiche Position"| H2

    H0 --> V1
    H0 --> V3
    H0 --> V4
    H2 --> V5
```

### HKG-Raum-*

Jeder Raum hat eine eigene Systemvariable `HKG-Raum-<Name>`. Der Wert ist
eine semikolongetrennte Liste mit sechs Pflichtfeldern und optionalen weiteren
Geräte- beziehungsweise Variablenangaben:

```txt
Status;Modus;Heiztyp;Wohlfühltemp[/Grundtemp];Vorheizzeit[*Faktor[*MindestMin]];VorzeitAus[;AktorOderSensor[;WeitereAktoren...]]
```

| Feld | Index | Typ | Werte |
| :--- | :---: | :--- | :--- |
| Status | 0 | Integer | `0` = Aus, `1` = aktive Heizphase, `2` = Dauer-Aus, `3` = Dauer-Ein |
| Modus | 1 | String | `H` = Heizen, `S` = Schalten, `HS` = Heizen + Schalten |
| Heiztyp | 2 | String | `IP`, `RT`, `TC`, `IT` (Thermostate), `SW` (Schalt-Aktor) |
| Wohlfühltemp | 3 | Float | Zieltemperatur in °C |
| Grundtemp | 3 | Float | Optional, Suffix `/Grundtemp`: raumindividuelle Grundtemperatur in °C (z.B. `21/16`) |
| Vorheizzeit | 4 | Integer | Individuelle Vorheizzeit in Minuten (0 = automatisch per Heizkurve) |
| Faktor | 4 | Float | Optional, Suffix `*Faktor`: Skalierungsfaktor für den kurvenbasierten Anteil der Vorheizzeit (0,20–5,0). Gesamtvorheizzeit = Offset + Faktor × HK2-Kurve(Außentemperatur); z.B. `60*1.5` |
| MindestMin | 4 | Integer | Optional, zweiter Suffix `*Faktor*MindestMin`: Mindest-Vorlaufzeit in Minuten (1–480, Default 15); verhindert, dass faktor2HeizBedarf die Zeit bei IST nahe ZIEL wegrechnet |
| VorzeitAus | 5 | Integer | Minuten vor Terminende, nach denen abgeschaltet wird |
| Aktor-/Sensorkanal | 6 | String | In `H` Steuerungs- und Temperaturkanal, in `HS` nur Temperaturquelle; in `S` erstes Schaltobjekt (Schaltaktor oder Systemvariable) |
| Weitere Aktoren | 7+ | String | Zusätzliche Steuerobjekte; in `HS` beginnt hier die Schaltaktorenliste. Im Installer wird in `HS` die Temperaturquelle getrennt von den nachfolgenden Schaltobjekten erfasst. |

Die Indizes zählen ab 0: Index 6 ist das siebte Semikolonfeld. Normales Heizen setzt Status 1 beziehungsweise 0; `#AUS#` setzt 2, `#EIN#` setzt 3 und `#RESET#`/`#NORMAL#` hebt einen Dauerzustand auf. Die negativen Steuerungscodes in `HK1-Schaltliste` sind davon getrennt zu betrachten.

Trennzeichen innerhalb eines Wertes:

| Zeichen | Bedeutung |
| :--- | :--- |
| `;` | Trennt die Felder voneinander; bei Modus `HS` auch die Schaltaktoren (Felder 7+) |
| `/` | Trennt Wohlfühltemperatur und optionale Grundtemperatur |
| `*` | Trennt Vorheizzeit, Faktor und optionale Mindestvorlaufzeit |

Beispiele:

- `0;H;IP;18;0;30;...`
    Heizmodus, HmIP-Thermostat, 18 °C, keine abweichende Grundtemperatur, keine individuelle Vorheizzeit, 30 min vor Terminende aus, keine abweichende minimale Vorheizzeit (15min Default)
- `0;H;IP;21/16;60*1.5*45;30;...`
    wie oben, aber 21 °C Wohlfühltemperatur, 16 °C Grundtemperatur, 60 min Vorheizzeit mit Faktor 1,5, die Vorheizzeit beträgt mindestens 45min
- `0;HS;SW;21;0;30;BidCoS-RF.ABC12345:1;BidCoS-RF.DEF67890:1`
    Heizen + Schalten, keine abweichende Grundtemperatur, keine individuelle Vorheizzeit, 30 min vor Terminende aus, keine abweichende minimale Vorheizzeit (15min Default)
    Thermostat an Feld 6, ein Schaltaktor an Feld 7
- `0;S;SW;21;0;0;xyz`
    Systemvariable *xyz* zeitgesteuert ein- und ausschalten

#### Betriebsmodi im Detail

Der Modus (Feld 1) steuert grundlegend, wie der Heizkalender den Raum behandelt.
Jeder Modus hat unterschiedliche Auswirkungen auf Vorheizzeit-Berechnung,
Aktor-Ansteuerung und Sensorik.

Beim normalen Einschalten verarbeitet Skript 3 die Steuerobjekte einzeln. Fehlende Objekte oder Datenpunkte werden bei aktiviertem Logging beziehungsweise DEBUG gemeldet; vorhandene andere Aktoren werden weiterhin angesteuert. Es gibt keine vorgelagerte Gesamtprüfung, die bei einem fehlenden Aktor alle Befehle verhindert. Der Raumstatus wird anschließend wie bisher auf Ein gesetzt, auch wenn kein Steuerbefehl ausgegeben wurde. Dieser Softwarestatus ist keine Funk- oder Hardwarebestätigung. Der bestehende Reglervorrang sowie Ausschalten, Sonderbefehle, S und V bleiben unverändert.

##### `H` — Heizen

Steuert einen Thermostat (z.B. HmIP-eTRV) über dessen Solltemperatur.

| Eigenschaft | Verhalten |
| :--- | :--- |
| Aktor-Typ | Thermostatkanäle und Systemvariablen ab Feld 6; bei Thermostatkanälen Ansteuerung über `DPByHssDP` mit Thermostat-Parameter (`SET_POINT_TEMPERATURE`, `SET_TEMPERATURE` etc. je nach Heiztyp) |
| Sensor (Feld 6) | Temperatur und Luftfeuchte vom ersten Steuerkanal, sofern die jeweiligen Datenpunkte vorhanden sind. Steht dort eine Systemvariable, greift die bestehende Berechnung ohne Raum-Sensorwerte. |
| Vorheizzeit | Vollständig wirksam: Offset + Faktor × HK2-Kurve(AT), skaliert mit faktor2HeizBedarf (IST-Temperatur-Korrektur) |
| AT-Schwelle | Heizvorgang wird unterdrückt wenn Außentemperatur ≥ `HK2-A.Temp.Grenze` |
| Einschalten | Setzt Solltemperatur (Wohlfühltemp) am Thermostat |
| Ausschalten | Setzt Grundtemperatur am Thermostat |
| Heizkurvenkontrolle | Aktiv — protokolliert Heizbeginn, Zieltemperatur, Terminbeginn/-ende |

##### `HS` — Heizen + Schalten

Kombiniert eine Temperaturquelle in Feld 6 mit einem oder mehreren Schaltobjekten ab Feld 7. Typisch für Fußbodenheizungen mit separatem Stellantrieb.

| Eigenschaft | Verhalten |
| :--- | :--- |
| Aktor-Typ | Temperaturquelle in Feld 6, Schaltobjekte ab Feld 7 (Schaltaktoren oder Systemvariablen) |
| Temperaturquelle (Feld 6) | Homematic-Sensorkanal oder CCU-Systemvariable vom Typ Zahl für die Isttemperatur |
| Vorheizzeit | Wie `H`: Offset + Faktor × HK2-Kurve(AT), skaliert mit faktor2HeizBedarf (IST-Temperatur-Korrektur) |
| AT-Schwelle | Wie `H`: Heizvorgang wird unterdrückt wenn AT ≥ Grenze |
| Einschalten | Schaltet die Aktoren ab Feld 7 ein; Feld 6 liefert die Isttemperatur |
| Ausschalten | Schaltet die Aktoren ab Feld 7 aus; keine Soll- oder Grundtemperaturänderung an der Temperaturquelle |
| Grundtemperaturhaltung / Frostschutz | Keine geregelte Grundtemperatur. Das separat aktivierte Skript 4 meldet in der örtlichen Fassung bei einem Nicht-0-Messwert unter 7 °C Frostschutzbedarf; Skript 3 führt diesen Bedarf aus. |
| Heizkurvenkontrolle | Aktiv |

!!! warning "HS-Grundtemperatur ist keine geregelte Untergrenze"

    Die Temperaturquelle in Feld 6 liefert die Isttemperatur für die Vorheizberechnung.
    Skript 3 schaltet die Aktoren ab Feld 7 anhand der Schaltliste und der
    Dauerzustände, nicht aufgrund einer kalenderunabhängigen Temperaturregelung.
    Ohne aktive Heizphase werden die Schaltaktoren im normalen Zustand
    ausgeschaltet; Dauer-Ein bleibt davon ausgenommen. Die
    konfigurierte Grundtemperatur ist in HS eine Berechnungsgröße, kein Sollwert,
    der an die Temperaturquelle geschrieben und automatisch gehalten wird.

    Eine zusätzliche Schutzregelung müsste auch bei leerem Kalender alle
    vorgesehenen Räume prüfen und mit normalen Heizphasen, Dauerzuständen und
    der Nachtschaltung abgestimmt sein. Eine solche Regelung ist derzeit nicht
    implementiert. Sensorlose Räume, Wärmeversorgung und die tatsächliche
    Leitungsführung erfordern eine anlagenspezifische Prüfung; ein Softwarestatus
    allein belegt weder Heizwasserdurchfluss noch Leitungsschutz.

##### `S` — Schalten

Schaltet einen Aktor (z.B. Relais, Steckdose) ein/aus ohne
Temperatursteuerung.

| Eigenschaft | Verhalten |
| :--- | :--- |
| Aktor-Typ | Erstes Schaltobjekt an Index 6 |
| Sensor | Keine getrennte Temperaturquelle für die Vorheizberechnung; Index 6 enthält das erste Schaltobjekt |
| Vorheizzeit | Nur der feste Offset (Feld 4) wird verwendet; kein faktor1HK2Kurve, kein faktor2HeizBedarf, keine HK2-Kurve |
| AT-Schwelle | **Keine** — Schaltvorgang wird immer ausgeführt, unabhängig von der Außentemperatur |
| Einschalten | `State(1)` auf dem Schaltobjekt |
| Ausschalten | `State(0)` auf dem Schaltobjekt |
| Heizkurvenkontrolle | Übersprungen |

In `H` und `S` beginnt die Aktorenliste an Index 6, in `HS` nach der Temperaturquelle an Index 7. Schaltaktoren werden über `DPByHssDP("STATE")` angesteuert. CCU-Systemvariablen erhalten `State(1)` oder `State(0)` direkt auf dem Variablenobjekt. Beide Objekttypen können in einer Schaltliste stehen.

#### Gemeinsam verwendete Schaltaktoren

Mehrere Raumvariablen im Modus `S` oder `HS` können denselben Schaltkanal
verwenden. Beim normalen Terminende darf nicht der zuerst endende Raum diesen
Kanal ausschalten, solange ein anderer Raum noch eine aktive Schaltphase hat.
Skript 3 prüft den Bedarf deshalb je Schaltaktor, auch bei der Nachtschaltung
und der Auffanglogik nach Terminlöschung oder verpasstem Ausschaltzeitpunkt.

Die Identität wird anhand der Kanalobjekt-ID verglichen. Unterschiedliche
Namen oder Adressen desselben Kanalobjekts zählen als derselbe Aktor;
verschiedene Kanäle desselben Geräts bleiben getrennt. In `HS` wird die
Temperaturquelle an Index 6 nicht als Schaltaktor berücksichtigt.

Ein anderer Raum hält den Aktor bei einer gültigen, aktuell laufenden normalen
Schaltphase oder bei Dauer-Ein. Ein zukünftiger oder abgelaufener Termin sowie
Dauer-Aus allein erzeugen keinen Bedarf. Die bestehende Mindestdauer für das
normale Einschalten und das Ausschaltzeitfenster bleiben erhalten.

Phasen, die bereits im regulären Ausschaltfenster enden, halten andere Räume
nicht mehr zurück. Sonst könnten zwei fast gleichzeitig endende Räume sich
gegenseitig vor dem Ausschalten schützen, beide Status Aus erhalten und das
gemeinsame Relais eingeschaltet lassen. Ein weiteres, länger laufendes
Intervall desselben fremden Raums schützt den Kanal weiterhin.

Der endende Raum erhält trotzdem Status Aus. Nur gemeinsam benötigte Aktoren
bleiben an; weitere eigene Aktoren werden unabhängig davon ausgeschaltet.
Der Softwarestatus beschreibt daher den Bedarf dieses Raums, nicht zwingend
den Zustand eines gemeinsam verwendeten Relais. Fehlende Steuerobjekte und
Datenpunkte werden weiterhin einzeln behandelt, ohne neue Gesamtprüfung oder
Funkbestätigung.

Thermostatsteuerung (`H`) und die direkten Kalender-Sonderbefehle bleiben von dieser Terminende-Korrektur unberührt.
Insbesondere sind ausdrückliche Sonderbefehle kein Bestandteil der
raumübergreifenden Bedarfssicherung. Es sind keine neuen Systemvariablen oder
Installer-Anpassungen nötig. Lokale Quellblock-Mocktests stehen unter
`Tests/Skript3-Gemeinsame-Aktoren/`; sie ersetzen keinen CCU-Laufzeittest.

### HK1-Schaltliste

Übergabepuffer von `HK-Skript 1` an `HK-Skript 2`. Wird automatisch befüllt und
ausgelesen; niemals manuell verändern.

Jeder Eintrag besteht aus fünf Feldern und endet nach dem Modus mit einem Semikolon. Mehrere vollständige Einträge werden direkt aneinandergehängt; es gibt keinen zusätzlichen Eintragstrenner:

```txt
RessourcenID;Startzeit;Endezeit;Steuerung;Modus;RessourcenID;Startzeit;...
```

| Feld | Typ | Inhalt |
| :--- | :--- | :--- |
| RessourcenID | Integer | Ressourcen-ID (gemäß `HK1-R-Liste`) |
| Startzeit | Datum | Terminbeginn im Format yyyy-mm-dd hh:mm:ss |
| Endezeit | Datum | Terminende im Terminbeginn im Format yyyy-mm-dd hh:mm:ss |
| Spezielle Steuerbefehle | Numerisch / Fließkomma | `0` = normal, `-1` = `#AUS#`, `-2` = `#EIN#`, `-3` = `#RESET#`/`#NORMAL#`; positive Zahl = Temperaturvorgabe, auch mit Nachkommastellen |
| Modus | String | `H` = Heizen, `S` = Schalten, `HS` = Heizen+Schalten |

Trennzeichen:

| Zeichen | Bedeutung |
| :--- | :--- |
| `;` | Trennt die Felder und steht auch nach dem letzten Feld jedes Eintrags |
| Kein zusätzlicher Eintragstrenner | Nach dem abschließenden Semikolon beginnt die Ressourcen-ID des nächsten Eintrags |

Beispiele:

- Ein Eintrag: `4;2026-10-14 18:30:00;2026-10-14 20:30:00;0;H;` (Ressource 4, 14.10.2026 18:30 Uhr bis 20:30 Uhr, Heizmodus)
- Zwei Einträge hintereinander: `4;2026-10-14 18:30:00;2026-10-14 20:30:00;0;H;2;2026-10-14 18:30:00;2026-10-14 20:30:00;0;S;` (Ressource 4 Heizen, Ressource 2 Schalten, gleicher Startzeitpunkt)

Der ChurchTools-Adapter prüft Temperaturvorgaben vor der Formatierung strikt auf $0 < T < 30$. Genau 0 und 30 sowie Werte außerhalb dieser Grenzen werden als normale Steuerung 0 behandelt, nicht als Temperaturvorgabe. Gerätegrenzen und Rundung sind davon getrennt; die gerundete Ausgabe kann an eine Grenze reichen. In den hier ausgeführten Prüfläufen wurde die Dezimalkomma-Verarbeitung nicht adapterübergreifend getestet, daher wird für Beispiele der Dezimalpunkt verwendet.

### HK1-Vorlaufzeit

Um die Vorlaufzeiten korrekt schalten zu können müssen auch alle Termine in der Zukunft aus dem entsprechenden Zeitfenster gelesen werden. Sind Vorheizzeiten sehr lange, muss dieses Zeitfenster evtl. vergrößert werden.

Optionale Systemvariable (Typ Integer, Einheit: min). Legt fest, wie weit Skript 1
beim Einlesen des Kalenders in die Zukunft schaut (Zeithorizont für die
Terminabfrage). Wird die Variable nicht angelegt, verwendet Skript 1 den
hardcodierten Default von 720 min (12 Stunden).

| Feld | Wert |
| :--- | :--- |
| Typ | Integer |
| Einheit | min |
| Default (ohne Variable) | 720 |
| Wertebereich | 0 bis 1380 (23 Stunden) |

Alle fünf Skript-1-Varianten lesen die Variable beim Start; ist sie nicht vorhanden, bleibt der Default (720min) aktiv. Setzt der Administrator die Variable auf einen kleineren Wert (z.B. 120 min), schaut Skript 1 nur 2 Stunden voraus und trägt Termine nicht mehr frühzeitig in die Schaltliste ein, so das die Vorheizzeiten eingehalten werden können. Zu große Werte machen auch keinen Sinn, weil diese alle Skripte mit Terminen belasten, die noch nicht fällig sind. Dies kann führt dann zu unnötigen Protokolleinträgen.

Das `HK-Skript2` vergrößert diese Variable automatisch, wenn eine Vorheizzeit errechnet wird die größer ist als der aktuelle Wert von `HK1-Vorlaufzeit`. Der Wert wird dabei auf volle 30min aufgerundet. D.h. beim nächsten Einlesen der Termine werden dann weitere Termine in der Zukunft berücksichtigt und damit größere Vorheizzeiten automatisch ermöglicht.

### HK2-Kurve

Acht semikolongetrennte Ganzzahlen (Vorheizzeiten in Minuten) für die festen
Außentemperatur-Stützpunkte −10, −5, 0, 8, 10, 12, 15, 17,5 °C.

```txt
V1;V2;V3;V4;V5;V6;V7;V8
```

Zwischen den Stützpunkten interpoliert HK-Skript 2 linear. Der erste Wert
(tiefste Außentemperatur) ist die längste Vorheizzeit. Installer-Default:
`162;130;100;59;50;41;30;20`.

Beispielkurven und Berechnungshintergrund:
[Anwenderhandbuch](anwenderhandbuch.md#die-heizkurve-hk2-kurve),
[Heizsteuerung-Vorheizzeit.md](heizsteuerung-vorheizzeit.md)

### HK2-Kurvenanpassung

Optional. Faktor K für das Zwei-Geraden-Modell der `faktor2HeizBedarf`-Berechnung (0,3 bis 1,0).

Steuert, wie stark die Vorlaufzeit bei bereits vorgeheizten Räumen reduziert wird:
bei 1,0 ergibt sich eine lineare Gerade (maximale Reduzierung), bei 0,8 die Standardkurve mit
mehr Reserve in der Mitte, bei 0,6 wird die Reduzierung abgemildert (längere Vorlaufzeiten
bei IST-Temperaturen über 15 °C).

Fehlt die Variable auf der CCU, verwendet `HK-Skript 2` automatisch den Wert 0,8.
Werte außerhalb des Bereichs 0,3..1,0 werden auf diesen Bereich begrenzt.

Empfehlung: 0,6 für Gebäude mit Brennwertkessel, schwerer Bausubstanz und schwachen Heizkörpern.

### HK4-Frostschutz

Optionale Zeichenkettenvariable mit den Frostschutzanforderungen von
`HK-Skript 4_Frostschutz.hsc`. `HK-Init-Skript 4_Frostschutz.hsc` legt sie leer
an. Einträge sind vollständige Raumvariablennamen, getrennt durch Semikolon:

```text
HKG-Raum-A;HKG-Raum-B
```

Bei einer Installation mit Präfix enthalten die Referenzen diesen Präfix.
Skript 4 liest `HK2-HKG-Liste`, löst `+`-Zuordnungen auf und prüft jeden
konfigurierten HS-Raum einmal. Es liest ausschließlich Feld 6 über
`ACTUAL_TEMPERATURE` oder ersatzweise `TEMPERATURE`. Ein vorhandener Messwert
unter 7 °C und ungleich 0 erzeugt eine Anforderung. H und S bleiben unberührt.
Die 7-°C-Schwelle ist eine örtliche Anpassung vom 07.12.2026 auf Empfehlung
der Energieberatung; zuvor galten 5 °C. Sie bleibt beim Umbau auf den
Standard `37df361` im Branch `feat/frostschutz` erhalten.
Die Skriptvariable `real fsGrenze=7.0;` im Kopf von Skript 4 legt die
Schwelle in Grad Celsius fest. Sie ist keine CCU-Systemvariable. Bei einer
Anpassung gelten Anforderung und Entfall relativ zu diesem Wert.

Die Liste wird bei jedem Lauf aus den aktuellen Messwerten neu aufgebaut.
Ein Raum ab 7 °C, mit 0 °C, leerer Temperaturquelle oder fehlendem
Sensor-/Datenpunktobjekt erhält keine Anforderung. Die Temperaturquelle muss
ein Gerätekanal (`OT_CHANNEL`) sein; eine Systemvariable an dieser Position
ist keine gültige Temperaturquelle. Ein bisheriger Eintrag
wird dann entfernt; eine Diagnose benötigt Logging oder DEBUG. Es gibt keine
Sensoraltersprüfung und keinen Grund-/Außentemperatur-Ersatzwert.

Bewusst leere Sensorfelder werden ohne wiederkehrende Diagnose übersprungen.
Bei eingetragener, aber fehlender oder nicht als Gerätekanal geeigneter
Temperaturquelle, fehlendem Temperaturdatenpunkt
oder einem Messwert von 0 bleibt die Diagnose über Logging beziehungsweise DEBUG
erhalten. Der Entfall einer bisherigen Anforderung wird weiterhin protokolliert.

Eine Anforderung bleibt während einer regulären Kalenderphase bestehen,
solange der Raum kalt ist. Skript 3 berücksichtigt normalen Kalenderbedarf
oder gültigen Frostschutzbedarf und bleibt alleiniger Schreiber von Aktoren
und Raumstatus. Es prüft die Anforderungen direkt bei der Verarbeitung gegen
die konfigurierten, vorhandenen HS-Räume, verwendet die vorbereitete
`RaumAktorenListe` und überspringt die Temperaturquelle. Beim Kalender-AUS
wird der aktuelle HS-Modus zusammen mit dem exakten Raumnamen in der
Anforderungsliste geprüft.
Die folgenden Schaltziele können Gerätekanäle und boolesche Systemvariablen
in derselben Liste sein. Bei Frostbeginn setzt Skript 3 Kanal-`STATE` auf `1`
und Variablen direkt auf `true`. Beim Ende des gesamten Bedarfs setzt die
Standardsteuerung diese Ziele wieder auf `0` beziehungsweise `false`.
Normales Terminende, Nachtschaltung und Auffangprüfung dürfen eine gültige
Anforderung desselben Raums nicht beenden. Wird sie entfernt, bleibt ein
noch aktiver Kalenderbedarf erhalten; andernfalls greift die Auffangprüfung.

Frostschutz setzt den Raumstatus auf Ein. Dauer-Aus wird bei Schutzbeginn wie
bisher dauerhaft aufgehoben, nicht gespeichert oder wiederhergestellt.
Auch ein neu eintreffendes `#AUS#` hat bei gültigem Frostbedarf keinen Vorrang:
Skript 3 unterdrückt den Ausschaltbefehl und setzt den Raumstatus auf Ein,
ohne die Aktoren erst aus- und wieder einzuschalten. Ohne diesen Sonderbefehl
bleibt Dauer-Ein erhalten. Der Raumstatus ist kein Nachweis der Aktorausführung.
Es gibt keine zusätzliche raumübergreifende Bedarfsprüfung gemeinsam verwendeter
Schaltkanäle.

Die Anforderungen besitzen weder Beginn-/Endzeit noch automatische Gültigkeitsdauer.
Die alte `-4`-Planung in Skript 2 entfällt; Skript 3 enthält keine gesonderte
Behandlung alter `-4`-Einträge mehr. Das Format der normalen `HK2-Schaltliste` bleibt
unverändert. Frostschutz beeinflusst weder Kalender-Vorlaufzeit noch
`HK2-Schaltzeiten`.

#### Aktivieren und beenden

Das eigene Initialisierungsskript richtet nur Variablen ein und startet kein
CCU-Programm. Skript 4 wird manuell als regelmäßig laufendes Programm
eingerichtet, empfohlen alle 30 Minuten. Der bisherige Schalter
`HK2-Frostschutz-Aktiv` entfällt. Eine leere Liste bedeutet fehlenden Bedarf,
nicht zwingend ein deaktiviertes Programm.

Zum Beenden zuerst das CCU-Programm für Skript 4 deaktivieren und anschließend
`HK4-Frostschutz` in der WebUI leeren. Skript 3 muss weiterlaufen; beim nächsten
Lauf beendet es ausschließlich den weggefallenen Frostschutzbedarf. Normale
Kalenderphasen und Dauer-Ein werden dadurch nicht abgeschaltet. Nur das
Programm zu deaktivieren genügt nicht: Bereits gespeicherte Anforderungen
bleiben sonst bestehen. Dasselbe gilt bei einem Ausfall von Skript 4.

#### Umstellung von den bisherigen Schutzstunden

Vor einer manuellen CCU-Übernahme die bisherigen Skripte sichern und die
betroffenen Programme für den Austausch pausieren. Skript 2 ohne die alte
Frostschutzplanung und Skript 3 mit HK4-Unterstützung gemeinsam übernehmen,
bevor das neue Skript-4-Programm aktiviert wird. Lokale Präfixe und
Einstellungen beibehalten.

Eine vorhandene Alarmvariable `HK2-Alarm-Frostschutz` oder `HK4-Alarm-Frostschutz`
kann vor der neuen Initialisierung in der WebUI in `HK-Alarm-Frostschutz` umbenannt werden,
mit unverändertem Präfix. So bleiben Objekt und aktiver Alarm erhalten.
Der Zielname darf dabei noch nicht existieren. Skript 4 für den Austausch
pausieren, den Alarm umbenennen und die aktuelle Skript-4-Fassung zusammen mit
den angepassten Addon-Dateien übernehmen. Das Init benennt alte Objekte nicht
automatisch um. Es legt die vier Variablen für Skript 4 nur an, wenn sie fehlen.
Der Alarm bleibt im separaten Init 4, nicht im gemeinsamen Alarm-Init oder
in den Installer-Metaskripten. Die alte Logikvariable
`HK2-Frostschutz-Aktiv` wird nicht mehr ausgewertet und nicht automatisch
gelöscht. Vor dem Start von Skript 3 muss Skript 2 die `HK2-Schaltliste`
ohne alte `-4`-Einträge neu aufgebaut haben; diese werden nicht mehr gesondert
abgefangen.

Erst nach Einrichtung der neuen Variablen Skript 2 und 3 wieder regelmäßig
laufen lassen und das Skript-4-Programm bewusst aktivieren. Eine solche
produktive Übernahme benötigt eine eigene Freigabe; die lokale Umsetzung
belegt keinen aktuellen CCU-Konfigurationsstand.

!!! warning "Grenzen der Schutzheizung"

    Die Wärmeversorgung muss verfügbar sein. Raumluftwerte und Softwarestatus
    belegen weder Leitungstemperatur noch Heizwasserdurchfluss. Sensorlose Räume,
    tatsächliche 0 °C und veraltete hohe Messwerte können ungeschützt bleiben.
    Bei gemeinsam verwendeten Kanälen kann die Abschaltung eines anderen Raums
    den Aktor ausschalten. Eine dauerhaft stehen gebliebene Anforderung kann
    dagegen unbegrenzt Heizbedarf erzeugen. Es gibt keine automatische
    Zeitbegrenzung, keine Grundtemperaturregelung und keinen garantierten Leitungsschutz.

### HK-Alarm-Frostschutz

Optionaler nativer Systemalarm, vom eigenen Skript-4-Init bei Neuanlage inaktiv
eingerichtet. Skript 4 fasst die im aktuellen Lauf neu hinzugekommenen
Anforderungen mit Raumnamen und Messwerten zusammen. Bereits vorhandene
Anforderungen lösen nicht bei jedem Lauf erneut einen Alarm aus. Es gibt
keine festen Schutzstunden, erfundenen Endzeiten oder unbegrenzte Historie.

Eine fehlende oder falsch typisierte Alarmvariable verhindert das Schreiben
der Anforderungsliste nicht. Die Diagnose benötigt Logging oder DEBUG.
Temperaturanstieg, Entfernen eines Listeneintrags und Deaktivieren des Programms
quittieren den Alarm nicht automatisch. Das Addon zeigt ihn lesend als
„Alarm Frostschutz“ an.
Der Name wurde am 08.12.2026 an das gemeinsame `HK-Alarm-*`-Schema angepasst;
die Zuständigkeit von Skript 4 und das Auslöseverhalten bleiben unverändert.

### HK4-Log

Zeichenkettenvariable für die Protokolleinträge von Skript 4. Das eigene Init
legt sie leer und mit aktivierter Protokollierung an. Skript 4 beschreibt sie
bei eingeschaltetem Logging; die allgemeinen Protokollsicherungs- und
Addon-Logseiten bleiben die Auswertungswege. Im HK-Log steht ein eigener
Filter für Skript 4 zur Verfügung. Die Variable selbst enthält nur den
zuletzt geschriebenen Text, keine vollständige Historie.

Bei aktivem Logging schreibt jeder abgeschlossene Skript-4-Lauf mindestens
einen Eintrag. Wenn keine Ereignis- oder Diagnosemeldung geschrieben wurde,
folgt eine Abschlussmeldung mit `system.Date()`: „kein Frostbedarf“ bei leerer
Liste oder „Frostbedarf unverändert“ mit den bestehenden Anforderungen.
Vorhandene Start-, Entfall- und Diagnosemeldungen werden dadurch nicht
überschrieben. „Kein Frostbedarf“ bestätigt weder vollständige Sensoren noch
einen Heizungszustand. Ohne Logobjekt oder freigegebenes Logging entfällt
diese Laufmeldung.

### HK4-Logging

Optionale Logikvariable zur Freigabe des Skript-4-Loggings, bei manueller
Neuanlage TRUE wie bei den bisherigen Loggingvariablen. Sie steuert
`HK4-Log`, nicht die Frostschutzfunktion. Ein fehlendes Logobjekt verhindert
weder Anforderungen noch Alarmierung. DEBUG bleibt eine getrennte
Skripteinstellung.

Alle vier HK4-Variablen werden durch `HK-Init-Skript 4_Frostschutz.hsc`
manuell eingerichtet und bleiben außerhalb der Installer-Metaskripte.
Vorhandene Objekte und aktive Alarme werden nicht gelöscht oder zurückgesetzt.
Lokale Quellblock-/Metadatenprüfungen stehen unter `Tests/HS-Frostschutz/`
und `Tests/Frostschutz-Init/`; sie sind keine CCU-Laufzeitnachweise.

### HK2-Schaltliste

Übergabepuffer von `HK-Skript 2` an `HK-Skript 3`. Wird automatisch befüllt und
ausgelesen; niemals manuell verändern.

Einzelne Einträge werden durch # (Raute) getrennt, einzelne Felder durch ; (Semikolon).

```txt
Raumvariable;Terminstartzeit;Terminende;Sonderbefehl;Heiz-/Schaltstart;Heiz-/Schaltende;Außentemperatur;Isttemperatur#...
```

| Feld | Index | Typ | Bedeutung |
| ---- | ----- | --- | --------- |
| Raumvariable | 0 | String | HKG-Raum Variable für diesen Termin |
| Terminstartzeit | 1 | Zeitstempel | Original Startzeit des Termins aus `HK1-Schaltliste` |
| Terminende | 2 | Zeitstempel | Original Endzeit des Termins aus `HK1-Schaltliste` |
| Sonderbefehl | 3 | String | Sonderbefehl aus `HK1-Schaltliste` (Dauer-Ein/Dauer-Aus/Raumtemperatur abweichend definiert) |
| Heiz-/Schaltstart | 4 | Zeitstempel | In `HK-Skript 2` berechnete Startzeit für Heizen/Schalten unter Berücksichtigung der Vorheizzeit und Raumparameter |
| Heiz-/Schaltende | 5 | Zeitstempel | In `HK-Skript 2` berechnete Startzeit für Heizen/Schalten unter Berücksichtigung der Raumparameter |
| Außentemperatur | 6 |  String | Außentemperatur bei der letzten Aktualisierung  |
| Isttemperatur | 7 |  String | Isttemperatur bei der letzten Aktualisierung (damit Temperatur bei Heizstart) |

Beispiel:

```txt
HKG-Raum-Küche;2026-11-04 10:00:00;2026-11-04 12:00:00;0;2026-11-04 09:02:00;2026-11-04 11:30:00;8.1;18.4#HKG-Raum-Küche;2026-11-04 18:00:00;2026-11-04 20:30:00;0;2026-11-04 17:02:00;2026-11-04 20:00:00;8.1;18.4#HKG-Raum-Foyer;2026-11-04 18:30:00;2026-11-04 20:30:00;0;2026-11-04 17:32:00;2026-11-04 20:00:00;8.1;16.0#HKG-Raum-KlSaal;2026-11-04 18:30:00;2026-11-04 20:30:00;0;2026-11-04 17:32:00;2026-11-04 20:00:00;8.1;20.0#HKG-Raum-WCs;2026-11-04 18:30:00;2026-11-04 20:30:00;0;2026-11-04 17:32:00;2026-11-04 20:00:00;8.1;16.0#
```

### HK2-Schaltzeiten

Wird von `HK-Skript 2` am Ende jedes Skriptlaufs geschrieben (sofern die Variable auf der CCU vorhanden ist). Enthält die berechneten Schaltzeiten aller Ressourcen des letzten Skriptlaufs. Die Variable ist rein informativ und wird vom Benutzer nicht manuell gesetzt.

Einträge sind durch `~` getrennt, Felder innerhalb eines Eintrags durch `;`:

```txt
RaumVarName;VorlaufMin;HeizenAb;TerminAb;TerminBis;VorlaufzeitAusMin~...
```

| Feld | Typ | Bedeutung |
| ---- | --- | --------- |
| RaumVarName | String | Name der HKG-Raum-Systemvariable (z.B. `HKG-Raum-GrSaal`) |
| VorlaufMin | Integer | Berechnete Vorheizzeit in Minuten (0 bei Schaltmodus) |
| HeizenAb | Zeitstempel | Berechneter Einschaltzeitpunkt (`YYYY-MM-DD HH:MM:SS`) |
| TerminAb | Zeitstempel | Terminbeginn (ohne Vorlaufverschiebung) |
| TerminBis | Zeitstempel | Terminende |
| VorlaufzeitAusMin | Integer | Vorlaufzeit Aus in Minuten (vorzeitiges Heizende; 0 wenn nicht konfiguriert) |

Bei Multi-Raum-Zuordnungen (mehrere Räume je Ressource) enthält die Variable einen eigenen Eintrag pro Raum mit der jeweils individuell berechneten Vorheizzeit.

> **Hinweis (Stand 25.10.2026):** Das erste Feld wurde von der RessourcenID auf den Raumvariablennamen (`HKG-Raum-*`) umgestellt. Wer zwischen dem 23.10. und 25.10.2026 installiert hat, muss Skript 2 und das Addon gemeinsam aktualisieren, da das Addon den neuen Schlüssel erwartet.

Beispiel (drei Räume, davon zwei an derselben Ressource):

```txt
HKG-Raum-GrSaal;320;2026-10-18 04:10:00;2026-10-18 09:30:00;2026-10-18 12:00:00;0~HKG-Raum-Foyer;95;2026-10-18 07:55:00;2026-10-18 09:30:00;2026-10-18 12:00:00;0~HKG-Raum-WC;45;2026-10-18 08:45:00;2026-10-18 09:30:00;2026-10-18 12:00:00;0~
```

### HK-RäumeHeizkurvenkontrolle

Speichert den laufenden Zustand der Heizkurvenkontrolle für alle überwachten Räume. Wird von `HK-Heizkurvenkontrolle.hsc` geschrieben und bei jedem Skriptlauf aktualisiert. Die Variable ist flüchtig (kein USB-Backup).

```txt
#<Raumvariable>;<Status>;<MaxTemp>;<AUS_Termin>;<LetzterTempLog>;<HeizphaseAus>#...
```

| Feld | Typ | Bedeutung |
| ---- | --- | --------- |
| Raumvariable | String | Name der `HKG-Raum-*`-Systemvariable |
| Status | Integer (Bitmap) | Zustand des Raums in der aktuellen Heizphase |
| MaxTemp | Float | Bisherige Maximaltemperatur der überwachten Heizphase |
| AUS_Termin | Zeitstempel | Spätestes Original-Terminende der zusammenhängenden Heizphase |
| LetzterTempLog | Zeitstempel | Letzter Log der Raumtemperatur im Protokoll (stündlich) |
| HeizphaseAus | Integer (Unixsekunden, optional) | Zuletzt berechnetes Ende des zusammenhängenden Heizintervalls; interner Merker für den Phasenwechsel |

Für die Heizkurvenkontrolle bilden überlappende oder unmittelbar aneinander anschließende berechnete Heizintervalle eine gemeinsame Phase. Auch indirekte Überlappungen über weitere Einträge werden berücksichtigt. Das späteste Original-Terminende wird nur innerhalb dieser Phase ermittelt; getrennte zukünftige Heizphasen verlängern es nicht. Ein Wechsel des ausgewählten Bezugstermins innerhalb derselben Phase erzeugt keinen neuen Heizbeginn.

Die Grenzen und das Original-Terminende werden aus der aktuellen Schaltliste neu ermittelt. Wird ein überlappender Termin entfernt, bleibt dessen früheres Ende nicht als Maximum erhalten. Liegt der Beginn der ausgewählten Phase nach dem gespeicherten `HeizphaseAus`, werden Ereignismerker, Maximaltemperatur und der Temperatur-Logzeitpunkt zurückgesetzt. Das gilt auch, wenn der vorherige Aus-Zustand zwischen zwei Skriptläufen nicht beobachtet wurde.

Zusätzlich startet ein beobachteter Wechsel vom bereits protokollierten Aus-Zustand zum Softwarestatus Ein innerhalb des aktuellen Heizintervalls einen neuen Protokollzyklus. Das ist keine Funkbestätigung. Bei älteren Raumwerten ohne das zusätzliche Feld ergibt dessen `ToInteger()`-Konvertierung 0; ein laufender Zyklus wird allein wegen des fehlenden Feldes nicht zurückgesetzt. Bereits protokolliertes Aus mit anschließendem Ein wird weiterhin erkannt. Es wird keine neue Systemvariable benötigt, und bereits geschriebene Protokolle werden nicht nachträglich korrigiert.

**Status-Bitmap:**

| Bit | Wert | Bedeutung |
| --- | ---- | --------- |
| 0 | 1 | Heizung wurde angeschaltet |
| 1 | 2 | Zieltemperatur erreicht |
| 2 | 4 | Heizung ausgeschaltet bereits geloggt |
| 3 | 8 | Hinweis „kein Temperatursensor" bereits geloggt (wird nur einmal pro Heizphase eingetragen) |
| 4 | 16 | Terminende bereits geloggt |
| 5 | 32 | Terminbeginn bereits geloggt |

Beispiel: `#HKG-Raum-KlSaal;1;18.8;2026-11-23 18:00:00;2026-11-23 12:55:30;1795451400#HKG-Raum-Foyer;3;21.1;2026-11-23 18:00:00;2026-11-23 12:55:30;1795451400`

## Skript-Syntax (HomeMatic HSC)

- Kommentarzeichen ist `!`. Für die Editor-Syntaxhervorhebung wird zusätzlich ein
  C-Kommentar gesetzt, daher die kombinierte Form `!//`.
- Stringverkettung erfolgt mit `#` statt `+`.
- `break` und `continue` werden unterstützt (CCU3/RaspberryMatic, nicht CCU2).
- Sonderbefehle in Termintexten: `#EIN#`, `#AUS#`, `#RESET#`, `#GT#`, `#NS#`,
  `#NH#`, `#<Zahl><Text>#` (siehe
  [Anwenderhandbuch](anwenderhandbuch.md#sonderbefehle-in-terminen)).

Die Dateiendung `.hsc` ist eine bewusste Wahl (siehe
[Skript-Referenz](../skripte/readme.md)); historisch wurde `.c` verwendet.

## Build der `HeizkalenderInstallation.exe` (Windows, Visual Studio)

Das Installations-Projekt liegt in `HeizkalenderInstallation/`:

- Projektdatei: `HeizkalenderInstallation.vcxproj`
- Solution: `HeizkalenderInstallation.slnx`
- Zielplattform: Windows 10+, Win32/x64, MFC Unicode
- Konfigurationen: Debug/Release × Win32/x64

Die MFC-Version ist auf Windows beschränkt. Für die Qt-Version unter Windows und Linux siehe [Build und Release](../build-release.md).

Wichtige Klassen:

- `CPropertySheet` + `CPageBase`-Ableitungen: mehrseitiger Wizard (Connect, Räume,
  Ressourcen, Systemvariablen)
- `CScriptEngine`: führt HomeMatic-Skripte auf der CCU aus (HTTP POST)
- `CWGetEngine`: HTTP-Client (WinINet)
- `CData` / `TDataList<>`: Modell für Systemvariablen und Skripteinträge

## Versionierung

Es gibt keine Versionsnummern in den Dateinamen. Der Stand jedes Skriptes steht
als Datum im Datei-Header (`!// Stand:`). Kompatible Skripte finden sich immer in
einem GitHub-Release mit demselben Datums-Tag (`vJJJJ-MM-TT`).

Die Änderungshistorie über alle Stände hinweg steht im zentralen
[CHANGELOG.md](https://github.com/xMRi/Homematic-Heizungskalender/blob/main/CHANGELOG.md).

## Änderungs-Workflow

Wird eine `.hsc`-Datei (oder `HeizkalenderInstallation.exe`-Quelle) inhaltlich geändert, gehören dazu
immer die folgenden Schritte:

1. **Stand aktualisieren:** Datum in der `!// Stand:`-Zeile im Datei-Header auf das
   aktuelle Datum setzen.
2. **Changelog im Header fortschreiben:** Neuen `!// MRi: JJJJ-MM-TT`-Eintrag ganz
   oben in den Changelog-Block des Headers einfügen (neueste Einträge oben). Kurz
   beschreiben, *was* und *warum* geändert wurde.
3. **Zentrales [CHANGELOG.md](https://github.com/xMRi/Homematic-Heizungskalender/blob/main/CHANGELOG.md) fortschreiben:** Eintrag unter dem
   passenden Datums-Stand ergänzen (Keep-a-Changelog-Format, Kategorien
   Hinzugefügt/Geändert/Behoben/Entfernt).
4. **Dokumentation prüfen:** Neue oder umbenannte Systemvariablen müssen in der
   [Skript-Referenz](../skripte/readme.md) erscheinen.
5. **`HeizkalenderInstallation.exe` anpassen (nur bei neuen/geänderten Systemvariablen):** Die
   `HeizkalenderInstallation.exe`
   liest die Systemvariablen NICHT aus den `.hsc`-Dateien, sondern legt sie über
   eigene, fest einkompilierte Meta-Skripte an
   (`HeizkalenderInstallation/res/SYSVARS_Init_*.hsc` sowie `SYSVARS-Init.hsc` /
   `SYSVARS-InitValues.txt`). Wird eine neue Systemvariable eingeführt, umbenannt
   oder ihr Default geändert, muss sie dort von Hand ergänzt werden, sonst legt
   die `HeizkalenderInstallation.exe` sie nicht an.

**Konsistenz-Hinweis Systemvariablen:** Werden Variablen in den
`HK-Init-Skript 1_*.hsc` über die parallelen Arrays (`nm`/`be`/`tp`/`vl`/`vu`/`wr`/`pr`)
angelegt, muss jeder neue Eintrag in ALLEN Arrays an gleicher Index-Position
stehen. Beschreibungstexte (`be`) dürfen KEIN Semikolon enthalten, da es als
Array-Trenner interpretiert wird.

## Messdaten-Auswertung

Zur Analyse von Temperaturverläufen und Optimierung der Heizkurve können die
RRD4J-Diagrammdaten der CCU exportiert werden. Die Anleitung dazu ist in einem
eigenen Dokument beschrieben: [Messdaten-Auswertung](messdaten-auswertung.md)

## Heizkalender Addon

Das Heizkalender Addon ist eine eigenständige Komponente mit eigener Entwicklerdokumentation.
Sie beschreibt Verzeichnisstruktur, Paketformat, rc.d-Script, CGI-Seiten und die
Besonderheiten von Tcl 8.2 auf der CCU3.

Vollständige Dokumentation: [../addon/entwickler.md](../addon/entwickler.md)
