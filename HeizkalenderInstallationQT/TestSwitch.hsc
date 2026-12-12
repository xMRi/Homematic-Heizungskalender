!// SPDX-License-Identifier: GPL-3.0-or-later
!// Aus HeizkalenderInstallation/RaumDlg.cpp, Martin Richter (xMRi-Software)
var ch = dom.GetObject(%CHANNEL%);
if (!ch){
  WriteLine("Schaltobjekt wurde nicht gefunden");
} else {
!// Aktueller Wert der Einstellung
  var dp = ch;
  if (!(ch.IsTypeOf(OT_VARDP) || ch.IsTypeOf(OT_ALARMDP))) {
    dp = ch.DPByHssDP("STATE");
  }
  if (!dp) {
    WriteLine("Fehler# - Datenpunkt/Parameter \"STATE\" wurde nicht gefunden");
  } else {
    WriteLine(dp.State());
  }
}
