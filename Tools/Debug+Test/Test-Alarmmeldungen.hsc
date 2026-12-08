!// Drei Beispielmeldungen für die Alarmanzeige im Addon
!// Stand:    08.12.2026
!// TT:  2026-12-08 Nativen Frostalarm einheitlich als HK-Alarm-Frostschutz ansprechen.
!// TT:  2026-12-05 Eigenständigen HK4-Frostalarm ohne feste Endzeit demonstrieren.
!// Voraussetzung: Alarmmeldungen-Init und HK-Init-Skript 4_Frostschutz.hsc wurden ausgeführt. Präfix bei Bedarf anpassen.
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
object objAlarm3=dom.GetObject(vrp # "HK-Alarm-Frostschutz");
objAlarm3.DPInfo("Neue Frostschutzanforderung: HKG-Raum-UG-Raum 1;HKG-Raum-UG-Raum 2;HKG-Raum-UG-Büro. Beginn 2026-12-05 12:00:00, bis zur nächsten Prüfung ohne Frostbedarf.");
objAlarm3.State(true);
WriteLine("Test Skript: Alarm Frostschutz mit drei Beispielräumen gesetzt.");
dom.RTUpdate(1);
