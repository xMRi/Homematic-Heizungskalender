# Gemeinsam genutzte Schaltaktoren

Vom Projektstamm ausführen:

```sh
python3 Tests/Skript3-Gemeinsame-Aktoren/test_gemeinsame_aktoren.py
python3 Tests/Skript3-Schalterfolg/test_schalterfolg.py
```

Die Tests übersetzen produktive Normal-, Nacht- und Auffangblöcke mit einer
lokal erweiterten Variante des vorhandenen HSC-Mocks. Eine vorberechnete
Bedarfstabelle und deren Einrichtung werden nicht mehr benötigt.
Sie prüfen beide Terminreihenfolgen, das letzte Terminende, kanalweise
Ausschaltung, echte Kanal-IDs für Aliase und getrennte Gerätekanäle,
HS-Sensorausschluss, leere Aktorfelder, Zeitgrenzen, ungültige Intervalle,
Dauerzustände, live geänderte Raumzustände und unverändertes H/V-Verhalten.
Fehlende Aktoren und Datenpunkte verhindern keine anderen Einzelbefehle.
Ein fester Quellblock-Prüfwert schützt die unveränderten Sonderbefehle,
ohne eine lokale Sicherungsdatei vorauszusetzen.

Zeitbedarf stammt aus der Schaltliste, nicht allein aus Status 1. Nur aktive
normale Intervalle über 300 Sekunden schützen. Das entspricht dem bestehenden
EIN-Block und dessen Auffangprüfung: Ein bereits eingeschalteter, nachträglich
auf höchstens 300 Sekunden verkürzter Termin wird nicht länger in der
EIN-Bedarfsliste geführt und durch die Auffangprüfung beendet. Ein eigener
Test belegt dieses Verhalten auch für Status 1.

Fremde Raumzustände werden beim Ausschalten live gelesen. Dauer-Ein schützt,
Dauer-Aus schützt nicht. Die eigene endende Phase schützt nicht durch das
bestehende AUS-Toleranzfenster vor sich selbst. Nur fremd benötigte Kanäle
bleiben an, der auslaufende Raum wird unabhängig davon Aus.

Eine normale fremde Phase schützt nur bis einschließlich 160 Sekunden vor
ihrem Ende. Sobald ihr eigenes vorgezogenes AUS-Fenster geöffnet ist,
zählt sie nicht mehr als schützender Bedarf. So können sich gleichzeitig
oder kurz nacheinander endende Räume nicht gegenseitig auf Aus setzen,
ohne den gemeinsamen Kanal auszuschalten. Ein weiterer später endender
Termin desselben Raums schützt weiterhin. Mehrlauf-Tests prüfen beide
Reihenfolgen und den Folgelauf außerhalb der AUS-Fenster, einschließlich
des tatsächlichen Relaiszustands. Neu startende Räume mit Status 0 schützen
weiterhin unabhängig von der Eintragsreihenfolge.

Vor jedem einzelnen AUS wird direkt nach einem anderen benötigenden Raum
mit derselben Kanal-ID gesucht. Die Kandidatenschleife enthält konfigurierte
Raumnamen für Dauer-Ein ohne Termin und vollständige Schaltlisteneinträge
für normale aktive Phasen, auch bei inzwischen fehlender Raumzuordnung.
Beim ersten passenden Schaltkanal endet die Suche. Es gibt keinen Snapshot,
keine zusätzliche Einrichtung und keine neue Konfiguration. Die wiederholte
direkte Suche ist für die wenigen örtlichen Räume bewusst akzeptiert.

Die Kandidatenliste wird einmal aus den unveränderten Eingangslisten aufgebaut.
Sie enthält keine gespeicherten Raumzustände oder Bedarfsentscheidungen.
Der Mock führt auch diese produktive Initialisierung aus.

Dies sind lokale Quellblock-Mocks, keine ReGa-Syntaxprüfung, Funkbestätigung
oder CCU-Laufzeittests. Sie ersetzen keinen kontrollierten Anlagenversuch.
