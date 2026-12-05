# Frostschutz: manuelle Initialisierung

Vom Projektstamm ausführen:

```sh
python3 Tests/Frostschutz-Init/test_init.py
```

Die begrenzten Quelltext- und Metadatenprüfungen erfassen:

- Die sieben indexgleichen Listen mit 15 Einträgen. Die ersten 14 Werte sind als Konstanten aus Stand `383df62` hinterlegt, ohne Git-Abhängigkeit zur Testlaufzeit.
- Den neuen booleschen Schalter `HK2-Frostschutz-Aktiv` mit Vorgabe `0`, Beschriftung `Aus+Ein`, leerer Einheit und Archivierung.
- Den unveränderten gesamten Erzeugungsablauf des manuellen Init-Skripts 2+3 mittels Code-Digest, einschließlich Existenzschutz.
- Das separate Alarm-Init mit vier indexgleichen Namen und Beschreibungen: die drei bisherigen Systemalarme und anschließend `HK2-Alarm-Frostschutz`. Alle werden nativ mit `OT_ALARMDP`, binärer Bedingung, Systemalarmtyp und aktivierter Überwachung angelegt, ihre neuen Werte bleiben inaktiv.
- Ausschließlich im Neuanlagezweig erlaubte Objektänderungen. Ein ausführbarer Quellblock-Mock belegt, dass drei bereits aktive native Alarme unverändert bleiben, wenn nur der vierte Frostschutzalarm ergänzt wird.
- Datum, Änderungsverlauf und grundlegende Dateihygiene.

Das Alarm-Skript dient nur der manuellen Einrichtung, nicht einem regelmäßigen CCU-Lauf. Es erzeugt weder Programme noch Aktorbefehle und quittiert keine bestehenden Alarme.

Die Tests führen begrenzte Quelltextprüfungen und einen übersetzten HSC-Quellblock mit lokalen Mocks aus, ohne produktive CCU-Zugriffe. Sie belegen weder ReGa-Syntaxkompatibilität noch Alarmanzeige, Quittierung oder tatsächliches Heizverhalten auf der CCU. Es handelt sich nicht um einen ReGa- oder CCU-Laufzeittest.
