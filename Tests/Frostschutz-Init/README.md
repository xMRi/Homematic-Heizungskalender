# Manuelle HK4-Initialisierung

```sh
python3 Tests/Frostschutz-Init/test_init.py
```

Die echte Quelle von `HK-Init-Skript 4_Frostschutz.hsc` wird im begrenzten
Metadatenmock ausgeführt. Geprüft werden genau vier Variablen, Typen,
Standardwerte, Archivierung des Logs und Bestandsschutz einschließlich aktiver
Alarme und Präfixmetazeichen. Die gemeinsame Alarminitialisierung bleibt auf
drei Alarme beschränkt; Init 2+3 darf keine alte Frostaktivierung enthalten.
Die sieben Metadatenlisten werden nach Ausführung der echten Quelle auf jeweils
vier positionsgleiche Einträge geprüft, einschließlich der Alarm- und Booleanlabels.

Kein ReGa- oder CCU-Laufzeitnachweis, keine produktiven Schreibzugriffe.
