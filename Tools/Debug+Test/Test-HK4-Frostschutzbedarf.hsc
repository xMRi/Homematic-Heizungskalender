!// MANUELLER TEMPERATURTEST: separate Testkopie von HK-Skript 4_Frostschutz.hsc
!// Stand:    09.12.2026
!// Copyright (C) 2026 by Team Heizkalender
!// GNU General Public License Version 3 (GPLv3) oder neuer.
!// Keine Garantie oder Haftung. Nutzung auf eigene Verantwortung.
!// MRi: 2026-12-09 Im manuellen Frostschutztest eine CCU-Zahlvariable als HS-Temperaturquelle unterstützen.
!// TT:  2026-12-08 Nativen Frostalarm einheitlich als HK-Alarm-Frostschutz ansprechen; Gerätekanalprüfung der produktiven Quelle nachführen.
!// TT:  2026-12-05 Vollständige Skript-4-Logik testen, nur für UG-Raum 1 intern 2,4 Grad simulieren.
!// Voraussetzungen: HK4-Init ausgeführt, Programm 4 deaktiviert, Skript 3 aktiv.
!// Zielraum normal Aus, ohne Kalender-Heizphase; für Neualarm noch nicht in HK4-Frostschutz.
!// Die Simulation setzt eine lesbare Temperaturquelle voraus (Sensorkanal oder CCU-Zahlvariable).
!// Keine Sensor- oder Raumstatus-Schreibzugriffe. HK4-Anforderung, Log und Alarm sind echt.
!// Der nächste reguläre Skript-3-Lauf kann echte Aktoren und die Heizung einschalten.
!// Andere HS-Räume werden mit ihren echten Messwerten vollständig weiter geprüft.
!// Zum Beenden produktives Skript 4 manuell mit echten Messwerten ausführen.
!// Die reale Zielraumtemperatur muss mindestens 5 Grad für den Anforderungsentfall sein.
!// Skript 3 weiterlaufen lassen und Ausschalten ohne Kalenderbedarf prüfen, dann Programm 4 reaktivieren.
!// Nicht pauschal HK4-Frostschutz leeren. Dieser Test ersetzt nicht das produktive Skript 4.
string vrp="";
boolean DEBUG=true;
string testRaum="HKG-Raum-UG-Raum-1";
real testTemperatur=2.4;

