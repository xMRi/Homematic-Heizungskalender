# Beschriftungen der HK-Test-Diagnose

Vom Projektstamm ausführen:

```sh
python3 Tests/HK-Test-Diagnose/test_labels.py
python3 Tests/HK-Test-Diagnose/test_actors.py
python3 Tests/HK-Test-Diagnose/test_source_details.py
```

Die Tests lesen die echte Quelle `Skripte/HK-Test-Skript.hsc`. Enge Quelltextprüfungen binden die Beschriftungen an die bestehenden Ausgabeblöcke, Feldindizes und Zahlenkonvertierungen. Kleine Ausgabemocks prüfen Status 0 bis 3, Steuerungswerte `0`, `-1`, `-2`, `-3`, `21.5`, Außentemperatur `8.1`, Isttemperatur `18.4` und VorzeitAus `30`, `-30`, `0`.

Steuerungswerte werden unverändert ausgegeben und nicht als Sonderbefehle interpretiert. Für Status 2 und 3 sind sowohl „generell“ als auch „dauerhaft“ mit der jeweils richtigen Schaltrichtung zulässig. Rückmutationen im Speicher prüfen, dass die alten fehlerhaften Beschriftungen von den jeweiligen Quelltextprüfungen abgewiesen werden. Es werden keine Testdateien oder Fixtures erzeugt.

## Lesende Steuerobjekt-Diagnose

`test_actors.py` vergleicht den tatsächlichen Kanäle-/Steuerobjektblock vollständig mit dem eng geprüften Sollblock. Nur Kommentare und Formatierung außerhalb von Stringliteralen werden dabei ignoriert. Ein festes Python-Modell mit Objektmocks prüft anschließend die lesenden Abfragen: H mit IP/RT/TC/IT, S mit STATE, HS mit separat ausgegebener Temperaturquelle und allen nachfolgenden Schaltaktoren sowie V mit direkter Variablenabfrage ohne Datenpunktzugriff. Die HS-Temperaturquelle wird in diesem Diagnoseblock nicht als Objekt abgefragt. Fehlende Objekte und Datenpunkte sowie der unveränderte leere Parameter bei unbekanntem H-Heiztyp sind eingeschlossen. Alle State-Aufrufe des Skripts werden auf Argumentfreiheit geprüft. Rückmutationen müssen am Blockvergleich scheitern.

Das Modell führt keinen HSC-Code aus. Der Blockvergleich bindet das Modell an genau die geprüfte Struktur, weist aber keine Laufzeitkompatibilität nach. Eine Änderung dieser Struktur erfordert eine bewusste Prüfung und Anpassung des Tests. Die Mocks belegen weder echte Gerätewerte noch Funkzustände. Andere Skriptteile können weiterhin Systemvariablen lesend ausgeben.

`test_source_details.py` prüft die Entfernung der fünf ungenutzten AGFParam-Deklarationen, die korrigierten Kanal-/Listenkommentare und die Log-/Ressourcenbeschriftungen. Der vollständige bestehende Systemvariablen-Exportblock muss unverändert bleiben: Werte werden bewusst nicht maskiert oder zusätzlich gefiltert. Diese Prüfung bewertet nicht die Sicherheit einer Weitergabe der Diagnoseausgabe.

Dies ist weder ein HSC-Interpreter noch ein CCU-Laufzeittest. Weitere Diagnosefunktionen, ein grundlegender Skriptumbau und das Maskieren von Zugangsdaten gehören nicht zum Prüfumfang.
