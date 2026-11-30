# Präfixauswahl im Addon prüfen

Vom Projektstamm ausführen:

```sh
python3 Tests/Addon-Prefix/test_prefix.py
python3 Tests/Addon-index-Termine/test_index.py
python3 Tests/Addon-Heizkurven-Raumtemperatur/test_filter.py
```

Benötigt werden Python 3 und lokales `tclsh`. Temporäre Fixtures und Query-Protokolle entstehen ausschließlich unter `build/` und werden nach den Tests entfernt. Die Harnesses laden keine CCU-Bibliothek und kontaktieren weder CCU noch Netzwerk.

## Umfang

- Vollständige CGI-Ausgaben für fehlende, leere und gesetzte Auswahl, einschließlich Präfixen mit Glob- und Regexzeichen.
- Fehlend und leer liefern beide die von der aktuellen Query immer ausgegebenen leeren Präfixmetadaten. Bei fehlender Auswahl enthält die Systemvariablenfixture keine globale Auswahlvariable.
- Alle fünf Seiten werden mit LF und CRLF am Ende der `===PREFIX===`-Metadatenzeile geprüft. Der temporäre Harness liest die Fixture binär, damit Tcl das CRLF nicht vor dem CGI-Parser normalisiert. Exakte Raumzellen, Optionsbeschriftungen und JSON-Raumnamen sowie die Heizkurvenlogquelle ohne Rest-CR werden geprüft.
- Exakte Terminzuordnung über eine Raumgruppe in `HK2-HKG-Liste`, separate Ressource, individuelle Vorlaufzeiten und Ist-Temperaturen.
- Sondertabellen und Dokumentationslinks für Schaltlisten, Raumlisten, Schaltzeiten und Heizkurvenkontrolle; globale Auswahl mit eigenem Link und maskierte Zugangsdaten.
- Query-Verträge für feste Abfragen und literale Namensprädikate, parallele Namensräume und getrennte Heizkurvenlogquellen.

## Grenzen

Die ReGa-Antworten sind synthetische Fixtures. Der Harness prüft den tatsächlich übergebenen Query-Quelltext, führt ihn aber nicht als ReGa aus. Das Python-Modell wertet ausschließlich die aus den Quellen extrahierten `StartsWith`-Prädikate aus, nicht den vollständigen ReGa-Kontrollfluss. Fehlende und leere Auswahl sind Antwortfälle, kein ausgeführter Nachweis von `dom.GetObject` oder dessen Fehlerverhalten.

Die Tests führen die echte Tcl-Verarbeitung und HTML-Ausgabe aus. Der Logharness kontrolliert grep-Argumente und liefert synthetische Zeilen; die anschließende Quellenauswahl läuft in der echten CGI. Lokales Tcl ist kein Tcl-8.2.3-Kompatibilitätsnachweis und kein CCU-Laufzeittest. Steuerzeichen und unausgeglichene geschweifte Klammern in Präfixen sind nicht abgedeckt. Die allgemeinen Logseiten bleiben installationsübergreifend.

Das Prüfprotokoll dieses Änderungsschritts liegt lokal unter `build/issue117-pruefung/`.
Die Vorher-/Nachher-Protokolle der CRLF-Korrektur liegen unter `build/addon-prefix-crlf/`.
