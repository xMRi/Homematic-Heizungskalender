!// Drei Beispielmeldungen für die Alarmanzeige im Addon
!// Stand:    05.12.2026
!// TT:  2026-12-05 Optionalen Einzelraum-Frostschutz auf die aktuelle Alarmbasis übertragen.
!// Voraussetzung: Skripte/HK-Init-Variablen Alarmmeldungen.hsc wurde ausgeführt. Präfix bei Bedarf anpassen.
!// Überschreibt drei Meldungstexte und setzt drei Alarme TRUE, erzeugt aber keinen Fehler, keine Datei und keine Heizphase.
!// Manuell ausführen, danach die Addon-Seite neu laden.

string vrp="";
object objAlarm1=dom.GetObject(vrp # "HK-Alarm-Protokollsicherung");
objAlarm1.DPInfo("Protokollsicherung: Schreibfehler beim Dateiwechsel in Datei=HK-Log_2026-11-30.log");
objAlarm1.State(true);
WriteLine("Test Skript: Alarm Protokollsicherung gesetzt.");
object objAlarm2=dom.GetObject(vrp # "HK-Alarm-Aussentemperatur");
objAlarm2.DPInfo("Open-Meteo: Nach 10 Versuchen keine verarbeitbaren Temperaturdaten erhalten.");
objAlarm2.State(true);
WriteLine("Test Skript: Alarm Außentemperatur gesetzt.");
object objAlarm3=dom.GetObject(vrp # "HK2-Alarm-Frostschutz");
objAlarm3.DPInfo("Frostschutz gestartet: UG-Raum 1 (3.8 Grad), UG-Raum 2 (4.1 Grad), UG-Büro (2.9 Grad), Beginn 2026-12-03 12:00:00, Ende 2026-12-03 13:00:00");
objAlarm3.State(true);
WriteLine("Test Skript: Alarm Frostschutz mit drei Beispielräumen gesetzt.");
dom.RTUpdate(1);
