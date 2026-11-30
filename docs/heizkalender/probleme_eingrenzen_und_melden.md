# Probleme eingrenzen und melden

Wenn der Heizkalender anders arbeitet als erwartet, gehen Sie von einem konkreten Vorfall aus. **Kopieren Sie bei jeder Meldung das vollständige Systemprotokoll für den betroffenen Zeitraum und fügen Sie es als Datei bei.**

## Problem eingrenzen

- Prüfen Sie den gebuchten Raum sowie Datum, Beginn und Ende des Termins. Berücksichtigen Sie auch vorhergehende, direkt anschließende und überlappende Termine für denselben Raum. Bei überlappenden Heizphasen kann der zuerst wirksame Termin bestimmen, wann die Heizung ein- und ausgeschaltet wird.
- Prüfen Sie die Terminbemerkungen auf Sonderbefehle. Diese können die Schaltfolge beeinflussen.
- Prüfen Sie, ob Termine nachträglich geändert wurden, die Heizung manuell verstellt wurde oder kurz zuvor Einstellungen geändert oder Updates installiert wurden.

### Was kann ich im HK-Log selbst prüfen?

Öffnen Sie im Heizkalender-Addon HK-Log und wählen Sie die Logdatei für die Woche, in der der Vorfall aufgetreten ist. Eine Logdatei umfasst normalerweise sieben Tage, beginnend am Montag. Prüfen Sie für den betroffenen Raum der Reihe nach, ob der Heizkalender den Termin eingelesen, die Schaltzeiten berechnet und einen Schaltbefehl ausgeführt hat. Reicht der relevante Zeitraum in die Vorwoche zurück, prüfen Sie auch deren Logdatei.

Liegt der Vorfall erst kurze Zeit zurück, können Sie im Addon unter Quelle den passenden Log-Typ auswählen (HK1, HK2 oder HK3). Stellen Sie unter Letzte Zeilen bei Bedarf bis zu 2.000 Zeilen ein, um weiter zurückliegende Einträge dieses Log-Typs anzuzeigen.

1. **Wurde der Termin eingelesen?**  
   Prüfen Sie die Einträge aus `HK1-Log` vor dem Terminbeginn. Suchen Sie nach dem betroffenen Raum und vergleichen Sie den eingelesenen Terminbeginn und das Terminende mit dem Kalender. Die eingelesenen Termine stehen in der Systemvariable `HK1-Schaltliste`.

2. **Wurden die Schaltzeiten berechnet?**  
   Prüfen Sie die Einträge aus `HK2-Log` vor dem Terminbeginn. Suchen Sie nach der berechneten Ein- und Ausschaltzeit für den Raum. Die Einschaltzeit kann wegen der Vorheizzeit deutlich vor dem Terminbeginn liegen. Die berechneten Schaltzeiten stehen in der Systemvariable `HK2-Schaltliste`.

3. **Wurde der Schaltbefehl ausgeführt?**  
   Prüfen Sie `HK3-Log` rund um die berechnete Einschaltzeit und in den darauffolgenden Skriptläufen. Suchen Sie nach dem Eintrag für den konkreten Aktor oder nach Meldungen zu fehlenden Aktoren oder Datenpunkten.  
   Die Systemvariable `HKG-Raum-…` enthält neben der Raumkonfiguration an **Position 1** den aktuellen Schaltzustand (`0` = aus, `1` = ein) beziehungsweise den zuletzt ausgeführten Sonderbefehl. Beim Ein- oder Ausschalten der Heizung aktualisiert Skript 3 diesen Wert. Prüfen Sie die Änderung der Raumvariable zum erwarteten Schaltzeitpunkt im Systemprotokoll und vergleichen Sie sie mit dem zugehörigen Aktor-Eintrag in `HK3-Log`. Den Aufbau der Raumvariable beschreibt das [Anwenderhandbuch](anwenderhandbuch.md).  
   Bei Problemen mit dem Ausschalten prüfen Sie die Einträge rund um die berechnete Ausschaltzeit. Das Log kann beispielsweise zeigen, dass das Ausschalten wegen eines überlappenden Termins unterdrückt wurde. Auch hier ist die entsprechende Raumvariable betroffen.

