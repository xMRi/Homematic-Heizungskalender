# Entwicklungsstand und offene Prüfungen

Stand 22.12.2026 · Branch `Work` · Bezugsstand `0164792`

## Hier fortsetzen – Programmanlage auf der Test-CCU

Die Korrektur für ReGaHss ab `R1.00.0388.0270` ist in den Programmvorlagen
beider Installer umgesetzt. Auf einer älteren OpenCCU stimmten die
relevanten Einstellungen von `HK-Außentemperatur-Open-Meteo` im SDV-Backup
vor und nach der Neuanlage überein. Das neu angelegte Programm wurde
wie erwartet zeitgesteuert ausgeführt. Der Test mit ReGaHss ab `0270`
steht noch aus.

1. ReGaHss-Version der Test-CCU prüfen. Für den Test MFC und Qt aus
   `Work` [neu bauen](../docs/build-release.md). Die Quellen stehen auf
   **6.0.1**, die eingecheckten Windows-EXEs in `Skripte/` noch auf **6.0.0**.
   Die geänderten Vorlagen sind in den Installern eingebettet.
2. Mit beiden Installern aus demselben gesicherten Ausgangszustand Programme
   neu anlegen. Ein reines Skriptupdate prüft die Anlage des Zeitmoduls nicht.
3. Im SDV-Programmbackup prüfen, ob Vergleich und Auslöser nach Einrichtung
   des Zeitmoduls erhalten sind. Bei Skriptaktivitäten auch Ziel und Wert
   prüfen. Siehe [Programmanlage und ReGaHss](ARCHITECTURE.md#installation-und-laufzeit-auf-der-ccu).
4. Installer, ReGaHss-Version und Ergebnis festhalten. Keine Backups oder
   realen CCU-Daten ins Repository übernehmen.

## Weitere Prüfungen auf der CCU

- **HS-Raumdialog** – Bei MFC und Qt auf der Test-CCU eine Temperaturquelle
  manuell eingeben und über **Test** prüfen. Nach dem Speichern die
  Wohlfühl- und Grundtemperatur in Feld 3 und die Zuordnung in Feld 6 kontrollieren.
  Die lokalen Dialogtests verwenden simulierte Daten.

- **Open-Meteo-Abrufzeit** – Der [Testplan](../Tests/OpenMeteo-Abrufzeit/README.md)
  führt die Laufzeitfälle noch als offen. Mit Testpräfix insbesondere prüfen,
  dass ein erfolgreicher Abruf bei gleicher Temperatur die Zeit aktualisiert
  und ein fehlgeschlagener Abruf den bisherigen Zeitstempel erhält.
- **Vor Weitergabe der Installer** – Für 6.0.1 liegt hier kein Nachweis
  über den [Vergleich von MFC und Qt](../docs/heizkalender-installation/entwickler.md#test-vor-der-weitergabe)
  mit identischen Daten und den Gerätetest im Raumdialog vor. Die Simulation
  deckt die Kommunikation mit der CCU nicht ab.

## Mögliche Verbesserungen ohne Umsetzungsauftrag

- **iCal** – Die [Tests zu Wiederholungen](../Tests/Skript1_iCal-Wiederholungen/README.md)
  dokumentieren bekannte Abweichungen bei UTC und Zeiten ohne Zeitzonenangabe.
  Die Unterstützung von `EXDATE` wurde diskutiert und zurückgestellt.
- **Dokumentationsprüfung** – Änderungen an Installer-READMEs lösen den
  Doku-Job aus. MkDocs prüft nur `docs/`. Ein zusätzlicher Linkcheck für
  die READMEs wurde erwogen. Eine Umsetzung ist nicht vereinbart.
