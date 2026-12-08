# Frostschutzanzeige im Addon (HK4)

Vom Projektstamm ausführen:

```sh
python3 Tests/Addon-Frostschutz/test_frostschutz.py
```

Python 3 und lokales Tcl werden benötigt. Der bestehende Präfix-Harness führt
die echten `index.cgi` und `sysvars.cgi` mit synthetischen ReGa-Rückgaben aus,
`hklog.cgi` und `syslog.cgi` laufen mit einer lokalen Dateiumleitung. Die
ReGa-Fixtures werden als ISO-8859-1 geschrieben und binär gelesen. Temporäre
Fixtures entstehen ausschließlich unter `build/` und werden nach dem Test
entfernt. Es erfolgen keine CCU- oder Netzwerkzugriffe.

Geprüft werden:

- Raumübersicht: Die optionale Liste `HK4-Frostschutz` (vollständige Namen
  einschließlich Installationspräfix) erzeugt bei exakt betroffenen Räumen die
  Warnmarkierung „Frostschutz angefordert“ in der vorhandenen Terminspalte.
  Fehlende, leere und nur aus Trennern bestehende Listen ändern nichts. Ein
  kalter Raum ohne Kalender, normale Termine einschließlich mehrerer Details
  sowie alle Raumstatus (0 bis 3) bleiben unverändert dargestellt. Die Markierung
  enthält kein Ende, keine Dauer und keine Aktoraussage. Exaktes Matching
  (`RaumA` gegen `RaumAA`, fremde oder fehlende Präfixe, Groß-/Kleinschreibung,
  `+`-Verbünde), Präfixe mit Metazeichen und HTML-Maskierung.
- Systemvariablen: eigene Gruppe `HK4-*` zwischen HK3 und Räumen;
  `HK-Alarm-Frostschutz` gehört zu den allgemeinen HK-Variablen. Vier
  Dokumentationslinks (`#hk4-frostschutz`, `#hk-alarm-frostschutz`,
  `#hk4-log`, `#hk4-logging`), Listenanzeige, unveränderte Boolean- und
  Logwerte, HTML-sichere Alarmbeschreibung, kein Alias für die alten
  `HK2-Frostschutz-*`-Namen, keine `-4`-Phasenbeschriftung in der
  `HK2-Schaltliste`. Exakter `HK4-`-Namensbereich im Abfragequelltext
  (kein `HK5-`, kein fremder Präfix).
- Alarmtitel `HK-Alarm-Frostschutz` als „Alarm Frostschutz“.
- `hklog.cgi`: Quellfilter `hk4` mit Dropdown-Eintrag, Zeilenklasse und
  unveränderten Filtern; der Nachtfilter bleibt auf HK2 und HK3 begrenzt.
  Das Teilmuster `*HK4-Log*` entspricht dem Verhalten der Filter für HK1 bis
  HK3 und trifft deshalb auch Quellen mit Installationspräfix.
- `syslog.cgi`: Hervorhebung von Zeilen mit `HK4-`.

Das sind lokale CGI-Prüfungen, kein Tcl-8.2.3-, ReGa- oder CCU-Laufzeitnachweis.
Die Namensprüfung der ReGa-Abfragen liest die echten Quelltexte, führt sie aber
nicht in ReGa aus. Schutzplanung, Aktorausführung und Alarmquittierung werden
hier nicht ausgeführt. Layout und Browserdarstellung sind keine Prüfaussagen
dieses Tests.
