# Addon: ReGa-Fehlerseiten

Vom Projektstamm ausführen:

```sh
python3 Tests/Addon-Fehlerseiten/test_error_pages.py
```

Voraussetzungen: Python 3 und lokales `tclsh`.

Der Test führt die echten CGIs `index.cgi`, `hkconfig.cgi`, `sysvars.cgi`
und `hkkurve.cgi` aus. Nur `load` und `rega_script` werden ersetzt.
Der ReGa-Mock wirft absichtlich einen Fehler. Geprüft werden die vollständige
Fehlerausgabe, ISO-8859-1 im Content-Type und im Meta-Tag, HTML-Escaping
von `<`, `>`, `&` und doppelten Anführungszeichen sowie die unveränderte
Textübernahme von Dollarzeichen und Tcl-Befehlsklammern.
Ein Zähler bestätigt genau einen ReGa-Aufruf und keine Ausführung des
Befehls im Fehlertext. Die vollständige Ausgabe prüft auch das vorzeitige
Verlassen der Fehlerseite ohne nachfolgende normale Seitenausgabe.
Für `sysvars.cgi` wird zusätzlich die einmalige, unveränderte Definition
von `htmlquote` vor dem Fehlerpfad geprüft.

Es werden keine Hilfsdateien erzeugt und keine CCU oder Betriebsdaten
angesprochen. Normale Antworten und Präfixfälle sind nicht Bestandteil
dieses Tests. Der Rechner-Parameterblock wird separat unter
`Tests/Addon-Rechner-Fehlerbehandlung/` geprüft.

Lokales Tcl und synthetische Fehler sind kein Tcl-8.2- oder CCU-Laufzeitnachweis
und kein Nachweis einer ausnutzbaren Sicherheitslücke im tatsächlichen Betrieb.
