!// Ausgewählte Heizgruppen auf Manuell oder Auto setzen
!//================================================================================================
!// Stand:    09.12.2026
!// Autor:    Martin Richter    (heizkalender@m-ri.de) http://blog.m-ri.de/
!// Projekt:  Helmut Diedrichs  (helmut@diedrichs.de) https://diedrichs.de
!//------------------------------------------------------------------------------------------------
!// Copyright (C) 2026 Martin Richter (xMRi-Software)
!// Dieser Teil des Heizkalenders ist freie Software und wird unter der GNU General Public License
!// Version 3 (GPLv3) oder neuer veröffentlicht.
!// Es besteht keinerlei Garantie oder Haftung. Nutzung auf eigene Verantwortung.
!//================================================================================================
!//
!// Skript kann einmal in der Nacht in einer ruhigen Nutzungsphase ausgeführt werden.
!//
!// Der Code wurde auf Basis des folgenden Samples entwickelt.
!//   https://github.com/jollyjinx/homematic/blob/master/ThermostatModeSwitch.hms
!//   https://homematic-forum.de/forum/viewtopic.php?f=26&t=86909
!//
!// TT:  2026-12-09 Internes System-Scheingerät vor HssType-Abfragen überspringen,
!//                 um die ReGa-Warnung für die leere Schnittstellen-URL zu vermeiden
!// TT:  2026-11-30 Konfiguration für Auto und Manuell erhalten; Urlaubsmodus durch
!//                 direkten Ist-/Zielmodusvergleich zuverlässig auf den
!//                 konfigurierten Zielmodus korrigieren
!// TT:  2026-10-05 Sonderfall eTRV-Direktsteuerung in eigenes Skript ausgelagert
!//                 (Tool-Heizgruppen eTRV Modus setzen.hsc); Tippfehler und
!//                 englische Debug-Ausgaben korrigiert
!// MRi: 2026-01-31 Raumliste mit Wildcard eingebaut
!// MRi: 2025-11-27 Individuelles Schalten eingebaut. Urlaubsmodus wurde nicht korrekt berücksichtigt

string vrp="";

!// RaumListe Syntax: "Heizgruppe=0/1;..", auch "*=0/1" als Wildcard möglich.
!// 0 bedeutet Manuell, 1 (wie jeder Wert ungleich 0) bedeutet Auto.
!// Ein konkreter Heizgruppen-Eintrag hat Vorrang vor dem Wildcard.
!// Ist diese Liste leer, wird die Systemvariable Tool-Heizgruppen-Modus-Zurücksetzen
!// verwendet. Bleibt die Liste leer, gilt automode für alle passenden Heizgruppen.
string RaumListe                = "";
!// Vorgabe ohne RaumListe: true = Auto, false = Manuell
boolean automode                = false;
!// Debug Ausgabe ein oder aus
boolean debug                   = false;

!// Logging in "Log" mit 1 zwingend einschalten oder mit -1 zwingend Ausschalten
!// Mit 0 wird die Einstellung aus HK-Logging mit dem konfigurierten Präfix übernommen
integer log=0;

!//#######---Ende Variabler Bereich---#############################################################
!//Im Folgenden Hier keine Veränderungen vornehmen!

var logObj=dom.GetObject(vrp#"HK-Log");
var loggingObj=dom.GetObject(vrp#"HK-Logging");

!// Prüfe ob logging erwartet wird
if (log<0) {
  !// Zwingend kein logging
  log = false;
} elseif (log==0) {
!// Einstellung der Logging Variable prüfen
  if (loggingObj && loggingObj.State()){
    log = true;
  }
} else {
  !// Logging einschalten
  log = true;
}

!// Logging zwingend ausschalten, wenn keine Variable vorhanden ist
if (!logObj){
  log = false;
}

!// Ohne feste RaumListe die optionale Systemvariable lesen; bleibt sie leer, gilt automode.
if (RaumListe==""){
  var objVar=dom.GetObject(vrp#"Tool-Heizgruppen-Modus-Zurücksetzen");
  if (objVar){
    RaumListe=objVar.State();
  }
}
if (RaumListe!=""){
  !// Um die Suche zu vereinfachen Semikolon am Anfang und am Ende setzen
  RaumListe = ";" # RaumListe # ";";
}
!
!// Ausführung: ab hier nichts mehr verändern
!
if(debug){WriteLine("Automode:"#automode);}
if(debug){WriteLine("RaumListe:"#RaumListe);}
string  deviceid;
foreach(deviceid, dom.GetObject(ID_DEVICES).EnumUsedIDs())
{
  var device  = dom.GetObject(deviceid);
  if (device){
    if (device.Address()=="System"){
      continue;
    }
  }
  if(debug){WriteLine("Device:"#device#" HssType="#device.HssType()#" (id:"#deviceid#")");}

  !// Gewünschten Modus aus Vorgabe oder RaumListe bestimmen.
  boolean newMode = automode;
  boolean skip = false;
  !// Haben wir einen RaumListen-Eintrag
  if (RaumListe!=""){
    !// Raum in der Raumliste suchen.
    integer iPos = RaumListe.Find(";"#device#"=");
    if (iPos<0){
      !// Keine Definition, also suchen wir einen Wildcard
      iPos = RaumListe.Find(";*=");
      if (iPos<0){
        !// Auch kein Wildcard, also stop
        skip=true;
      } else {
        newMode = (RaumListe.Substr((iPos+3),5).ToInteger()!=0);
        if(debug){WriteLine("\t Neuer Modus aus RaumListe="#newMode);}
      }
    }else{
      newMode = (RaumListe.Substr((((iPos+1)+device.Name().Length())+1),5).ToInteger()!=0);
      if(debug){WriteLine("\t Neuer Modus aus RaumListe="#newMode);}
    }
  }

  if (skip){
    if(debug){WriteLine("\t Name ist nicht in der Raumliste und wird übersprungen");}
  }

  !// Nur Heizgruppen vom Gerätetyp HmIP-HEATING berücksichtigen
  if(("HmIP-HEATING" == device.HssType()) && (!skip))
  {
    string channelid;
    foreach(channelid,device.Channels().EnumUsedIDs())
    {
      var channel = dom.GetObject(channelid);
      if(debug){WriteLine("\t Channel:"#channel#" (id:"#channelid#")");}

      !// Nur Kanäle vom Typ HEATING_CLIMATECONTROL_TRANSCEIVER berücksichtigen
      !WriteLine(channel.HssType());
      if("HEATING_CLIMATECONTROL_TRANSCEIVER" == channel.HssType())
      {
        var     interface   =   dom.GetObject(channel.Interface());
        var     datapoint   =   interface#"."#channel.Address();
        if(debug){WriteLine("\t Datapoint:"#datapoint);}
        integer currentstate=   dom.GetObject(datapoint#".SET_POINT_MODE").Value();
        if(debug){WriteLine("\t Zustand vorher: "#currentstate);}

        !// Modi: 0 = Auto, 1 = Manuell, 2 = Urlaub. Nur Abweichungen korrigieren.
        integer zielModus = 1;
        string zielName = "Manuell";
        if(newMode)
        {
          zielModus = 0;
          zielName = "Auto";
        }
        if( currentstate != zielModus )
        {
          dom.GetObject(datapoint#".CONTROL_MODE").State(zielModus);
          if(debug){WriteLine("\t Setze auf "#zielName);}
          if(log){logObj.State("Moduskorrektur für Heizgruppe:" # device # " auf \"" # zielName # "\" setzen!");}
        }
        !// Wir können aufhören weiter zu suchen, es gibt nur einen Heating Device Channel
        break;
      }
    }
  }

}
