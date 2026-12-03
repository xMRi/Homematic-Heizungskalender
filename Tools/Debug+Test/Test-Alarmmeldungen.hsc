!// Zwei Beispielmeldungen für die Alarmanzeige im Addon
!// Stand:    03.12.2026
!// TT:  2026-12-03 Beide vorhandenen echten Alarmvariablen ohne Schutzprüfungen für den Anzeigetest setzen.
!//                 Beide gesetzten Alarme im Ausgabefeld des Skripttests bestätigen.
!// Voraussetzung: Skripte/HK-Init-Variablen Alarmmeldungen.hsc wurde ausgeführt. Präfix bei Bedarf anpassen.
!// Überschreibt beide Meldungstexte und setzt beide Alarme TRUE, erzeugt aber keinen Fehler und keine Datei.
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
dom.RTUpdate(1);
