# Schnellstart – den ersten Raum einrichten und testen

In diesem Beispiel soll der Gemeindesaal für eine Veranstaltung warm sein. Sie buchen den Saal in ChurchTools und prüfen anschließend an der Heizgruppe, ob die Heizung zum berechneten Zeitpunkt auf die Zieltemperatur schaltet.

Der Heizkalender unterstützt auch ChurchDesk, Google Kalender und Kalender im iCal-Format. Wenn Sie eine dieser Quellen verwenden, finden Sie die passenden Zugangsdaten und Hinweise zur Raumzuordnung unter [Kalender einrichten](kalender-einrichten.md).

## Wie aus einem Termin ein Heizvorgang wird

Skript 1 liest den Termin und die gebuchte Raumressource aus ChurchTools. Skript 2 berechnet anhand von Terminbeginn, Temperaturen und Raumparametern, wann das Vorheizen beginnen soll. Skript 3 setzt zum berechneten Zeitpunkt die Solltemperatur der Heizgruppe.

## 1. Den Gemeindesaal vorbereiten

- **CCU:** Lernen Sie die Thermostate an und fassen Sie die Geräte des Gemeindesaals in einer Heizgruppe zusammen. Prüfen Sie in der WebUI, ob Sie deren Solltemperatur ändern können. [CCU einrichten](ccu-einrichten.md)
- **ChurchTools:** Der Gemeindesaal muss als buchbare Ressource vorhanden sein. Halten Sie die Subdomain und den Login-Token eines Benutzers mit Leserechten für Kalender und Ressourcen bereit. [ChurchTools-Zugang vorbereiten](kalender-einrichten.md#churchtools)
- **Windows oder Linux:** Laden Sie das [passende Installationspaket](../heizkalender-installation/readme.md#systemvoraussetzungen) herunter und entpacken Sie es vollständig. Lassen Sie die Skripte neben dem Installer. Sie benötigen die Adresse der CCU und einen Administratorzugang. Geben Sie die Remote Homematic-Script API für den Installations-PC frei und erstellen Sie vor der Installation ein CCU-Backup. [CCU für die Installation vorbereiten](../heizkalender-installation/readme.md#vorbereiten-der-ccu)

Das Heizkalender-Addon ist für dieses Beispiel optional. Die nachfolgenden Prüfungen können Sie direkt in der WebUI durchführen.

## 2. Raum und Heizgruppe zuordnen

1. Starten Sie unter Windows den MFC- oder Qt-Installer und unter Linux das Qt-AppImage. Geben Sie die Verbindungsdaten ein und wählen Sie **Verbinden mit der CCU**.
2. Wählen Sie **ChurchTools** als Ressourcenquelle und geben Sie die Zugangsdaten ein. Klicken Sie auf **Ressourcen / Räume einlesen**.
3. Prüfen Sie unter **Kalenderzuordnung**, ob die ChurchTools-Ressource *Gemeindesaal* dem Heizkalender-Raum *Gemeindesaal* zugeordnet ist. Diese Zuordnung entscheidet, welcher Raum auf die Buchung reagiert.
4. Öffnen Sie unter **Räume** den Gemeindesaal. Wählen Sie den Modus **Heizen** und unter **Thermostat-Aktor/Kanal** die Heizgruppe des Saals. Legen Sie die Grundtemperatur für die unbelegte Zeit und die Zieltemperatur für Veranstaltungen fest, beispielsweise 15 °C und 20 °C.
5. Kontrollieren Sie die vom Installer angezeigten Änderungen und übernehmen Sie sie mit **OK**. Die weitere Steuerung übernimmt die CCU. [Installationsanleitung](../heizkalender-installation/readme.md)

## 3. Einen Termin buchen und die Schaltung prüfen

### Heiztest bei warmer Witterung

Die Außentemperaturgrenze entscheidet, **ob** geheizt wird. Die Heizkurve und die Raumparameter bestimmen, **wann** das Vorheizen beginnt.

Prüfen Sie vor der Buchung die Systemvariable `HK2-Aussentemperatur`. Maßgeblich ist der gleitende Mittelwert. Liegt er beispielsweise bei 21 °C und die Grenze bei 20 °C, erscheint der Termin zwar in der `HK1-Schaltliste`, Skript 2 erstellt aber keinen neuen Heizeintrag in der `HK2-Schaltliste`.

Für den Test können Sie `HK2-A.Temp.Grenze` in diesem Beispiel auf 22 °C erhöhen. **Die Änderung gilt für alle Räume.** Notieren Sie deshalb vor der Änderung den bisherigen Wert.

### Testtermin buchen und kontrollieren

Legen Sie in ChurchTools einen einzelnen Termin mit Beginn und Ende an und buchen Sie dafür die Ressource *Gemeindesaal*. Wählen Sie einen freien Zeitraum innerhalb des eingestellten Einlesezeitraums. Das Heizende ist für den Raum standardmäßig auf 30 Minuten vor Terminende eingestellt. Planen Sie den Testtermin daher beispielsweise für eine Stunde. Bei einem zu kurzen Termin kann die Heizphase ganz entfallen. Lassen Sie genügend Vorlauf für den nächsten Kalenderabruf und das Vorheizen. Im Standardablauf liest Skript 1 die ChurchTools-Termine alle 30 Minuten ein. Skript 2 und 3 laufen jeweils alle fünf Minuten.

| Wann prüfen? | Wo in der CCU-WebUI? | Was sollte zu sehen sein? |
| --- | --- | --- |
| Nach dem nächsten Kalenderabruf | Unter **Status und Bedienung → Systemvariable** bei `HK1-Schaltliste` | Ein Eintrag für den Gemeindesaal mit den Zeiten der Buchung. |
| Nach dem nächsten Lauf von Skript 2 | Bei `HK2-Schaltliste` | Der Eintrag für den Saal enthält den berechneten Schaltzeitpunkt. Bei Vorheizbedarf liegt er vor dem Terminbeginn. |
| Beim ersten Lauf von Skript 3 ab dem berechneten Heizbeginn | Unter **Status und Bedienung → Geräte** bei der Heizgruppe | Die **Solltemperatur** steht auf der eingestellten Zieltemperatur, im Beispiel 20 °C. Für diesen Test zählt die angezeigte Solltemperatur. Die Isttemperatur kann noch darunterliegen. |
| Beim ersten Lauf von Skript 3 nach dem berechneten Heizende | Bei derselben Heizgruppe | Nach dem einzelnen Testtermin steht die Solltemperatur wieder auf der Grundtemperatur, im Beispiel 15 °C. Lassen Sie die Solltemperatur während des Tests unverändert. |

**Absenkung sofort testen:** Sobald die Heizgruppe die Zieltemperatur anzeigt, können Sie den Testtermin in ChurchTools löschen. So sparen Sie sich die Wartezeit bis zum geplanten Heizende. Starten Sie danach in der CCU-WebUI unter **Status und Bedienung → Programme** die folgenden Programme der Reihe nach. Warten Sie jeweils, bis der vorherige Schritt abgeschlossen ist.

1. **Skript 1 (ChurchTools)** liest den Kalender erneut ein. Prüfen Sie, ob der gelöschte Termin aus der `HK1-Schaltliste` verschwunden ist.
2. **Skript 2** berechnet die `HK2-Schaltliste` neu. Damit entfällt die bisherige Heizanforderung für den Testtermin.
3. **Skript 3** führt die Schaltung aus. Sie können es ebenfalls manuell starten oder den nächsten regulären Lauf abwarten. Prüfen Sie anschließend die Solltemperatur der Heizgruppe. Ist der Testtermin die einzige Heizanforderung für den Saal, sollte sie wieder auf der Grundtemperatur stehen, im Beispiel 15 °C.

Fehlt der Termin schon in der ersten Liste, prüfen Sie zuerst die Ressourcenbuchung und die Kalenderzuordnung. Ist er vorhanden, gehen Sie bei der Fehlersuche von der ersten Tabellenzeile aus, deren erwartetes Ergebnis fehlt. [Probleme eingrenzen und melden](probleme_eingrenzen_und_melden.md)

## 4. Einstellungen festhalten

Stellen Sie eine für den Test geänderte Außentemperaturgrenze wieder auf den ursprünglichen Wert zurück. Halten Sie anschließend die Kalenderzuordnung, den Gruppenkanal und die Raumparameter mit Datum fest, etwa mit Bildschirmfotos der entsprechenden Dialoge. So können Sie bei der späteren [Auswertung der Messdaten](messdaten-auswertung.md) nachvollziehen, mit welchen Einstellungen der Raum beheizt wurde.
