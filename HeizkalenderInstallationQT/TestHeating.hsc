!// SPDX-License-Identifier: GPL-3.0-or-later
!// Aus HeizkalenderInstallation/RaumDlg.cpp, Martin Richter (xMRi-Software)
var ch = dom.GetObject(%CHANNEL%);
if (!ch){
  WriteLine("Kanal oder Systemvariable wurde nicht gefunden");
  WriteLine("");
} elseif (ch.IsTypeOf(OT_VARDP) || ch.IsTypeOf(OT_ALARMDP)){
  if ("%MODE%"=="HS"){
    WriteLine("");
    if (ch.IsTypeOf(OT_VARDP) && (ch.ValueType()==ivtFloat) && (ch.ValueSubType()==istGeneric)){
      WriteLine(ch.State());
    } else {
      WriteLine("Fehler# - Als Temperaturquelle ist eine Systemvariable vom Typ Zahl erforderlich");
    }
  } else {
    WriteLine("Fehler# - Zum Heizen ist ein Kanal mit Ziel- und Isttemperatur erforderlich");
    WriteLine("");
  }
} else {
  !// Aktueller Wert der Einstellung, wenn vorhanden
  if ("%TARGET%"!=""){
    var dp = ch.DPByHssDP("%TARGET%");
    if (!dp) {
      WriteLine("Fehler# - Datenpunkt/Parameter \"%TARGET%\" wurde nicht gefunden");
    } else {
      if (dp.ValueType()!=ivtFloat) {
        WriteLine("Fehler# - Der Zieltemperatur-Datenpunkt liefert keine Temperatur");
      } else {
        WriteLine(dp.State());
      }
    }
  } elseif ("%MODE%"=="H") {
    WriteLine("Fehler# - Der gewaehlte Geraetetyp hat keinen Zieltemperatur-Datenpunkt");
  } else {
    WriteLine("");
  }

  !// Aktueller Wert der Ist-Temperatur, wenn vorhanden oder gefragt
  string dpNames = "ACTUAL_TEMPERATURE	TEMPERATURE";
  if (dpNames!=""){
    string dpName;
    string strResult;
    foreach(dpName,dpNames){
      var dp = ch.DPByHssDP(dpName);
      if (!dp) {
        strResult = "Fehler# - Datenpunkt/Parameter \"" # dpName # "\" wurde nicht gefunden";
      } elseif (("%MODE%"=="H") && (dp.ValueType()!=ivtFloat)) {
        strResult = "Fehler# - Der Isttemperatur-Datenpunkt liefert keine Temperatur";
      } else {
        strResult = dp.State();
        break;
      }
    }
    WriteLine(strResult);
  }
}
