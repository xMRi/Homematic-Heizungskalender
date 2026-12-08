!// Manuelle Einrichtung optionaler Alarmvariablen des Heizkalenders
!//================================================================================================
!// Stand:    08.12.2026
!//------------------------------------------------------------------------------------------------
!// Copyright (C) 2026 by Team Heizkalender
!// Dieser Teil des Heizkalenders ist freie Software und wird unter der GNU General Public License
!// Version 3 (GPLv3) oder neuer veröffentlicht.
!// Es besteht keinerlei Garantie oder Haftung. Nutzung auf eigene Verantwortung.
!//================================================================================================
!//
!// TT:  2026-12-08 Beschreibung des Kalenderalarms unabhängig von der Kalenderquelle formulieren und Kommentar an vier Alarme anpassen.
!// MRi: 2026-12-05 Alarmvariable in HK-Alarm-Termineinlesen umbenennen
!// TT:  2026-12-04 Alarmvariable in HK1-Alarm-Termineinlesen umbenennen und Kommentar zur Alarmkonfiguration präzisieren.
!// TT:  2026-12-03 Drei native Systemalarme mit binärer Bedingung inaktiv anlegen, vorhandene Objekte unverändert erhalten.
!//
!// Dieses Skript einmal manuell ausführen, nicht als regelmäßig laufendes Programm einrichten.
!// Keine Installer-Datenquelle. Bestehende Variablen und aktive Alarme nicht zurücksetzen.

!// Eingabe eines Namens Präfix
!// Dasselbe Präfix wie in den zugehörigen produktiven Skripten verwenden.
string vrp="";

!//#######---Ende Variabler Bereich---#############################################################
!// Im Folgenden hier keine Veränderungen vornehmen!

!// Namen der Variablen, die angelegt werden sollen
string nm=  "HK-Alarm-Protokollsicherung;" #
            "HK-Alarm-Aussentemperatur;" #
            "HK-Alarm-Temperaturabfrage;" #
            "HK-Alarm-Termineinlesen";

!// Beschreibungstexte positionsgleich pflegen, keine unbeabsichtigten Semikolon-Feldtrenner.
string be=  "Letzter gemeldeter Fehler der Protokollsicherung. Quittierung über die CCU-WebUI.;" #
            "Letzter endgültiger Open-Meteo-Abruffehler. Quittierung über die CCU-WebUI.;" #
            "Letzter gemeldeter Temperaturabfragefehler. Quittierung über die CCU-WebUI.;" #
            "Letzte fehlende oder nicht verarbeitbare Kalenderantwort. Quittierung über die CCU-WebUI.";

!//------------------------------------------------------------------------------------------------
!// Ab hier Anlage der optionalen Alarmvariablen, alle vier mit demselben Alarmtyp.

integer i=0;
string name;
object svObj;
object svObjects=dom.GetObject(ID_SYSTEM_VARIABLES);
boolean neuAngelegt=false;
while (nm.StrValueByIndex(";",i)!="") {
  name=vrp # nm.StrValueByIndex(";",i);
  svObj=dom.GetObject(name);
  !// Sämtliche Eigenschaften nur bei Neuanlage setzen: aktive Alarme und manuelle Texte erhalten.
  if (!svObj) {
    !// Systemalarm mit binärer Alarmbedingung anlegen, Überwachung aktivieren und inaktiv starten.
    svObj=dom.CreateObject(OT_ALARMDP);
    svObj.Name(name);
    svObj.AlSetBinaryCondition();
    svObjects.Add(svObj.ID());
    svObj.ValueType(ivtBinary);
    svObj.ValueSubType(istAlarm);
    svObj.ValueName0("Kein Alarm");
    svObj.ValueName1("Alarm");
    svObj.DPInfo(be.StrValueByIndex(";",i));
    svObj.DPArchive(false);
    svObj.Internal(false);
    svObj.Visible(true);
    svObj.AlType(atSystem);
    svObj.AlArm(true);
    svObj.State(false);
    neuAngelegt=true;
    WriteLine("Alarmvariable " # name # " inaktiv angelegt.");
  } else {
    WriteLine("Alarmvariable " # name # " existiert bereits, unverändert erhalten.");
  }
  i=i+1;
}
if (neuAngelegt) { dom.RTUpdate(0); }
