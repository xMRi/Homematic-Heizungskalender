!// Manuelle Einrichtung der vier HK4-Frostschutzvariablen
!//================================================================================================
!// Stand:    08.12.2026
!//------------------------------------------------------------------------------------------------
!// Copyright (C) 2026 by Team Heizkalender
!// Dieser Teil des Heizkalenders ist freie Software und wird unter der GNU General Public License
!// Version 3 (GPLv3) oder neuer veröffentlicht.
!// Es besteht keinerlei Garantie oder Haftung. Nutzung auf eigene Verantwortung.
!//================================================================================================
!//
!// TT:  2026-12-08 Nativen Frostalarm einheitlich als HK-Alarm-Frostschutz einrichten, vier eigenständige Objekte beibehalten.
!// TT:  2026-12-05 Eigenständige Frostschutzvariablen mit positionsgleichen Metadatenlisten und nativem Alarm einrichten.

!// Einmal manuell ausführen. Bestand unverändert erhalten, keine Heizung aktivieren.
!// Programm 4 separat manuell einrichten und aktivieren. Keine Installer-Datenquelle.

!// Eingabe eines Namens Präfix
!// Dies ist nur erforderlich wenn die Namensvorgabe abgeändert werden soll.
!// Wird hier ein Präfix eingeben so muss dieser in allen Skripten auch angegeben werden.
string vrp="";

!// Namen der Variablen, die angelegt werden sollen
string nm=  "HK4-Frostschutz;" #
            "HK-Alarm-Frostschutz;" #
            "HK4-Log;" #
            "HK4-Logging";

!// Beschreibungstexte
string be=  "Frostbedarf: Semikolonliste vollständiger konfigurierter HS-Raumvariablennamen.;" #
            "Neue Frostschutzanforderungen. Quittierung über die CCU-WebUI.;" #
            "Protokoll von Skript 4, Datenpunktarchiv verwenden.;" #
            "Protokollierung von Skript 4 aktivieren.";

!// Typen
string tp=  "string;" #
            "alarm;" #
            "string;" #
            "boolean";

!// Vorgabe Werte
string vl=  ";" #
            "0;" #
            ";" #
            "1";

!// Einheit (z.B. °C)
string vu=  ";" #
            ";" #
            ";" #
            "";

!// Zusätzliche Info Texte für
!//   - Boolean und Alarm - Werte für eine Variable durch + getrennt
string wr=  ";" #
            "Kein Alarm+Alarm;" #
            ";" #
            "Aus+Ein";

!// Protokollierungs Flags
string pr=  "0;" #
            "0;" #
            "1;" #
            "0";

!//------------------------------------------------------------------------------------------------
!// Ab hier Code zum Erzeugen von Variablen
integer i=0;
string name;
string typ;
object svObj;
object svObjects=dom.GetObject(ID_SYSTEM_VARIABLES);
boolean neuAngelegt=false;
while (nm.StrValueByIndex(";",i)!="") {
  name=vrp # nm.StrValueByIndex(";",i);
  svObj=dom.GetObject(name);
  if (!svObj) {
    typ=tp.StrValueByIndex(";",i);
    if (typ=="alarm") {
      svObj=dom.CreateObject(OT_ALARMDP);
    }else{
      svObj=dom.CreateObject(OT_VARDP);
    }
    svObj.Name(name);
    svObjects.Add(svObj.ID());
    svObj.DPInfo(be.StrValueByIndex(";",i));
    svObj.ValueUnit(vu.StrValueByIndex(";",i));
    svObj.DPArchive(pr.StrValueByIndex(";",i).ToInteger()!=0);
    svObj.Internal(false);
    svObj.Visible(true);
    !// Nach Typ optionale Werte setzen
    if (typ=="alarm") {
      svObj.AlSetBinaryCondition();
      svObj.ValueType(ivtBinary);
      svObj.ValueSubType(istAlarm);
      svObj.ValueName0(wr.StrValueByIndex(";",i).StrValueByIndex("+",0));
      svObj.ValueName1(wr.StrValueByIndex(";",i).StrValueByIndex("+",1));
      svObj.AlType(atSystem);
      svObj.AlArm(true);
      svObj.State(vl.StrValueByIndex(";",i).ToInteger()!=0);
    }elseif (typ=="boolean"){
      svObj.ValueType(ivtBinary);
      svObj.ValueSubType(istBool);
      svObj.ValueName0(wr.StrValueByIndex(";",i).StrValueByIndex("+",0));
      svObj.ValueName1(wr.StrValueByIndex(";",i).StrValueByIndex("+",1));
      svObj.State(vl.StrValueByIndex(";",i).ToInteger()!=0);
    }elseif (typ=="string"){
      svObj.ValueType(ivtString);
      svObj.ValueSubType(istChar8859);
      svObj.State(vl.StrValueByIndex(";",i));
    }
    neuAngelegt=true;
    WriteLine(name # " angelegt.");
  }else{
    WriteLine(name # " existiert bereits, unverändert erhalten.");
  }
  i=i+1;
}

!// Update der ReGa Skript Engine nur nach Neuanlage
if (neuAngelegt) {
  dom.RTUpdate(0);
}
