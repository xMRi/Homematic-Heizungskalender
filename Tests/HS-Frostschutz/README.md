# HS-Frostschutz: lokale Fokusprüfungen

Aufruf vom Projektstamm:

```sh
python3 Tests/HS-Frostschutz/test_frostschutz.py
```

Der begrenzte Quellblock-Mock führt die echte Skript-4-Quelle sowie den
optionalen HK4-Leseblock von Skript 3 und dessen Kern ab dem vorgelagerten
Raum-Aktoren-Aufbau aus. Der vollständige Skript-3-Kopf ist nicht abgedeckt,
dies ist kein Ende-zu-Ende-Test. Kalenderloop, Lookup,
HK4-Validierung, Frostloop, Nachtschaltung und Auffanglogik bleiben produktiver
Quellcode. Die Aktorenliste wird nicht in Python rekonstruiert.

Geprüft werden Temperaturschwelle und Nullwert, Ersatzdatenpunkt, fehlende und
leere Sensoren, HS-Modus, Statusunabhängigkeit, exakte Namen, Gruppen und
Deduplikation, Präfixmetazeichen ohne Listentrenner, Entfernung alter Anforderungen,
neue Alarmstarts und unabhängiges Logging. Skript 4 darf ausschließlich HK4-Objekte
beschreiben. Skript 3 prüft Kalender-ODER-Frostbedarf, Status 0/2/3,
HS-Sensorausschluss, ungültige Anforderungen, Nachtschaltung, Auffanglogik und
den Ausschluss alter Steuerwerte `-4`.

Leere Sensorfelder werden ohne Objektabfrage und Diagnose übersprungen. Eine alte
Anforderung entfällt dabei mit genau einem Entfallprotokoll. Bei konfigurierten
fehlenden Sensorobjekten, fehlenden Temperaturdatenpunkten und Nullwerten bleiben
die Diagnosen erhalten.

Dies sind lokale Quellcode-Mocks, keine CCU-Laufzeittests. Zeitzonen,
Funkbestätigung und Sensorausfallalter werden nicht nachgewiesen.
