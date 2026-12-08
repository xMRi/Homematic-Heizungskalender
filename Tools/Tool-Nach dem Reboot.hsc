!// Programme nach dem Neustart der HomeMatic CCU3 ausführen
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
!//
!// MRi: 2026-12-08 Optionale Systemvariable Tool-Nach-dem-Reboot für Programme nach dem Neustart ergänzt. Die bisherige Liste bleibt als Beispiel verfügbar.
!// TT:  2026-11-29 Ungenutzte Logging-Vorgabe und übernommene Kommentare
!//                 zur Sicherung vor dem Neustart entfernt; Titel berichtigt.
!//
!// Dieses Tool wird ohne Startbedingung installiert.
!// Dadurch wird es immer nach dem Reboot der Maschine sofort ausgeführt.

!// Evtl. mehrere Prefixe. Leerer Prefix muss mit einer Leertaste gesetzt sein.
string vrps=" ";

!// Wird das Heizgruppen Tool ausgeführt, werden alle Geräte extern angesprochen und damit auch die
!// Temperatur ermittelt.
!// Bei leerer Liste wird die optionale Systemvariable Tool-Nach-dem-Reboot (Zeichenkette) gelesen.
!// Mehrere Programmnamen mit Semikolon trennen.
!// Für die feste Vorgabe die Beispielzeile aktivieren und die leere Deklaration auskommentieren.
!//     string listeProgramme = "Tool-Heizgruppen Modus zurücksetzen";
string listeProgramme = "";

!//#######---Ende Variabler Bereich---#############################################################
!//Im Folgenden Hier keine Veränderungen vornehmen!

if (listeProgramme == ""){
  object programmListe = dom.GetObject(ID_SYSTEM_VARIABLES).Get("Tool-Nach-dem-Reboot");
  if (programmListe){
    if (programmListe.ValueType() == ivtString){
      listeProgramme = programmListe.State();
    }
  }
}


!// Einträge in die Logs zuerst schreiben. Ist sinnlos, wenn das System Protokoll
!// nicht auf USB geschrieben wird.
string logs="HK;HK1;HK2;HK3";
string logPrefix;
string vrp;
foreach(vrp,vrps.Split(";")){
  vrp=vrp.Trim();
  foreach(logPrefix,logs.Split(";")){
    var logObj=dom.GetObject(vrp# logPrefix # "-Log");
    var loggingObj=dom.GetObject(vrp # logPrefix # "-Logging");
    if (logObj && loggingObj){
      if (loggingObj.State()!=0){
      	WriteLine("log");
        logObj.State("Reboot");
      }
    }
  }
}

!// Nach dem Reboot führen wir ein paar Skripte dirket aus
string programm;
foreach(programm,listeProgramme.Split(";")){
  var objpr = dom.GetObject(ID_PROGRAMS).Get(programm);
  if (objpr && objpr.Active()){
    objpr.ProgramExecute();
  }
}
