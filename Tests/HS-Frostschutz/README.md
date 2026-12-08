# HS-Frostschutz: lokale Fokusprüfungen

Aufruf vom Projektstamm:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 Tests/HS-Frostschutz/test_frostschutz.py
PYTHONDONTWRITEBYTECODE=1 python3 Tests/Skript3-Schalterfolg/test_schalterfolg.py
```

Der begrenzte Quellblock-Mock führt die echte Skript-4-Quelle sowie den
optionalen HK4-Leseblock von Skript 3 und dessen Kern ab dem vorgelagerten
Raum-Aktoren-Aufbau aus. Der vollständige Skript-3-Kopf ist nicht abgedeckt,
dies ist kein Ende-zu-Ende-Test. Kalenderloop, Lookup,
direkte HK4-Bedarfsprüfung, Frostloop, Nachtschaltung und Auffanglogik bleiben produktiver
Quellcode. Die Aktorenliste wird nicht in Python rekonstruiert.

Die Schwellenprüfungen beziehen sich auf den aktuellen Kopfwert von Skript 4
im Branch `feat/frostschutz`: Nicht-0-Messwerte unter 7 °C erzeugen oder erhalten eine Anforderung;
ab 7 °C sowie bei 0 entfällt sie. Die Grenzwerte -2, 0, 4.9, 5, 6, 6.9, 7 und
7.1 werden mit und ohne bestehende Anforderung an der echten Quelle im lokalen
Mock geprüft. Nur neue Anforderungen lösen einen Alarmstart aus.

Die Schwelle steht als lokale Variable `fsGrenze` im Kopf von Skript 4, nicht
als Systemvariable. Ohne Eingriff verwendet der Mock diesen Kopfwert. Ein
zusätzlicher Test ersetzt gezielt dessen einmalige Deklaration durch 5.0 und
prüft neue und bestehende Anforderungen unter, auf und über dieser Grenze
sowie im Bereich bis 7 °C.

Geprüft werden Temperaturschwelle und Nullwert, Ersatzdatenpunkt, fehlende und
leere Sensoren, HS-Modus, Statusunabhängigkeit, exakte Namen, Gruppen und
Deduplikation, Präfixmetazeichen ohne Listentrenner, Entfernung alter Anforderungen,
neue Alarmstarts und unabhängiges Logging. Skript 4 darf ausschließlich HK4-Objekte
beschreiben. Skript 3 prüft Kalender-ODER-Frostbedarf, Status 0/1/2/3,
HS-Sensorausschluss, ungültige Anforderungen, Nachtschaltung und Auffanglogik.
Die frühere Sonderbehandlung alter Steuerwerte `-4` ist entfernt und wird nicht
als Kompatibilitätsverhalten geprüft.

Neue Dauer-AUS-Befehle bei gültigem HS-Frostbedarf erzeugen aus Status 0/1/3
keine AUS-Steuerung und enden in Status 1. Ein vorheriges Dauer-EIN wird dabei
aufgehoben. Nach Entfall des Frostbedarfs wird normal ausgeschaltet, ohne
Dauer-AUS wiederherzustellen. Ohne Frostbedarf bleibt der Sonderbefehl unverändert.
Wiederholte Frostlisteneinträge erzeugen keine zusätzlichen Steuerbefehle;
leere, nicht konfigurierte und nicht exakt passende Namen sowie andere Modi
begründen keinen Frostbedarf und unterdrücken kein Kalender-AUS.

Gemischte HS-Ziele aus Relais, logischer Systemvariable und Alarmvariable werden
einzeln geschaltet, die Temperaturquelle bleibt unberührt. Fehlende Ziele oder
STATE-Datenpunkte verhindern nicht das Schalten anderer Ziele. Kalenderbedarf,
Frostbedarf und ihr Entfall werden gemeinsam mit normalem AUS, Nachtprüfung und
Auffanglogik geprüft. Die Standardmodi H, S und HS einschließlich frei benannter
Schaltvariablen bleiben abgedeckt; der entfallene Modus V wird nicht simuliert.

Leere Sensorfelder werden ohne Objektabfrage und Diagnose übersprungen. Eine alte
Anforderung entfällt dabei mit genau einem Entfallprotokoll. Bei konfigurierten
fehlenden Sensorobjekten, Nichtkanal-Objekten, fehlenden Temperaturdatenpunkten
und Nullwerten bleiben die Diagnosen erhalten. Ein Nichtkanal-Sensor wird vor
DPByHssDP erkannt; eine alte Anforderung wird einmal entfernt, ohne Ersatzwert.

Dies sind lokale Quellcode-Mocks, keine CCU-Laufzeittests. Zeitzonen,
Funkbestätigung und Sensorausfallalter werden nicht nachgewiesen.
