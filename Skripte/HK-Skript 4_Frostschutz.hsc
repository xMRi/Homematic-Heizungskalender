!// Skript 4: temperaturgeführte Frostschutzanforderungen für HS-Räume
!//================================================================================================
!// Stand:    09.12.2026
!// Copyright (C) 2026 by Team Heizkalender
!// GNU General Public License Version 3 (GPLv3) oder neuer.
!// Keine Garantie oder Haftung. Nutzung auf eigene Verantwortung.
!// MRi: 2026-12-09 Frostschutzbedarf für HS-Räume auch mit dem Messwert einer CCU-Zahlvariable prüfen.
!// TT:  2026-12-09 Bei aktivem Logging stille Läufe mit datierter Abschlussmeldung sichtbar machen, vorhandene Ereignisse und Diagnosen nicht überschreiben.
!// TT:  2026-12-08 Temperaturquellen vor Datenpunktzugriff als Gerätekanal prüfen, ungültige Quellen ohne Ersatzwert diagnostizieren; nativen Frostalarm einheitlich als HK-Alarm-Frostschutz ansprechen.
!// TT:  2026-12-07 Örtliche Frostschutzschwelle auf Empfehlung der Energieberatung von 5 auf 7 Grad erhöhen und im Skriptkopf einstellbar machen.
!// TT:  2026-12-05 Frostbedarf unabhängig vom Kalender ermitteln, Starts mit Messwert alarmieren und Anforderungsentfall protokollieren; bewusst leere Sensorfelder ohne wiederholte Diagnose überspringen und Ablauf erläutern.
!// Regelmäßig alle 60 Minuten aufrufen. Das CCU-Programm manuell einrichten und aktivieren.
!// Dieses Skript schaltet keine Aktoren und ändert keine Raumzustände.
!// Zum Deaktivieren Programm 4 stoppen und HK4-Frostschutz leeren.
!// Präfix wie in Skript 2 und 3 setzen; DEBUG ergänzt Ausgaben beim manuellen Test.
string vrp="";
boolean DEBUG=false;
!// Frostschutzschwelle in Grad Celsius: darunter Bedarf, ab dieser Grenze kein Bedarf.
real fsGrenze=7.0;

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
      !// 0 gilt bewusst als ungültiger Messwert; negative Werte lösen dagegen Bedarf aus.
      !// Kein Ersatzwert und keine Sensoraltersprüfung. Ab fsGrenze entfällt der Bedarf.
      if ((fsIst!=0.0) && (fsIst<fsGrenze)) {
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
