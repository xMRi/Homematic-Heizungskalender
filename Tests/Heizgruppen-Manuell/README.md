# Heizgruppen auf Manuell oder Auto

Vom Projektstamm ausführen:

```sh
python3 Tests/Heizgruppen-Manuell/test_manually.py
```

Der enge Quelltext-/Mocktest prüft den tatsächlichen Modusblock mit den Istwerten
0, 1, 2 und 7 für beide Ziele: Manuell (1) und Auto (0). Bei identischem Ist-/Zielwert
erfolgt kein Schreibbefehl, Urlaub (2) wird auf das konfigurierte Ziel korrigiert.
Der Auswahlblock wird streng auf seine unterstützte Struktur geprüft und mit
Konfigurationswerten 0/1 und einem weiteren Nicht-0-Wert, Wildcard, Vorrang des
konkreten Eintrags, Nichttreffer und leerer Liste mit beiden automode-Vorgaben
gemockt. Quelltextwachen
sichern Geräte-/Kanalfilter, Präfix und optionale Systemvariablen-Auswahl ab.

Dies ist kein vollständiger HSC-Interpreter und kein CCU-Laufzeit- oder
Funkbestätigungstest. Debug- und Logausgaben werden nicht ausgeführt.
