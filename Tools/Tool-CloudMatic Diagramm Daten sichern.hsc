!// Sichern der Cloudmatic Diagramm Daten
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

!// MRi: 2026-12-08 Shell-Aufrufe an die Systemprotokollsicherung angepasst. Synchrones Schreiben mit printf, Fehlerprotokollierung über stderr und Verzeichnisprüfung für USB-Symlinks.
!// Der Pfad sollte keine Leerzeichen enthalten
string pfad = "/media/usb1/";
!// Prefix für den Namen, er wird dann mit dem Datum und der Extension .LOG erweitert.
!// Diagrammdaten werden wöchentlich gespeichtert
!// Also z.B. HK-Diagramm_<name>_2025-11-01.log!
string prefix = "HK-CM-Diag_";
!// Anzahl der Dateien die erhalten bleiben sollen. Die ältesten Dateien werden automatisch gelöscht.
integer AnzahlDateien=10;

!// Debug Mouds, wir haben mehrere Levels 0 (Keine Debug Ausgaben)
integer DEBUG=0;

!//#######---Ende Variabler Bereich---####################################################################
!//Im Folgenden Hier keine Veränderungen vornehmen!

string cmd = "";
string stdout;
string stderr;
string dateiname;

!// Prüfen, ob das Sicherungsverzeichnis verfügbar ist
string pfadShell = pfad.Replace("'", "'\\''");
system.Exec("test -d '" # pfadShell # "' && ls '" # pfadShell # "' > /dev/null 2>&1 && printf '%s' OK", &stdout, &stderr);
if (stdout.Trim() != "OK") {
    WriteLine(pfad # " is NOT available.");
    quit;
}

!// Lade die Diagrammliste
object logVar = dom.GetObject("_CM_diagrams_");
if (!logVar){
  WriteLine("_CM_diagrams_ ist nicht definiert!");
  quit;
}
string logValues = logVar.Value();
if(DEBUG){WriteLine("_CM_diagrams_" # logValues);}

!// Über alle Diagramme laufen
string logVal;
foreach(logVal, logValues.Split(";")){
  if(DEBUG){WriteLine("logVal=" # logVal);}
  string stringDP = logVal.StrValueByIndex(",", 0);
  string valueStringName = logVal.StrValueByIndex(",", 1);
  real digits = logVal.StrValueByIndex(",", 2);
  string diffMinutes = logVal.StrValueByIndex(",", 3);
  integer active = logVal.StrValueByIndex(",", 4);
  string diagrammName = logVal.StrValueByIndex(",", 5)
                .Replace(" ","_")
                .Replace("ß","ss")
                .Replace("ä","ae")
                .Replace("Ä","Ae")
                .Replace("ö","oe")
                .Replace("Ö","Oe")
                .Replace("ü","ue")
                .Replace("Ü","Ue");

  if (active != 0){
    !// String mit Daten laden
    if(DEBUG){WriteLine("----------------------------------------");}
    if(DEBUG){WriteLine("valueStringName=" # valueStringName);}
    string valueString = dom.GetObject(valueStringName).State().Replace(",",";");
    !if(DEBUG){WriteLine("valueString=" # valueString);}

    !// Cleanup. Lösche so viele Dateien, biss nur noch die entsprechende Anzahl übrig sind.
    cmd = "ls -w 1 -r '" # pfad.Replace("'", "'\\''") # prefix.Replace("'", "'\\''") # "'*'_" # diagrammName.Replace("'", "'\\''") # ".log'";
    !if(DEBUG){WriteLine("cmd="#cmd);}
    system.Exec(cmd,&stdout,&stderr);
    !if(DEBUG){WriteLine(stdout);}
    !if(DEBUG){WriteLine(stderr);}
    string datei;
    integer cnt=0;
    foreach(datei,stdout.Trim().Split("\n")) {
      !if(DEBUG){WriteLine("Zu löschen="  # datei);}
      if (cnt>=AnzahlDateien){
        if(DEBUG){WriteLine("Löschen=" # datei);}
        cmd = "rm '" # datei.Replace("'", "'\\''") # "' &";
        !if(DEBUG){WriteLine(cmd);}
        system.Exec(cmd);
      }
      cnt=cnt+1;
    }

    !// String aufspalten und neu aufbauen
    integer n = valueString.StrValueByIndex(";",0).ToInteger();
    if(DEBUG){WriteLine("Anzahl Eintrge=" # n);}
    integer i = 0;
    string alleEintraege="";
    string aktDatum="";
    integer iPos=valueString.Find(";");
    !// Diese Schleife mit StrValueByIndex ist extrem viel langsamer.
    !// Wir nehmen einfach Substr. Eine Schleife die Zeichenweise prüft geht.
    !// Ich benutzer aber die Substr Variant, die weniger Script Schritte auslöst.
    valueString = valueString.Substr(iPos+1);
    iPos = valueString.Find(";");
    while ((iPos>=0) && (valueString.Length()!=0))
    {
      !// Ersten Teilstring nehmen
      alleEintraege = alleEintraege # valueString.Substr(0,iPos+1);
      valueString = valueString.Substr(iPos+1);
      !// Zweiter Teilstring
      iPos = valueString.Find(";");
      alleEintraege = alleEintraege # valueString.Substr(0,iPos) # "\n";
      valueString = valueString.Substr(iPos+1);
      iPos = valueString.Find(";");
    }

    !// Sortieren der Einträge
    string kleinster;
    valueString = "";
    string eintrag;
    while (alleEintraege.Length()){
      kleinster = alleEintraege.StrValueByIndex("\0",0);
      foreach(eintrag,alleEintraege.RTrim().Split("\n")){
        if (eintrag<kleinster){
          kleinster = eintrag;
        }
      }
      valueString = valueString # kleinster # "\n";
      iPos = alleEintraege.Find(kleinster);
      alleEintraege = alleEintraege.Substr(0,iPos) # alleEintraege.Substr(iPos+kleinster.Length()+1);
    }
    !if(DEBUG){WriteLine("valueString=\n" # valueString);}

    !// Zuletzt geschriebene Daten suchen
    boolean modusSuchen=true;
    string aktDatum;
    string zuSchreiben;
    string letzterGeschriebenerDatensatz;
    while (true){
      !// Modus Suche oder Schreiben starten
      aktDatum="";
      zuSchreiben="";
      letzterGeschriebenerDatensatz="";
      string eintrag;
      !// Letztes Newline entfernen
      !if(DEBUG){WriteLine("valueString=\n" # valueString);}
      foreach(eintrag,valueString.RTrim().Split("\n")){
        !// Wir wollen keine Semikolons, wir wollen Tabs
        !// Wir testen mal das Datum und prüfen ob wir noch auf der aktuellen Datum liegen
        eintrag = eintrag.Replace(";","\t");
        !if(DEBUG){WriteLine("Eintrag=" # eintrag);}
        string stmpDate = eintrag.StrValueByIndex("\t",0).StrValueByIndex(" ",0);

        !// Wohenanfang suchen
        stmpDate = (stmpDate.ToTime().ToInteger()-((stmpDate.ToTime().Format("%u").ToInteger()-1)*86400)).ToTime().Format("%F");
        !if(DEBUG){WriteLine("aktDatum=" # aktDatum # " stmpDate="#stmpDate);}
        if ((aktDatum=="") || (aktDatum!=stmpDate)){
          !// Start? Dann ist aktDatum leer. Ansonsten bestehende Daten speichern
          if(DEBUG){WriteLine("Datum=" # stmpDate);}
          if (aktDatum){
            !// Alte Daten speichern, wenn vorhanden
            if (zuSchreiben.Length()>0){
              !// Zeilenschaltung am Ende entfernen, denn den haben wir schon
              if(DEBUG){WriteLine("Dateiname="#dateiname);}
              if(DEBUG){WriteLine("Daten schreiben 1: " # dateiname # " Bytes: " # zuSchreiben.Length());}
              string logTextShell = zuSchreiben.Replace("'", "'\\''");
              string dateinameShell = dateiname.Replace("'", "'\\''");
              cmd = "printf '%s' '" # logTextShell # "' >> '" # dateinameShell # "'";
              stdout = "";
              stderr = "";
              system.Exec(cmd, &stdout, &stderr);
              if (stderr.Trim() != "") {
                string logFehler = "FEHLER CloudMatic-Diagramsicherung 1: Datei=" # dateiname # " Fehler=" # stderr;
                WriteLine(logFehler);
                system.Exec("logger -p user.err '" # logFehler.Replace("'", "'\\''") # "'");
                quit;
              }
              zuSchreiben = "";
            }else{
              !// Sollten wir gerade in den Schreibmodus gegangen sein, aber nun einen Dateiwechsel
              !// haben, dann hatten wir gerade den letzten Datensatz gefunden. Und wir suchen auch in dern
              !// neuen Datei weiter
              modusSuchen = true;
            }
          }
          !// Datumswechsel. Neue Datei.
          aktDatum = stmpDate;
          !// neuen Dateiname setzen
          dateiname = pfad # prefix # aktDatum # "_"# diagrammName # ".log";
          if(DEBUG){WriteLine("Dateiname="#dateiname);}
          if(modusSuchen){
            !// Wir laden den zuletzt gelesenen Datensatz
            cmd = "tail -n 1 '" # dateiname.Replace("'", "'\\''") # "'";
            !if(DEBUG){WriteLine("cmd="#cmd);}
            stdout="";
            system.Exec(cmd,&stdout,&stderr);
            !if(DEBUG){WriteLine("stdout="# stdout);}
            !if(DEBUG){WriteLine("stderr="# stderr);}

            !// Evtl. diesen Datensatz suchen, wenn da was war, ist kein Datensatz (keine Datei vorhanden)
            !// gehen wir sofort in den Schreibmodus
            letzterGeschriebenerDatensatz = stdout.Trim();
            !if(DEBUG){WriteLine("letzterGeschriebenerDatensatz=" # letzterGeschriebenerDatensatz);}
            modusSuchen = (letzterGeschriebenerDatensatz!="");
            if(DEBUG){WriteLine("modusSuchen=" # modusSuchen # " letzterGeschriebenerDatensatz=" # letzterGeschriebenerDatensatz);}
          }
        }

        !// Prüfe ob wir die Zeile erreicht haben, die wir bereits geschrieben haben
        if (modusSuchen){
          if (eintrag.Trim()==letzterGeschriebenerDatensatz){
            !// Wir können sofort anfangen zu schreiben, ist aber möglich,
            !// das dies der letzte Einrag war.
            modusSuchen = false;
            if(DEBUG){WriteLine("Modus Suchen: Datensatz gefunden, Wechsel nach Modus schreiben und Daten sammeln");}
          }
        }else{
          !// Wir sammeln die Daten und haben alles gelesen um es zu schreiben
          !// Jetzt können wir die while(true) Schleife abbrechen.
          zuSchreiben = zuSchreiben # eintrag # "\n";
        }
      }

      !// Wir haben die Liste einmal durch.
      if (modusSuchen){
        !// Wenn wir hierher kommen, dann haben wir keinen passenden datensatz gefunden
        !// Wir starten von vorne und schreiben jetzt alles
        if(DEBUG){WriteLine("Modus: Suchen. Stop! Keine Daten gefunden, alle Daten sammeln");}
        modusSuchen = false;
      }
      else
      {
        !// Jetzt haben wir alle Daten zum schreiben fertig
        !if(DEBUG){WriteLine(zuSchreiben);}
        if(DEBUG){WriteLine("Modus: Schreiben. Stop! Gefundene Daten schreiben");}
        break;
      }
    }

    !// Rest schreiben
    if (zuSchreiben.Length()>0){
      !// Zeilenschaltung entfernen, denn den haben wir schon
      if(DEBUG){WriteLine("Daten schreiben 2: " # dateiname # " Bytes: " # zuSchreiben.Length());}
      string logTextShell = zuSchreiben.Replace("'", "'\\''");
      string dateinameShell = dateiname.Replace("'", "'\\''");
      cmd = "printf '%s' '" # logTextShell # "' >> '" # dateinameShell # "'";
      stdout = "";
      stderr = "";
      system.Exec(cmd, &stdout, &stderr);
      if (stderr.Trim() != "") {
        string logFehler = "FEHLER CloudMatic-Diagramsicherung 2: Datei=" # dateiname # " Fehler=" # stderr;
        WriteLine(logFehler);
        system.Exec("logger -p user.err '" # logFehler.Replace("'", "'\\''") # "'");
        quit;
      }
      zuSchreiben = "";
    }else{
      if(DEBUG){WriteLine("Daten schreiben 2: Keine Daten zu schreiben " # dateiname);}
    }
  }
}

WriteLine("Alles fertig...");

