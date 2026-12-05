!// Skript 4: temperaturgeführte Frostschutzanforderungen für HS-Räume
!//================================================================================================
!// Stand:    05.12.2026
!// Copyright (C) 2026 by Team Heizkalender
!// GNU General Public License Version 3 (GPLv3) oder neuer.
!// Keine Garantie oder Haftung. Nutzung auf eigene Verantwortung.
!// TT:  2026-12-05 Frostbedarf unabhängig vom Kalender ermitteln, Starts mit Messwert alarmieren und Anforderungsentfall protokollieren.
!// Regelmäßig alle 30 Minuten aufrufen. Das CCU-Programm manuell einrichten und aktivieren.
!// Dieses Skript schaltet keine Aktoren und ändert keine Raumzustände.
!// Zum Deaktivieren Programm 4 stoppen und HK4-Frostschutz leeren.
string vrp="";
boolean DEBUG=false;

object fsListe=dom.GetObject(vrp # "HK4-Frostschutz");
object fsKonfig=dom.GetObject(vrp # "HK2-HKG-Liste");
object fsLog=dom.GetObject(vrp # "HK4-Log");
object fsLogging=dom.GetObject(vrp # "HK4-Logging");
object fsAlarm=dom.GetObject(vrp # "HK4-Alarm-Frostschutz");
boolean fsLogAn=false;
if (fsLog && fsLogging) {
  fsLogAn=((fsLog.ValueType()==ivtString) && (fsLogging.State()!=0));
}
string fsAlt="";
if (fsListe) { fsAlt=fsListe.State(); }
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
foreach(fsRaum,fsRaeume.Split(";")) {
  if ((fsRaum=="") || fsGeprueft.Contains(";" # fsRaum # ";")) { continue; }
  fsGeprueft=fsGeprueft # fsRaum # ";";
  fsObjRaum=dom.GetObject(fsRaum);
  if (!fsObjRaum) { continue; }
  fsWerte=fsObjRaum.State();
  if (fsWerte.StrValueByIndex(";",1)!="HS") { continue; }
  fsKanal=fsWerte.StrValueByIndex(";",6);
  fsDiagnose="";
  fsSensor=dom.GetObject(fsKanal);
  if ((fsKanal=="") || (!fsSensor)) {
    fsDiagnose="Temperaturquelle fehlt";
  } else {
    fsDP=fsSensor.DPByHssDP("ACTUAL_TEMPERATURE");
    if (!fsDP) { fsDP=fsSensor.DPByHssDP("TEMPERATURE"); }
    if (!fsDP) {
      fsDiagnose="Temperaturdatenpunkt fehlt";
    } else {
      fsIst=fsDP.State().ToFloat();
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
    if (fsLogAn) { fsLog.State(fsRaum # ": " # fsDiagnose); }
    if (DEBUG) { WriteLine(fsRaum # ": " # fsDiagnose); }
  }
}
if (fsListe) { fsListe.State(fsNeu); }
!// Nur den Anforderungsentfall melden, nicht den tatsächlichen Heizungszustand.
fsGeprueft=";";
foreach(fsRaum,fsAlt.Split(";")) {
  if ((fsRaum=="") || fsGeprueft.Contains(";" # fsRaum # ";")) { continue; }
  fsGeprueft=fsGeprueft # fsRaum # ";";
  if (!(";" # fsNeu # ";").Contains(";" # fsRaum # ";")) {
    if (fsLogAn) { fsLog.State("Frostschutzanforderung entfallen: " # fsRaum); }
    if (DEBUG) { WriteLine("Frostschutzanforderung entfallen: " # fsRaum); }
  }
}
string fsMeldung;
if (fsStarts!="") {
  fsMeldung="Neue Frostschutzanforderung: " # fsStarts # ". Beginn " # system.Date() # ", bis zur nächsten Prüfung ohne Frostbedarf.";
  if (fsLogAn) { fsLog.State(fsMeldung); }
  if (DEBUG) { WriteLine(fsMeldung); }
  boolean fsAlarmGueltig=false;
  if (fsAlarm) {
    fsAlarmGueltig=((fsAlarm.ValueType()==ivtBinary) && (fsAlarm.ValueSubType()==istAlarm));
  }
  if (fsAlarmGueltig) {
    fsAlarm.DPInfo(fsMeldung);
    fsAlarm.State(true);
    dom.RTUpdate(1);
  } else {
    if (fsLogAn) { fsLog.State("HK4-Alarm-Frostschutz fehlt oder ist kein Alarmtyp"); }
    if (DEBUG) { WriteLine("HK4-Alarm-Frostschutz fehlt oder ist kein Alarmtyp"); }
  }
}
