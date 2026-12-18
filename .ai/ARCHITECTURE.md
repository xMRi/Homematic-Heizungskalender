# Architektur des HomeMatic-Heizungskalenders

## Einstieg

Die CCU führt die Heizungssteuerung selbstständig aus. Die Installer richten
Programme und Systemvariablen ein. Das optionale Add-on zeigt Daten im Browser
an. Weder ein laufender Installer noch ein geöffneter Browser ist für die
Kalendersteuerung erforderlich.

- [Architekturdiagramm und Felddefinitionen](../docs/heizkalender/entwickler.md)
- [Skriptvarianten, Initialisierung und Zusatzprogramme](../docs/skripte/readme.md)
- [Installationsablauf und Unterschiede zwischen MFC und Qt](../docs/heizkalender-installation/entwickler.md)
- [Add-on, CGI-Seiten und ReGa-Zugriff](../docs/addon/entwickler.md)

Bei Abweichungen zwischen Beschreibung und Code die erzeugten Daten und ihre
Leser im selben Versionsstand vergleichen. Historische Beispiele in
`Backup-Originale/` und `docs/archiv/` können ältere Formate verwenden.

## Weg vom Kalender zum Aktor

Die CCU-Programme laufen zeitgesteuert und tauschen Daten über Systemvariablen
aus. Die Nummerierung bezeichnet Aufgaben. Sie garantiert keine Aufrufreihenfolge.
Ein Leser kann noch den Stand des vorherigen Laufs vorfinden.

| Schritt | Eingang und Verarbeitung | Ergebnis |
| --- | --- | --- |
| 1 · Termine | Pro Installation liest eine von fünf Varianten unter `Skripte/HK-Skript 1_*.hsc` ChurchTools, ChurchDesk (API oder iCal), Google oder allgemeines iCal. | `HK1-Schaltliste` mit Terminen je Ressource |
| 2 · Planung | [Skript 2](<../Skripte/HK-Skript 2.hsc>) ordnet Ressourcen Räumen zu und berücksichtigt Raumparameter, Temperaturen und bisherige Planung. | `HK2-Schaltliste` mit Schaltfenstern je Raum |
| 3 · Ausführung | [Skript 3](<../Skripte/HK-Skript 3.hsc>) verarbeitet Schaltfenster, Raumstatus und optionalen Frostschutzbedarf. | Befehle an Geräte oder Systemvariablen und aktualisierter Raumstatus |
| 4 · Optionaler Frostschutz | [Skript 4](<../Skripte/HK-Skript 4_Frostschutz.hsc>) prüft unabhängig vom Kalender die Temperaturquellen der HS-Räume. | `HK4-Frostschutz` als zusätzlicher Eingang für Skript 3 |

Skript 4 wird separat eingerichtet. Es schaltet selbst keine Aktoren. Eine
Änderung seiner Anforderungsliste wirkt erst beim nächsten Lauf von Skript 3.
Bei einer Störung deshalb Anforderung, Planung, ausgegebenen Befehl und
tatsächlichen Gerätezustand getrennt prüfen. Der Raumstatus bestätigt keinen
Funkempfang.

Außentemperatur, Heizkurvenkontrolle und Protokollsicherung sind eigene
Programme. Die [Heizzeitberechnung](../docs/heizkalender/heizsteuerung-vorheizzeit.md)
und die [Messdatenauswertung](../docs/heizkalender/messdaten-auswertung.md)
beschreiben Berechnung und nachträgliche Kontrolle.

## Daten, die mehrere Komponenten gemeinsam verwenden

Alle Namen hier sind Basisnamen. Ein Installationspräfix gehört auch zu
Raumnamen innerhalb von Listen. Namen und IDs als vollständige Felder
vergleichen, damit etwa `Raum1` und `Raum11` unterscheidbar bleiben.
Die optionale Auswahlvariable `HK-Addon-Prefix` bleibt selbst ohne Präfix.
Sie bestimmt nur die Ansicht im Add-on.

### Zuordnung von Ressourcen zu Räumen

`HK1-R-Liste` enthält Ressourcen als `ID[=Name]`. An derselben Position in
`HK2-HKG-Liste` steht die Raumgruppe. Beide Listen verwenden `;` zwischen
Positionen und die Raumgruppe verwendet `+` zwischen Räumen.

