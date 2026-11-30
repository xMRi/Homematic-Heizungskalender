# Fokustests zur Protokollsicherung

Vom Projektstamm ausführen:

```sh
python3 Tests/Protokollsicherung-Pfade/test_paths.py
```

Die Tests lesen die sechs tatsächlich geänderten HSC-Befehlsausdrücke. Der eng begrenzte Parser erlaubt nur Zeichenketten, bekannte Variablen, Verkettung mit `#` und das vorhandene Apostroph-`Replace`. Er ist kein HSC-Interpreter.

Lokale `/bin/sh`-Aufrufe prüfen die literal angekommenen Argumente für Standardwerte und Pfade, Präfixe sowie vorhandene Dateinamen mit Apostrophen und Shell-Sonderzeichen. `ls`, `tail` und `rm` werden ausschließlich durch Argumentprotokollierer ersetzt. Nur `test -d` prüft echte temporäre Testverzeichnisse unter `build/`. Die absichtliche Expansion von `*.log`, die Pipeline und das Hintergrund-`&` bleiben erhalten; `wait` wird ausschließlich im Test ergänzt. Die Argumente werden als JSON ausgegeben. Temporäre Fixtures werden anschließend entfernt.

Quelltextprüfungen sichern Wochenmontagsformel, Dateinamenbildung, Dateilimit, DEBUG-Standard, Suchanker und vorhandenen Abschluss-Logger. Eine Rückmutation entfernt jeweils ein Apostroph-Escaping und muss durch die Quelltextprüfung abgewiesen werden. Ohne Apostrophe wird zusätzlich der erzeugte Befehl mit dem alten Ausdruck verglichen.

Die entfernte Variable hatte ausschließlich eine Deklaration und eine Zuweisung, keine Lesestelle. Es werden keine neuen Systemvariablen oder Schreibzugriffe eingeführt. Diese Tests prüfen weder ReGa-/HSC-Laufzeit noch CCU-Kompatibilität, tatsächliche Rotation, Protokollinhalte oder die laufende Heizung. Es gibt keinen CCU-Zugriff und keine echten Löschbefehle gegen Repository- oder CCU-Dateien.