Wenn Sie das Problem melden, nennen Sie den letzten Schritt, den Sie im Log nachvollziehen konnten. Kopieren Sie auffällige Logzeilen mit Zeitstempel als Text in die Meldung und fügen Sie das vollständige Systemprotokoll für den betroffenen Zeitraum als Datei bei.

## Systemprotokoll herunterladen

1. Öffnen Sie die WebUI Ihrer CCU und rufen Sie das **Heizkalender-Addon** auf.
2. Öffnen Sie **HK-Log** und wählen Sie unter **Log-Datei** die Datei für den betroffenen Tag aus.
3. Klicken Sie auf die verlinkte Beschriftung **Log-Datei:**, um die vollständige Datei herunterzuladen. Wiederholen Sie den Download für alle benötigten Tage.
4. Prüfen Sie, ob das Protokoll den gesamten betroffenen Zeitraum enthält. Bei Schaltproblemen sollte das Protokoll **vor dem erwarteten Heizbeginn** einsetzen und bis **nach dem beobachteten Problem** reichen.
5. Hängen Sie die heruntergeladenen Dateien an Ihre Meldung an. Im vollständigen Protokoll lässt sich nachvollziehen, welche Schaltvariablen zu welchen Aktionen geführt haben.

Damit das Systemprotokoll gespeichert wird, muss während der Aufzeichnung ein USB-Stick an der CCU angeschlossen sein. Das Programm zum Skript `HK-SystemProtokoll sichern.hsc` muss eingerichtet sein und regelmäßig laufen. Weitere Einzelheiten stehen im [Addon-Anwenderhandbuch unter HK-Log](../addon/anwenderhandbuch.md#hk-log). Liegt für den Vorfall kein Protokoll vor, geben Sie das in Ihrer Meldung an.

## Problem melden

Melden Sie das Problem über die [GitHub Issues des Heizkalenders](https://github.com/xMRi/Homematic-Heizungskalender/issues). Beschreiben Sie einen konkreten Vorfall und geben Sie an, **was hätte passieren sollen und was tatsächlich passiert ist**.

### Welche Angaben brauchen wir?

- **Datum, Uhrzeit und betroffener Raum.** Nennen Sie den Raumnamen so, wie er im Heizkalender steht. Beispiel „Am 28. November sollte der Gemeindesaal um 16 Uhr warm sein. Die Heizung schaltete aber erst um 16:10 Uhr ein.“
- **Gebuchte Termine.** Geben Sie Beginn und Ende der betroffenen Termine an. Nennen Sie auch vorhergehende, direkt anschließende oder überlappende Termine für denselben Raum. Kopieren Sie Sonderbefehle aus den Terminbemerkungen im Wortlaut.
- **Versionen.** Geben Sie die Heizkalender-Version und die Firmware-Version der CCU an. Nennen Sie auch, ob Sie die Original-Firmware der CCU3 oder OpenCCU verwenden.
- **Änderungen und manuelle Eingriffe.** Erwähnen Sie nachträglich geänderte Termine, manuelle Eingriffe an der Heizung, geänderte Raumeinstellungen und kürzlich installierte Updates, soweit sie für den Vorfall relevant sind.

### Welche Dateien sollen Sie mitschicken?

- **Bei jeder Meldung** fügen Sie das **vollständige Systemprotokoll der CCU für den betroffenen Zeitraum** als Datei bei. Zusammen mit den Angaben zu den gebuchten Terminen lässt sich daraus nachvollziehen, welche Schaltvorgänge stattgefunden haben.
- **Bei Problemen mit der Vorheizzeit oder der Zieltemperatur** fügen Sie zusätzlich die **Daten aus der Heizkurvenkontrolle im Addon** bei. Sie zeigen unter anderem den Heizbeginn und den Verlauf der Raumtemperatur.

### Bitte möglichst Text statt Screenshots schicken

Kopieren Sie Fehlermeldungen, Termine, Sonderbefehle und relevante Einstellungen als Text in Ihre Meldung. Fügen Sie Protokolle als heruntergeladene Dateien bei. So lassen sich die Angaben durchsuchen und die Einträge anhand ihrer Zeitstempel vergleichen. Ein Screenshot kann die Meldung ergänzen, wenn es um die Darstellung in der WebUI geht.

Entfernen Sie vor einer öffentlichen Meldung Zugangsdaten, private Kalenderlinks und personenbezogene Informationen aus Texten und Anhängen.
