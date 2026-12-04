# ChurchTools-Sonderbefehlsperre

Vom Projektstamm ausführen:

```sh
python3 Tests/ChurchTools-Sonderbefehle-Sperren/test_sperren.py
```

Die Tests benötigen Python 3 und lokal Git mit dem Ausgangscommit
`f37fcab4e06f7205cd6a8ab49f6ebccbd12efeb5`, keine zusätzlichen Python-Pakete
und keinen Netzwerkzugriff. Dieser Commit ist die Ausgangsbasis des Branches
`feat/frostschutz` und entspricht dessen übernommenem Stand von `upstream/main`.
Die feste Referenz bleibt auch nach einem Commit der Umsetzung gültig.

## Umfang

- Quelltextnachweis: Der vollständige bisherige Parser ist von der
  Sperrbedingung umschlossen. Beim Vergleich werden ausschließlich führende
  Leerzeichen beziehungsweise Tabulatoren und Leerzeilen ignoriert. Programmzeilen,
  Bedingungen, Literale und innere Blockgrenzen müssen unverändert bleiben.
  Eine negative Vergleichsprobe verändert ein Literal und muss erkannt werden.
  `cap="0"` steht davor, Listenaufbau und Logging
  stehen unverändert danach.
- Die optionale, präfigierte Variable wird einmal vor der Terminschleife gelesen.
  Der Ausgangswert ist False, die Objektprüfung schützt das Lesen.
- Alle sieben Initialisierungsarrays besitzen sieben indexgleiche Einträge.
  Bei Neuanlage ist die Sperre Falsch (`0`, „Erlaubt“).
  Die bisherigen sechs Einträge und der gesamte anschließende Code einschließlich
  Existenzprüfung bleiben gegenüber dem Ausgangscommit unverändert.
- Getrennte Python-Modellfälle prüfen aktive, inaktive und fehlende Sperre,
  Sonderbefehle, Kleinschreibung, normale Texte, ungültige Zahlen und fehlende
  Abschlusszeichen. Die Beispiele verwenden feste Grundtemperatur und Platzhalter
  für bereits zulässige Termine im Schaltlisten-Zeitfenster.

## Grenzen

Die Modelle sind kein HSC-Interpreter und kein Nachweis aller ReGa-Zahlen- oder
Zeichenkettenkonvertierungen. Die bestehenden Parser-Eigenheiten werden nicht
repariert. Es werden weder ChurchTools-API noch CCU, Sensoren oder Aktoren
angesprochen. Die Tests sind kein CCU-Laufzeitnachweis und kein Frostschutztest.
