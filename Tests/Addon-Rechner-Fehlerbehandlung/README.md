# Rechner: Fehlerbehandlung beim Zahlenformat

Vom Projektstamm ausführen:

```sh
python3 Tests/Addon-Rechner-Fehlerbehandlung/test_fallbacks.py
```

Voraussetzungen: Python 3 und lokales `tclsh`.

Der Test extrahiert die echte `foreach`-Schleife zum Einlesen der globalen
Rechnerparameter aus `hkrechner.cgi` und führt sie mit synthetischen Rohzeilen
im lokalen Tcl aus. KV, AT, KA, GT, ATAKT und ATG werden jeweils mit positiven
Dezimalzahlen, negativen Zahlen, Null, ungültigem Text, leerem Text sowie
Sonderzeichen einschließlich eines Tcl-Befehls geprüft. Fehlerhafte Werte
müssen unverändert übernommen werden, ohne erneute Interpretation.
Die vorhandene Zeilentrimmung bleibt unverändert.

Eine Rückmutation aller sechs Aufrufe im Speicher zeigt zusätzlich, dass der
alte zweite `catch`-Parameter die Rohtextprüfung nicht besteht. Es werden keine
Fixture-Dateien geschrieben und keine ReGa-, HTML-, JavaScript- oder
CCU-Aufrufe ausgeführt. NaN/Inf werden nicht neu validiert.

Die Prüfung belegt ausschließlich das Verhalten dieses Quelltextblocks im
lokalen Tcl, keine Tcl-8.2-Kompatibilität oder erfolgreiche CCU-Ausführung.
Bestehendes HTML-/JavaScript-Escaping wird weder verändert noch hier geprüft.
