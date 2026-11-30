# Fokustest zur Bereinigung von HK-Skript 2

Vom Projektstamm ausführen:

```sh
python3 Tests/Skript2-Bereinigung/test_cleanup.py
```

Die fünf lokalen Quelltextprüfungen lesen ausschließlich die aktuelle Datei
`Skripte/HK-Skript 2.hsc`. Sie benötigen weder Git-HEAD noch externe Pakete.

- Nur die ungenutzte `AktorenListe` entfällt; `AktAktor`, `objAktor` und `objDP` bleiben.
- Der tatsächliche `if (!bGefunden)`-Block enthält dieselbe eindeutige
  Ressourcen-ID-Meldung für Log und DEBUG und weiterhin `continue`.
  Negative Quelltextmutationen mit alter Meldung, `quit` oder `break` werden abgelehnt.
- Gezielte Quelltextwachen sichern die festen Raumversätze, die auf H/HS
  beschränkten globalen Heizversätze und die S/V-Addition dieser Raumversätze.
- Beide S/V-Kommentare beschreiben feste Raumversätze. Der Berechnungsblock
  grenzt Heizkurve und globale Heizversätze ab, statt pauschal Versätze oder
  Vorheizzeiten auszuschließen.

Das ist kein HSC-Interpreter, kein unabhängiges Heizmodell und kein CCU-Laufzeittest.
Die Prüfung erfasst nicht das ganze Skript, den Header, sämtliche Kommentare,
die Protokollsicherung oder andere Funktionen. Die unveränderte Berechnung
außerhalb der gezielten Wachen muss zusätzlich am Änderungsdiff geprüft werden.
