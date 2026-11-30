# Wetter- und Init-Bereinigung

Vom Projektstamm ausführen:

```sh
python3 Tests/Wetter-Init-Bereinigung/test_cleanup.py
```

Die Quelltextprüfungen sichern die sieben Stringverkettungen mit `#` (sechs
Präfixverkettungen und eine HKG-Listenverkettung) und die
indexgleiche Belegung aller sieben parallelen Init-Arrays (6, 14 und 11 Felder).
Dabei werden leere Vorgaben, der abschließende Logging-Trenner und unbeabsichtigte
Semikolons innerhalb von Beschreibungen ausdrücklich berücksichtigt.

Prüfsummen des freigegebenen Codes sichern außerdem unveränderte Definitionen,
Standardwerte, Zugangswertpriorität, Ressourcenlogik und Wetter-/API-Befehle.
Header und Kommentare sind ausgenommen. Bei späteren beabsichtigten Codeänderungen
müssen die Prüfsummen nach inhaltlicher Prüfung angepasst werden. Git oder ein
bestimmter HEAD-Stand werden für den Test nicht benötigt.

Es werden keine HSC-Skripte, API-Aufrufe oder produktiven Systemvariablenzugriffe
ausgeführt. Die Prüfung ist kein HomeMatic-Interpreter- oder CCU-Laufzeitnachweis.
