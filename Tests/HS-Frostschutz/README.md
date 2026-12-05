# HS-Frostschutz: lokale Fokusprüfungen

Aufruf vom Projektstamm:

```sh
python3 Tests/HS-Frostschutz/test_frostschutz.py
```

Der Test extrahiert den echten Frostschutzplanungsblock aus Skript 2 sowie die
echten EIN-, AUS- und Zulassungsblöcke aus Skript 3. Der vorhandene beschränkte
Python-Übersetzer simuliert nur die hier verwendete HSC-Teilmenge. Sensoren,
Systemvariablen, Alarm und Aktoren sind lokale Mocks. Die Zeitdarstellung ist
eine deterministische Mock-Darstellung, keine Prüfung der lokalen CCU-Zeitzone.

Geprüft werden raumweise Auslösung, Nullwertgrenze, unveränderte eigene
Phasenendzeit und Einträge, zeitlich unabhängige Stunden, Wiederholung,
zusammengefasste neue Starts im Alarm, Alarmfehler und Schaltstatus,
Überlappungen und die bestehenden offenen 160-Sekunden-Grenzen. Die echte
Auffanglogik wird mit aktiver und entfernter Schutzphase ausgeführt. Aus der
Nachtschaltung wird der Statusblock für Status 1 ausgeführt. Der generische
Mock führt außerdem den vorgelagerten upstream Raum-Aktoren-Aufbau aus.
Der Hauptloop verwendet den echten Lookup-Quellblock dieser Liste, keine
erneute Aktorenextraktion aus Raumwerten im Testsetup. Präfixähnliche Räume,
Gruppen und Deduplikation, ausgeschlossene HS-Sensorfelder und nicht
vorbereitete Raumvariablen werden gezielt geprüft.
Raumübergreifender Aktorbedarf gehört nicht zu diesem Port. Die
Heizkurvenkontrolle wird nur durch einen engen Quelltextbeleg abgesichert.
Die Kalenderberechnung läuft nicht vollständig in diesem Mock; der defensive
Ausschluss eines Kalender-Steuerungswerts `-4` wird als eigener Quellblock ausgeführt.
Laufende eigene Phasen werden auch bei warmem, fehlendem oder 0-Messwert
ohne neue Sensorabfrage übernommen. Ein anderer HS-Raum erhält nur bei
eigenem kaltem Messwert eine eigene Stunde, nicht aufgrund eines fremden Auslösers.
Alle bisherigen Prüfthemen bleiben mit den Einzelraum-Erwartungen erhalten.
Es ist weder ein vollständiger HSC-Interpreter noch ein ReGa-/CCU-Laufzeittest.
Funkbestätigung, Sensorausfallalter und echte Alarmanzeige sind nicht geprüft.

Zusätzliche Leerfeldfälle modellieren den gezielt beobachteten Fehlerpfad:
`GetObject("")` löst allein keinen Fehler aus, kann aber die Objektbedingung
passieren; der anschließende Datenpunktzugriff scheitert. Dafür liefert nur
der Frostschutz-Mock ein wahrheitswertig gültiges Objekt mit Fehler beim
`DPByHssDP`-Aufruf zurück, ohne dessen nativen Objekttyp zu behaupten.
Geprüft werden fünf leere HS-Sensorfelder in einer gemischten Liste,
Präfixe/Gruppen/Deduplizierung und der unveränderte Erhalt einer eigenen
laufenden Stunde trotz leerem Sensorfeld. Das ist eine gezielte Simulation,
kein allgemeiner ReGa- oder CCU-Laufzeitnachweis.