Beispiel ohne Präfix und mit einer unbelegten mittleren Position

```text
HK1-R-Liste   = 1=A;2=B;3=C
HK2-HKG-Liste = HKG-Raum-A+HKG-Raum-B;;HKG-Raum-C
```

Ressource 1 steuert zwei Räume, Ressource 2 keinen und Ressource 3 den Raum C.
Wer leere Einträge entfernt oder nur eine Liste sortiert, verändert die
Zuordnung. Eine Sortierung der Anzeige darf diese Kopplung nicht aufheben.
Im Qt-Installer sind `LoadRoomMapFromSysVars` und `SaveRoomMapToSysVars`
die Einstiegspunkte für den Vergleich mit Skript 2.

### Raumkonfiguration und laufender Zustand

`HKG-Raum-*` enthält beides in einer semikolongetrennten Zeichenkette.
Feldnummern beginnen bei 0.

- Feld 0 enthält Aus, Ein, Dauer-Aus oder Dauer-Ein. Zwischen Einlesen und
  Speichern kann sich dieser Wert ändern. Beide Installer lesen ihn beim
  Aktualisieren einer bestehenden Raumvariablen im erzeugten ReGa-Skript
  erneut und ersetzen nur den Konfigurationsteil. Suche nach `sRoomValue`.
- Feld 1 bestimmt die Bedeutung der Felder ab Index 6. Bei `H` dient der
  Heizkanal auch der Temperaturabfrage. Bei `S` beginnen die Schaltziele
  bei 6. Bei `HS` ist Feld 6 ausschließlich die Temperaturquelle, die
  Schaltziele beginnen bei 7.
- Eine numerische Systemvariable kann in `HS` die Isttemperatur liefern.
  Boolesche Systemvariablen können Schaltziele sein. Die Art des Ziels
  ist getrennt vom Raummodus zu behandeln. Der frühere Modus `V` entfällt.

### Termin, Schaltfenster und Anzeige

| Variable | Format und Bedeutung für Änderungen |
| --- | --- |
| `HK1-Schaltliste` | Fünf Felder pro Termin, jeweils mit abschließendem `;`. Kein zusätzlicher Satztrenner. Alle fünf Kalenderleser müssen dasselbe Format liefern. |
| `HK2-Schaltliste` | Acht Felder mit `;`, Datensätze mit `#`. Skript 2 bildet den Vergleichsschlüssel aus Raumvariablenname, ursprünglichem Beginn, ursprünglichem Ende und Sonderbefehl. Die berechneten Schaltzeiten folgen separat. |
| `HK2-Schaltzeiten` | Optionale Auskunft mit `~` zwischen Einträgen. Der Schlüssel ist der Raumvariablenname. Skript 3 verwendet für die Ausführung `HK2-Schaltliste`. |
| `HK4-Frostschutz` | Durch `;` getrennte vollständige Raumvariablennamen. Bei Änderungen auch das Zusammenspiel mit Kalenderbedarf und Dauerbefehlen in Skript 3 prüfen. |

Skript 2 liest seine bisherige Ausgabe wieder ein. Eine Formatänderung
betrifft deshalb auch die Übernahme vorhandener Einträge beim ersten Lauf
nach einem Update. Bei 0 °C Isttemperatur kann eine vorhandene Planung
erhalten bleiben. Ohne alte Planung berücksichtigt Skript 2 die Laufzeit
aus `/proc/uptime`. Ein alleiniger ReGa-Neustart setzt diese nicht zurück.
Siehe [Neustarttests](../Tests/Skript2-Neustart/README.md).

## Installation und Laufzeit auf der CCU

- **Produktive Skripte und Vorlagen unterscheiden.** Die Installer lesen
  die auszuliefernden HSC-Dateien aus `Skripte/`. Die eingebetteten
  `res/Create_*.hsc` legen CCU-Programme an. Die Vorgaben für Systemvariablen
  stehen in `res/SYSVARS-InitValues.txt` (Latin-1, Tabulatoren, leere Felder).
  Eine Änderung am manuellen Init-Skript allein erreicht die Installer nicht.
