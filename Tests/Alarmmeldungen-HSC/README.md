# Alarmmeldungen: HSC-Fokusprüfungen

Vom Projektstamm ausführen:

```sh
python3 Tests/Alarmmeldungen-HSC/test_alarmmeldungen.py
python3 Tests/Alarmmeldungen-HSC/test_debug.py
```

Die Tests extrahieren die produktiven Alarmblöcke und Fehlergrenzen. Sie
verwenden den vorhandenen begrenzten HSC-zu-Python-Mock, ergänzt um die
benötigten Stringmethoden, Exec-Referenzargumente und numerischen Konvertierungen.
Der Wetter-Abrufdurchlauf wird mit lokalen Antwortfolgen ausgeführt.
Keine Netzaufrufe, Shellbefehle, Dateizugriffe auf die CCU oder Aktorbefehle.

Abgedeckt sind die vier Protokollfehler und deren ursprüngliche Abbrüche,
erfolgreiche Protokollschritte und leere Historie, erster/letzter erfolgreicher
Wetterversuch sowie ausgeschöpfte Fehler- und Leerwert-Retries. ChurchTools
wird nur an der bestehenden engen Präfix-/Leerantwortgrenze geprüft,
nicht durch einen neuen JSON-Parser oder vollständige Terminberechnung.
Eine ungültige Antwort mit `meta.count:0` läuft wie bisher durch den
Leerantwortzweig, kann die leere Liste veröffentlichen und alarmiert nicht.
Auch eine gültige leere `data`-Antwort alarmiert nicht. Der Alarm steht
ausschließlich nach Log und DEBUG im bestehenden Fehlerzweig, vor dessen
Abbruch. Die Präfixbedingung wird nur einmal geprüft. Reihenfolge und
identischer Fehlertext werden im Quelltext und im Mock belegt. Die bewusst
enge Fehlergrenze ändert das bestehende Veröffentlichungsverhalten nicht.

Fehlende/falsch typisierte Alarmvariablen blockieren den ursprünglichen Ablauf
nicht. Ein identischer bereits aktiver Alarm bleibt schreibfrei. Neuer Text
ersetzt DPInfo ohne FALSE-Zwischenzustand; Erfolge quittieren nicht automatisch.
Nach manueller Quittierung kann ein fortbestehender Fehler erneut aktivieren.
Die Bereiche verwenden getrennte Variablen und verdecken einander nicht.
Die manuelle Einrichtung legt nur die drei produktiven Alarmvariablen als
native `OT_ALARMDP`-Objekte inaktiv an. Geprüft wird die Reihenfolge
Neuanlage, Name, `AlSetBinaryCondition()` und Aufnahme in die Systemvariablenliste,
anschließend Systemalarmtyp und Aktivierung der Alarmüberwachung mit `AlArm(true)`.
`State(false)` hält den neuen Alarmwert inaktiv. Vorhandene Objekte, Texte
und aktive Alarme bleiben vollständig erhalten, auch bei falschem bestehenden Typ.

Feste Prüfsummen des bisherigen Programmtexts sichern alle übrigen Befehle,
Gates und Berechnungen ab, ohne lokale Sicherungsdateien vorauszusetzen.
Das ist ein Quelltext- und Mocknachweis, kein ReGa-Syntax-, CCU-Laufzeit-,
Alarm-WebUI- oder Funknachweis. Andere Kalenderquellen, Addon und allgemeine
Heizungsmodelle sind nicht Gegenstand dieses Testmoduls.

Das zusätzliche Debug-Modul führt den echten Quelltext unter
`Tools/Debug+Test/Test-Alarmmeldungen.hsc` im Mock aus. Das kurze Skript setzt
die drei Alarmvariablen für Protokollsicherung, Wetter und HK4-Frostschutz
mit den exakten Beispieltexten auf TRUE. Die vorherige manuelle Einrichtung
ist Voraussetzung; das Präfix kann direkt im Skript eingestellt werden.
Es gibt bewusst keine Schutzprüfungen, Moduslogik oder Rücksetzung.
Der Test prüft die sechs gezielten Schreibzugriffe und die Aktualisierung,
keine Aktor- oder Dateisteuerung. Eine CCU-Ausführung erfolgt durch den Mock nicht.
