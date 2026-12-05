!// Optionale HS-Schutzheizung aktivieren
!// Stand:    05.12.2026
!// TT:  2026-12-05 Optionalen Einzelraum-Frostschutz auf die aktuelle Alarmbasis übertragen.
!// Voraussetzung: HK2-Frostschutz-Aktiv ist als Logikvariable eingerichtet.
!// Vorher die zusammengehörigen neuen Fassungen von Skript 2 und 3 einspielen.
!// Dieses Skript aktiviert die produktive Schutzheizung, nicht automatisch ausführen.

string vrp="";
dom.GetObject(vrp # "HK2-Frostschutz-Aktiv").State(true);
WriteLine("HK2-Frostschutz-Aktiv auf TRUE gesetzt.");
