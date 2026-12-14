# System-Scheingerät im Heizgruppen-Tool

Vom Projektstamm ausführen:

```sh
python3 Tests/Heizgruppen-Systemgeraet/test_system_device.py
```

Die gezielten Modell- und Quelltextprüfungen prüfen den Filter für die exakte
Geräteadresse `System` vor jeder Geräte-HssType-Abfrage, auch bei Debug-Ausgaben.
Andere Adressen, Moduskorrektur nur bei Abweichung sowie Raumliste, Wildcard,
optionale Listenvariable und Standardwerte werden im Modell geprüft.
Quelltextprüfungen sichern die Position des Filters und den bestehenden
`CONTROL_MODE`-Setter ohne zusätzliche Solltemperatur-Schreibzugriffe ab.

Das Python-Modell führt kein HSC und keine ReGa aus. Es ist kein CCU-Laufzeittest
und kein Nachweis einer Geräteansteuerung. Es erfolgt kein CCU-Zugriff.