!// Eingänge und Ausgaben: Raumzuordnungen lesen, nur eigene HK4-Variablen schreiben.
!// HK4-Logging steuert die Protokollierung, nicht die Frostschutzprüfung.
object fsListe=dom.GetObject(vrp # "HK4-Frostschutz");
object fsKonfig=dom.GetObject(vrp # "HK2-HKG-Liste");
object fsLog=dom.GetObject(vrp # "HK4-Log");
object fsLogging=dom.GetObject(vrp # "HK4-Logging");
object fsAlarm=dom.GetObject(vrp # "HK-Alarm-Frostschutz");
boolean fsLogAn=false;
boolean fsLogGeschrieben=false;
if (fsLog && fsLogging) {
  fsLogAn=((fsLog.ValueType()==ivtString) && (fsLogging.State()!=0));
}
string fsAlt="";
if (fsListe) { fsAlt=fsListe.State(); }
!// Die neue Liste vollständig aus aktuellen Messwerten aufbauen, nicht alte Einträge verlängern.
!// fsAlt dient nur zum Erkennen neuer und entfallener Anforderungen.
string fsNeu="";
string fsStarts="";
string fsGeprueft=";";
string fsRaeume="";
if (fsKonfig) { fsRaeume=fsKonfig.State().Replace("+",";"); }
string fsRaum;
object fsObjRaum;
object fsSensor;
object fsDP;
string fsWerte;
string fsKanal;
string fsDiagnose;
real fsIst;
!// Raumgruppen auflösen und jeden vollständigen Raumvariablennamen nur einmal prüfen.
!// Semikolons um die Namen verhindern Treffer auf ähnlich benannte Räume.
foreach(fsRaum,fsRaeume.Split(";")) {
  if ((fsRaum=="") || fsGeprueft.Contains(";" # fsRaum # ";")) { continue; }
  fsGeprueft=fsGeprueft # fsRaum # ";";
  fsObjRaum=dom.GetObject(fsRaum);
  if (!fsObjRaum) { continue; }
  fsWerte=fsObjRaum.State();
  if (fsWerte.StrValueByIndex(";",1)!="HS") { continue; }
  !// Im HS-Raum ist Feld 6 die Temperaturquelle, die folgenden Felder sind Schaltaktoren.
  fsKanal=fsWerte.StrValueByIndex(";",6);
  !// Bewusst sensorlose Räume still überspringen; alte Anforderungen entfallen unten weiterhin.
  if (fsKanal=="") { continue; }
  fsDiagnose="";
  fsSensor=dom.GetObject(fsKanal);
  if (!fsSensor) {
    fsDiagnose="Temperaturquelle fehlt";
  } else {
    if (fsSensor.IsTypeOf(OT_CHANNEL)) {
      !// Je nach Gerät heißt der Isttemperatur-Datenpunkt unterschiedlich.
      fsDP=fsSensor.DPByHssDP("ACTUAL_TEMPERATURE");
      if (!fsDP) { fsDP=fsSensor.DPByHssDP("TEMPERATURE"); }
      if (!fsDP) { fsDiagnose="Temperaturdatenpunkt fehlt"; }
    } elseif (fsSensor.IsTypeOf(OT_VARDP) && (fsSensor.ValueType()==ivtFloat) && (fsSensor.ValueSubType()==istGeneric)) {
      fsDP=fsSensor;
    } else {
      fsDiagnose="Temperaturquelle ist weder Gerätekanal noch Systemvariable vom Typ Zahl";
    }
    if (fsDiagnose=="") {
      fsIst=fsDP.State().ToFloat();
      if (fsRaum==testRaum) {
        WriteLine("TEMPERATURTEST " # fsRaum # ": echte Sensortemperatur " # fsIst.ToString(1) # " Grad, intern simuliert " # testTemperatur.ToString(1) # " Grad");
        fsIst=testTemperatur;
      }
      !// 0 gilt bewusst als ungültiger Messwert; negative Werte lösen dagegen Bedarf aus.
      !// Kein Ersatzwert und keine Sensoraltersprüfung. Ab 5 Grad entfällt der Bedarf.
      if ((fsIst!=0.0) && (fsIst<5.0)) {
        if (fsNeu!="") { fsNeu=fsNeu # ";"; }
        fsNeu=fsNeu # fsRaum;
        if (!(";" # fsAlt # ";").Contains(";" # fsRaum # ";")) {
          if (fsStarts!="") { fsStarts=fsStarts # ";"; }
          fsStarts=fsStarts # fsRaum # " (" # fsIst.ToString(1) # " Grad)";
        }
      }
      if (fsIst==0.0) { fsDiagnose="Temperaturwert 0 wird nicht als Frostbedarf verwendet"; }
    }
  }
  if (fsDiagnose!="") {
    if (fsLogAn) { fsLog.State(fsRaum # ": " # fsDiagnose); fsLogGeschrieben=true; }
    if (DEBUG) { WriteLine(fsRaum # ": " # fsDiagnose); }
  }
}
!// Skript 3 liest die Liste beim nächsten Lauf und übernimmt allein Aktoren und Raumstatus.
!// Die gespeicherten Anforderungen haben keinen automatischen Zeitablauf.
if (fsListe) { fsListe.State(fsNeu); }
!// Nur den Anforderungsentfall melden, nicht den tatsächlichen Heizungszustand.
fsGeprueft=";";
foreach(fsRaum,fsAlt.Split(";")) {
  if ((fsRaum=="") || fsGeprueft.Contains(";" # fsRaum # ";")) { continue; }
  fsGeprueft=fsGeprueft # fsRaum # ";";
  if (!(";" # fsNeu # ";").Contains(";" # fsRaum # ";")) {
    if (fsLogAn) { fsLog.State("Frostschutzanforderung entfallen: " # fsRaum); fsLogGeschrieben=true; }
    if (DEBUG) { WriteLine("Frostschutzanforderung entfallen: " # fsRaum); }
  }
}
string fsMeldung;
!// Nur neu hinzugekommene Anforderungen gemeinsam melden, bestehende nicht erneut alarmieren.
!// Entfallener Bedarf quittiert einen bereits gesetzten Alarm nicht automatisch.
if (fsStarts!="") {
  fsMeldung="Neue Frostschutzanforderung: " # fsStarts # ". Beginn " # system.Date() # ", bis zur nächsten Prüfung ohne Frostbedarf.";
  if (fsLogAn) { fsLog.State(fsMeldung); fsLogGeschrieben=true; }
  if (DEBUG) { WriteLine(fsMeldung); }
  boolean fsAlarmGueltig=false;
  !// Die optionale Alarmvariable muss den nativen Alarmtyp besitzen.
  !// Ein fehlender oder falscher Alarm verhindert die oben geschriebene Anforderung nicht.
  if (fsAlarm) {
    fsAlarmGueltig=((fsAlarm.ValueType()==ivtBinary) && (fsAlarm.ValueSubType()==istAlarm));
  }
  if (fsAlarmGueltig) {
    fsAlarm.DPInfo(fsMeldung);
    fsAlarm.State(true);
    dom.RTUpdate(1);
  } else {
    if (fsLogAn) { fsLog.State("HK-Alarm-Frostschutz fehlt oder ist kein Alarmtyp"); fsLogGeschrieben=true; }
    if (DEBUG) { WriteLine("HK-Alarm-Frostschutz fehlt oder ist kein Alarmtyp"); }
  }
}
!// Nur bislang stille Läufe melden, keine Ereignisse oder Diagnosen überschreiben.
!// Kein Frostbedarf ist keine Aussage über Sensorvollständigkeit oder Heizungszustand.
if (fsLogAn && (!fsLogGeschrieben)) {
  if (fsNeu=="") {
    fsMeldung="Frostschutzprüfung abgeschlossen: kein Frostbedarf. Zeitpunkt " # system.Date();
  } else {
    fsMeldung="Frostschutzprüfung abgeschlossen: Frostbedarf unverändert: " # fsNeu # ". Zeitpunkt " # system.Date();
  }
  fsLog.State(fsMeldung);
  fsLogGeschrieben=true;
  if (DEBUG) { WriteLine(fsMeldung); }
}
