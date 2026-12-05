# Frostschutzanzeige im Addon

Vom Projektstamm ausführen:

```sh
python3 Tests/Addon-Frostschutz/test_frostschutz.py
```

Python 3 und lokales Tcl werden benötigt. Der bestehende Präfix-Harness führt
die echten `index.cgi` und `sysvars.cgi` mit synthetischen ReGa-Rückgaben aus.
Die ReGa-Fixtures werden als ISO-8859-1 geschrieben und binär gelesen.
Temporäre Fixtures entstehen ausschließlich unter `build/` und werden nach dem
Test entfernt. Es erfolgen keine CCU- oder Netzwerkzugriffe.

Geprüft werden Beschriftungen für Steuerungswert `-4`, unveränderte normale
Einträge, einzelne und gemischte Phasen, unabhängige Phasenzeiten verschiedener
HS-Räume, Präfixe, Dokumentationslinks sowie
HTML-Escaping der Alarmbeschreibung. Die beiden Frostschutzvariablen zeigen
den unveränderten ReGa-Wert einschließlich eines leeren Werts HTML-sicher an,
ohne Interpretation als Quittierung oder vollständige Abbildung der WebUI-Alarmliste.

Das sind lokale CGI-Prüfungen, kein Tcl-8.2.3-, ReGa- oder CCU-Laufzeitnachweis.
Die Schutzplanung, Aktorausführung und Alarmquittierung werden hier nicht
ausgeführt. Layout und Browserdarstellung sind keine Prüfaussagen dieses Tests.
