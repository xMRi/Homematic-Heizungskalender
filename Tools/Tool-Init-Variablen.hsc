!// Optionale Systemvariablen für Heizkalender-Tools anlegen
!//================================================================================================
!// Stand:    08.12.2026
!// Autor:    Martin Richter    (heizkalender@m-ri.de) http://blog.m-ri.de/
!// Projekt:  Helmut Diedrichs  (helmut@diedrichs.de) https://diedrichs.de
!//------------------------------------------------------------------------------------------------
!// Copyright (C) 2026 Martin Richter (xMRi-Software)
!// Dieser Teil des Heizkalenders ist freie Software und wird unter der GNU General Public License
!// Version 3 (GPLv3) oder neuer veröffentlicht.
!// Es besteht keinerlei Garantie oder Haftung. Nutzung auf eigene Verantwortung.
!//================================================================================================
!// MRi: 2026-12-08 Vorgabe für die CloudMatic-Sicherung auf den Programmnamen Tool-CloudMatic Diagramm Daten sichern korrigiert.
!// MRi: 2026-12-08 Standard-Init-Code für die optionalen Systemvariablen der Reboot- und Heizgruppen-Tools übernommen.
!// Dieses Skript einmal auf der CCU unter „Skript testen“ ausführen.
!// Startwerte können vor dem Anlegen angepasst werden.

!// Namenspräfix wie in der Vorlage. Für die beiden Reboot-Variablen leer lassen.
string vrp="";

!// Namen der Variablen, die angelegt werden sollen
string nm=  "Tool-Reboot;" #
            "Tool-Nach-dem-Reboot;" #
            "Tool-Heizgruppen-Modus-Zurücksetzen";

!// Beschreibungstexte
string be=  "Programme starten, die vor dem Neustart ausgeführt werden sollen;" #
            "Programme starten, die nach einem Neustart ausgeführt werden sollen;" #
            "Heizgruppen auf den bevorzugten Modus (Manuell/Auto) setzen.";

!// Typen
string tp=  "string;string;string";

!// Vorgabewerte. Kommas werden beim Anlegen durch Semikolons ersetzt.
!// Programmnamen wie in der WebUI eintragen.
!// Heizgruppenliste zum Beispiel: *=1,Wohnzimmer=0
!// Bei leerer Heizgruppenliste gilt automode aus dem Heizgruppen-Tool.
string vl=  "HK-Systemprotokoll sichern,Tool-CloudMatic Diagramm Daten sichern;" #
            "Tool-Heizgruppen Modus zurücksetzen;" #
            "";

!// Einheiten
string vu=  ";;";

!// Zusätzliche Info-Texte für numerische und boolesche Variablen
string wr=  ";;";

!// Protokollierungsflags
string pr=  "0;0;0";

!//------------------------------------------------------------------------------------------------
!// Ab hier Standard Code zum erzeugen von Variablen
integer i=0;

WriteLine("Start ...!");
while(true){
  if (nm.StrValueByIndex(";",i)==""){
    break;
  }
  string name=vrp#nm.StrValueByIndex(";",i);
  object  svObj  = dom.GetObject(name);
  if (!svObj){
    !// Variable existiert nicht
    object svObjects = dom.GetObject(ID_SYSTEM_VARIABLES);
    svObj = dom.CreateObject(OT_VARDP);
    svObjects.Add(svObj.ID());

    svObj.Name(name);
    svObj.DPInfo(be.StrValueByIndex(";",i));
    svObj.ValueUnit(vu.StrValueByIndex(";",i));
    svObj.DPArchive(pr.StrValueByIndex(";",i).ToInteger()!=0);
    svObj.Internal(false);
    svObj.Visible(true);

    !// Nach typ optionale Werte setzen
    string typ = tp.StrValueByIndex(";",i);
    if(typ=="string"){
      svObj.ValueType(ivtString);
      svObj.ValueSubType(istChar8859);
      svObj.State(vl.StrValueByIndex(";",i).Replace(",",";"));
    }elseif(typ=="integer"){
      svObj.ValueType(ivtFloat);
      svObj.ValueSubType(istGeneric);
      svObj.State(vl.StrValueByIndex(";",i).ToFloat());
      svObj.ValueMin(wr.StrValueByIndex(";",i).StrValueByIndex("+",0).ToInteger());
      svObj.ValueMax(wr.StrValueByIndex(";",i).StrValueByIndex("+",1).ToInteger());
    }elseif(typ=="boolean"){
      svObj.ValueType(ivtBinary);
      svObj.ValueSubType(istBool);
      svObj.ValueName0(wr.StrValueByIndex(";",i).StrValueByIndex("+",0));
      svObj.ValueName1(wr.StrValueByIndex(";",i).StrValueByIndex("+",1));
      svObj.State(vl.StrValueByIndex(";",i).ToInteger());
    }else{
      quit;
    }
    WriteLine("Variable " # name # " angelegt")
  }else{
    WriteLine("Variable " # name # " existiert schon!")
  }
  i=i+1;
}

!// Update der ReGa Skript Engine. Siehe:
!//     https://homematic-forum.de/forum/viewtopic.php?t=45380
dom.RTUpdate(0);

WriteLine("Alles erledigt...!");