- **Zwei Implementierungen prüfen.** Für MFC unter Windows bei
  [UpdateCCU](../HeizkalenderInstallation/HeizkalenderInstallation.cpp)
  beginnen, für Qt unter Windows und Linux bei
  [InstallationPlan.cpp](../HeizkalenderInstallationQT/InstallationPlan.cpp).
  Beide besitzen eigene `Data.cpp` und Ressourcen. Der manuelle
  [Ressourcenabgleich](../HeizkalenderInstallationQT/SyncResources.ps1)
  kopiert ausgewählte Dateien von MFC nach Qt und kann lokale Unterschiede
  überschreiben. Er gleicht keinen C++-Code ab.
- **ReGaHss berücksichtigt die Reihenfolge der Zuweisungen.** In den
  Programmvorlagen zuerst das Zeitmodul einrichten, dann `ConditionType`
  und `ConditionType2` setzen. Ab ReGaHss R1.00.0388.0270 kann ein Wechsel
  von `LeftValType` Vergleich und Auslöser zurücksetzen. Bei Skriptaktivitäten
  die bestehende Reihenfolge Ziel vor Wert beibehalten.
- **HSC und Tcl getrennt betrachten.** HSC-Ausdrücke explizit klammern.
  Die CGI-Seiten unter [www](../Addon/src/heizkalender/www/) greifen über
  `tclrega.so` auf ReGa zu. Für Tcl 8.2, ISO-8859-1-Ausgabe, HTML-Escaping
  und verfügbare Befehle gelten die [Add-on-Standards](../docs/addon/development-standards.md).
  Ein erfolgreicher Test mit lokalem Tcl belegt keine CCU-Kompatibilität.

## Welche Komponenten bei einer Änderung prüfen?

| Änderung | Betroffene Stellen und geeignete Prüfungen |
| --- | --- |
| Kalenderformat oder Sonderbefehle | Betroffene Leser, gemeinsame Übergabe an Skript 2 und Auswertung in Skript 3. [iCal-Wiederholungen](../Tests/Skript1_iCal-Wiederholungen/README.md) und [Sonderbefehlssperre](../Tests/ChurchTools-Sonderbefehle-Sperren/README.md) |
| Neue Systemvariable oder Alarm | Manuelle Initialisierung, Vorgaben beider Installer, Verhalten bei fehlender Variable im Bestand, Add-on-Anzeige und [Alarmtests](../Tests/Alarmmeldungen-HSC/README.md). Bei manuell eingerichteten Erweiterungen zuerst den Installationsumfang klären. |
| Raumformat oder Aktortyp | Beide Installer einschließlich Dialogen, Skripte 2 bis 4, Diagnose und Add-on. [Gemeinsame Aktoren](../Tests/Skript3-Gemeinsame-Aktoren/README.md) und [HS-Frostschutz](../Tests/HS-Frostschutz/README.md) |
| Heizkurve oder Schaltfenster | Skript 2, Skript 3, Heizkurvenkontrolle sowie `hkrechner.cgi`, `index.cgi` und `sysvars.cgi`. [Bereinigung](../Tests/Skript2-Bereinigung/README.md) und [Heizphasen](../Tests/Heizkurvenkontrolle-Heizphasen/README.md) |
| Präfix oder Umbenennung | Namen in Programmen, Variablen und Listen, Zuordnung beim Update, Anzeige mit und ohne Präfix. [Add-on-Präfixtests](../Tests/Addon-Prefix/README.md) |
| Programmvorlage oder Update | Beide Ressourcensätze und den erzeugten ReGa-Code vergleichen. [Qt-Tests](../HeizkalenderInstallationQT/tests/InstallerTests.cpp) prüfen die Planung. Die tatsächliche Programmanlage auf einer Test-CCU gesondert prüfen. |

Für Änderungen an ausgelieferten Schnittstellen die [Update-Hinweise](../docs/heizkalender/updates.md)
prüfen. Die Auswahl der CI-Jobs richtet sich nach [geänderten Pfaden](../.github/scripts/scope.py).
Die zugehörigen HSC-Tests unter [Tests](../Tests/) werden nicht alle automatisch
ausgeführt. Buildvarianten, Paketierung und Freigabe beschreibt
[Build und Release](../docs/build-release.md).
