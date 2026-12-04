# Alarmmeldungen: begrenzte lokale Prüfungen

Alle Befehle vom Projektstamm ausführen:

```sh
python3 Tests/Addon-Alarmmeldungen/test_data.py
python3 Tests/Addon-Alarmmeldungen/test_pages.py
python3 Tests/Addon-Prefix/test_prefix.py
python3 Tests/Addon-Prefix/test_prefix.py PrefixTests.test_parallel_log_sources
python3 Tests/Addon-Heizkurven-Raumtemperatur/test_filter.py
```

## Prüfumfang

- `test_data.py` führt den echten Tcl-Datenleser aus und erfasst dessen echte ReGa-Abfrage. Diese wird mit dem vorhandenen begrenzten Übersetzer aus `Tests/Skript3-Gemeinsame-Aktoren/test_gemeinsame_aktoren.py` ausgeführt. Mock-Objekte bilden ausschließlich die benutzten Getter und Zeichenkettenmethoden ab. Typkonstanten sind symbolische Mockwerte, keine Prüfung ihrer Firmwaredefinitionen.
- Geprüft werden aktive binäre Alarmvariablen, ausgeschlossene Logikvariablen und Geräte-/Raumnamen, mehrere Installationspräfixe einschließlich Metazeichen, Sortierung, Sonderzeichen und einmalige Protokolldekodierung, leere Antworten, Fehler und bedarfsgesteuertes Laden von `tclrega.so`.
- Ein binär eingelesenes CRLF-Fixture bildet die am 03.12.2026 auf CCU3-Firmware 3.89.11 mit Tcl 8.2.3 beobachteten `WriteLine`-Zeilenenden nach. Die sieben Daten-Testmethoden prüfen auch, dass kodierte CR/LF in Beschreibungen unverändert zurückgegeben werden.
- `test_pages.py` führt alle sieben echten HTML-CGIs mit lokalen ReGa-Fixtures aus: keine, eine und mehrere Alarmmeldungen sowie Abfragefehler. Es prüft Position unter der Navigation, Maskierung, erhaltene Zeilenumbrüche und vorhandene Hinweise, fehlende Quittierknöpfe sowie die generische Fehlermeldung ohne Rohfehler.
- Die drei Testmethoden von `test_pages.py` enthalten 35 Seiten-/Alarmfälle (je Seite null, eine, zwei, vier Alarme und Abfragefehler), eine CSS-Prüfung und einen zusätzlichen echten Systemvariablen-CGI-Fall für die drei Alarm-Info-Links. Geprüft werden separate kompakte Boxen je Alarm ohne globalen sichtbaren Warnungstitel, die drei bekannten Titel, ein maskierter unbekannter Titel, exemplarischer Protokolldateiname, Wettertext und langer mehrzeiliger Text mit Umlauten. Der Info-Link-Fall prüft präfigierte Namen mit Metazeichen und HTML-maskierte Beschreibungen. Die CSS-Prüfung vergleicht den kompakten Abstand mit Hinweisen, eckige Boxen und den erhaltenen braunen Warnungsrand.
- `test_prefix.py` prüft bestehende installationsbezogene CGI-Verträge. Der Prefix-Harness liefert für die zusätzliche Alarmabfrage eine gültige leere Antwort, ohne normale Fixtures zu verbrauchen.
- Der einzelne Prefix-Fall `test_parallel_log_sources` und `test_filter.py` prüfen den ebenfalls verwendeten Heizkurven-Harness. Dessen Pfadoperationen `dirname` und `join` bleiben lokale reine Zeichenkettenoperationen; die zusätzliche Alarmabfrage liefert eine gültige leere Antwort. Die bisherige Logfixture bleibt unverändert.

## Artefakte und Grenzen

Query, Fixtures und HTML-Ausgaben liegen unter `build/alarmmeldungen/` beziehungsweise `build/alarmmeldungen-ui/`. Die Ausgaben werden bei erneutem Aufruf überschrieben. Prüfprotokolle können nach `build/alarmmeldungen-data-test.log`, `build/alarmmeldungen-pages-test.log` und `build/alarmmeldungen-prefix-test.log` umgeleitet werden.

Die Tests benötigen nur vorhandenes Python und Tcl. Sie laden keine echte ReGa-Bibliothek, greifen nicht auf Netzwerk oder CCU zu und ändern keine Systemvariablen. Lokales Tcl und der begrenzte ReGa-Mock sind kein Kompatibilitäts- oder Laufzeitnachweis für CCU3/Tcl 8.2.3. Die HTML-Prüfung und die CSS-Quelltextprüfung sind kein Browser- oder Layouttest. ISO-8859-1-Verarbeitung auf der CCU und tatsächliche Firmware-Getter bleiben ohne CCU-Prüfung.

Gesonderter Read-only-Nachweis vom 03.12.2026: Der korrigierte lokale Helper wurde über SSH-Standardeingabe mit nativem Tcl und ReGa ausgeführt, ohne eine entfernte Datei zu ändern. Ergebnis: `CATCH=0`, `COUNT=0`. Belege unter `build/ccu-alarmmeldungen-reader/`: `native-protocol.log`, `local-data-test.log` und `native-fixed-reader.log`. Dieser erfolgreiche Fall bestätigt keine aktiven Alarmmeldungen oder Fehlerfälle auf der CCU und ist noch kein Nachweis der anschließenden Bereitstellung aller Webseiten.
