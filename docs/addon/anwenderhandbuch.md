# Heizkalender Addon: Anwenderhandbuch

## Überblick

Das Heizkalender Addon stellt eine Weboberfläche auf der CCU bereit, über die der laufende Betrieb des Heizkalenders beobachtet werden kann. Die Oberfläche ist über den Browser erreichbar und erfordert keine zusätzliche Software.

Die Oberfläche ist grundlegend responsiv gestaltet (Navigation bricht um, Tabellen scrollen horizontal). Eine vollständige Optimierung für Mobilgeräte ist jedoch nicht möglich, da die Tabellen mit ihren vielen Spalten auch auf kleinen Displays eine gewisse Mindestbreite benötigen.

Die Startseite des Addons ist über die CCU-Weboberfläche unter **Einstellungen > Zusatzsoftware > Heizkalender > Einstellungen** erreichbar, oder direkt unter:

```link
http://<IP-der-CCU>/addons/heizkalender/
```

---

## Voraussetzungen

- HomeMatic CCU3 oder RaspberryMatic
- Heizkalender-Skripte (Skript 1 und Skript 2) eingerichtet und aktiv
- Für HK-Log und Heizkurvenkontrolle: USB-Stick an der CCU angeschlossen, auf dem die Logdateien gespeichert werden (`HK-SystemProtokoll sichern.hsc` muss als Programm eingerichtet sein)

---

## Installation

Das Addon wird über die CCU-Weboberfläche installiert:

1. Unter **Einstellungen > Zusatzsoftware** auf **Installieren** klicken.
2. Die Datei `heizkalender-addon.tar.gz` auswählen und hochladen.
3. Die CCU startet nach der Installation neu.

Nach dem Neustart erscheint der Heizkalender in der Liste der installierten Zusatzsoftware.

### HK-Addon-Prefix

Bei einer Heizkalender-Installation mit einem vorangestellten Namenspräfix lässt sich festlegen, welche Installation das Addon anzeigen soll. Dazu wird eine optionale Systemvariable manuell in der CCU-Weboberfläche angelegt:

1. Unter **Einstellungen > Systemvariablen** eine neue Variable mit dem Namen **`HK-Addon-Prefix`** anlegen.
2. Als Typ **Zeichenkette** wählen.
3. Als Wert genau den Präfix eintragen, der im Installer beziehungsweise in den Heizkalender-Skripten verwendet wird. Ein gewünschtes Trennzeichen gehört zum Wert; das Addon fügt keines hinzu.
4. Die Addon-Seite erneut aufrufen.

Mit dem Wert `Haus2-` liest das Addon beispielsweise `Haus2-HK2-Kurve` und `Haus2-HKG-Raum-Saal`. Raumübersicht, Heizkurvenkontrolle, Rechner, Grundeinstellungen und Systemvariablen verwenden diese Auswahl. Die Raumübersicht, Heizkurvenkontrolle und der Rechner zeigen Raumbezeichnungen ohne Installationspräfix und ohne `HKG-Raum-`; Zuordnungen behalten intern die vollständigen Variablennamen. Die Systemvariablen-Seite zeigt weiterhin die tatsächlichen CCU-Variablennamen.

**Die Variable `HK-Addon-Prefix` selbst bleibt immer ohne Präfix.** Sie gilt für das gesamte Addon und alle Nutzer. Bei mehreren Heizkalender-Installationen auf derselben CCU wird jeweils die ausgewählte Installation angezeigt, nicht eine gemeinsame Übersicht. Fehlt die Variable oder ist ihr Wert leer, verwendet das Addon wie bisher die Installation ohne Präfix. Ein gesetzter, nicht vorhandener Präfix führt nicht zum Ausweichen auf eine andere Installation.

Der Windows-Installer und die Initialisierungsskripte legen diese Variable nicht an und ändern sie nicht. Das Addon liest sie nur; die Auswahl verändert keine Heizparameter und keine Aktorzustände.

Die Heizkurvenkontrolle berücksichtigt den Präfix auch bei der Protokollquelle. Die Logdateinamen bleiben unverändert (`HK-Log_*.log`). Die allgemeinen Seiten **HK-Log**, **Syslog** und der Logdatei-Download bleiben installationsübergreifend; sie zeigen beziehungsweise liefern die vorhandenen gemeinsamen Protokolle.

---

## Raumübersicht

**Erreichbar unter:** `/addons/heizkalender/index.cgi`

Die Raumübersicht zeigt für jeden konfigurierten Raum den aktuellen Heizstatus, die verfügbaren Sensorwerte und die von Skript 2 berechneten Heiz- und Schaltvorgänge. Sie ist keine Übersicht aller Kalenderbuchungen.

![Raumübersicht mit Heizstatus, Raumwerten und Terminen](images/raumuebersicht.png "Heizkalender: Raumübersicht")

| Spalte | Bedeutung |
| ------ | --------- |
| Status | `Ein`, `Aus`, `Dauer-Ein` oder `Dauer-Aus` entsprechend dem Schaltzustand |
| Raum | Name des Raums (aus der Raum-Systemvariablen `HKG-Raum-*`) |
| Modus | Heizmodus: Heizen, Schalten oder Heizen+Schalten |
| Ist-Temp. | Aktuelle Raumtemperatur (wenn eine Temperaturquelle zugeordnet ist) |
| Luftfeuchte | Aktuelle Luftfeuchtigkeit (wenn der Sensor diesen Wert liefert) |
| Vorlauf | Zeit zwischen berechnetem Heiz-/Schaltbeginn und ursprünglichem Terminbeginn in Minuten |
| Heizen ab | Berechneter Heiz-/Schaltbeginn aus `HK2-Schaltliste` |
| Termin | Ursprünglicher Beginn und Ende der Termine aus `HK2-Schaltliste`, chronologisch nach Beginn; bei mehreren Terminen standardmäßig aufgeklappt |
| Wohlfühltemperatur | Zieltemperatur für den Raum |

Die Spalten **Vorlauf** und **Heizen ab** beziehen sich auf denselben ersten chronologischen Eintrag wie die Spalte **Termin**. Der Vorlauf wird auf ganze Minuten abgeschnitten; bei 0 Minuten bleibt das Feld wie bisher leer. Die Spalten sind nicht vom Vorhandensein der optionalen Systemvariable `HK2-Schaltzeiten` abhängig. Ohne Eintrag in `HK2-Schaltliste` bleiben die Termin- und Heizzeitfelder leer; der Raum und seine verfügbaren Status- und Sensorwerte bleiben sichtbar. Das gilt auch bei fehlender oder leerer Schaltliste. Es gibt keinen Rückgriff auf `HK1-Schaltliste`.

**Statusermittlung:** Der Status wird direkt aus Feld 0 der jeweiligen `HKG-Raum-*`-Systemvariablen gelesen (0 = `Aus`, 1 = `Ein`, 2 = `Dauer-Aus`, 3 = `Dauer-Ein`). `Ein` und `Dauer-Ein` werden aktiv hervorgehoben. Andere Statuswerte erscheinen als `Unbekannt`. Die Spalte „Termin“ zeigt die ursprünglichen Terminzeiten aus `HK2-Schaltliste`, nicht die vorgezogenen Heizzeiten. Ist-Temperatur und Luftfeuchte stammen weiterhin aus den zugeordneten Sensoren, nicht aus den gespeicherten Berechnungswerten der Schaltliste.

Oberhalb der Raumtabelle steht, falls vorhanden, eine eigene Zeile mit der Außentemperatur und dem gleitenden Mittelwert für die Vorheizzeitberechnung. Der erklärende Hinweis zu den Spalten **Vorlauf** und **Heizen ab** bleibt als getrennte Zeile unterhalb der Tabelle erhalten.

Zusätzlich zeigt die Seite den Zeitpunkt des letzten erfolgreichen Wetterabrufs aus der optionalen Zeichenketten-Systemvariable `HK2-Aussentemperatur-Abrufzeit`. Liegt dieser mehr als drei Stunden zurück, erscheint eine Warnung. Fehlende, leere oder ungültige Abrufzeiten lassen keine Aussage zur Aktualität zu; ein Zeitpunkt in der Zukunft ist ebenfalls ungültig. Die Anzeige ist rein informativ und schaltet die Heizung nicht ab. Der Zeitpunkt bezeichnet den Abruf, nicht das Alter der zugrunde liegenden Wetterprognose.

Die Variable wird über das manuell ausgeführte `HK-Init-Skript 2+3.hsc` oder direkt in der CCU-WebUI angelegt, nicht durch den Windows-Installer. Name: `HK2-Aussentemperatur-Abrufzeit`, Typ: **Zeichenkette**, Inhalt zunächst leer. Das aktualisierte Open-Meteo-Skript schreibt anschließend einen lesbaren lokalen Datum-/Zeittext im Format `JJJJ-MM-TT HH:MM:SS` hinein; die Seite stellt ihn als Datum und Uhrzeit dar und berechnet daraus das Alter. Numerische Unixsekunden werden nicht unterstützt. Ohne diese Variable bleiben die bisherigen Temperatur- und Raumdaten verfügbar. Bei einer anderen Temperaturquelle gilt die Wetterabrufzeit nicht automatisch als deren Messzeitpunkt. Einrichtung, Zeitzone und Bedeutung sind im [eigenen Variablenabschnitt](../skripte/readme.md#hk2-aussentemperatur-abrufzeit) beschrieben.

**Mehrere Termine pro Raum:** Alle für den Raum in `HK2-Schaltliste` vorhandenen Termine werden nach Beginn aufsteigend angezeigt. Bei mehreren Terminen ist die Liste beim Laden der Seite aufgeklappt. Ein Klick auf den ersten Eintrag klappt die weiteren Termine dieses Raums zu oder wieder auf. Bereits abgelaufene Termine bleiben sichtbar, solange sie noch in der Schaltliste enthalten sind. Termine, die Skript 2 nicht in diese Liste übernimmt, etwa bei erreichter Außentemperaturgrenze, erscheinen nicht in der Raumübersicht.

Im Spaltenkopf **Termin** steuert die Checkbox **Alle aufklappen** alle Terminlisten gemeinsam. Sie ist beim Laden angehakt. Entfernen des Häkchens klappt die Listen zu, Setzen des Häkchens öffnet sie wieder. Die Änderung wirkt mit JavaScript sofort, ohne zusätzlichen „Anzeigen“-Button oder erneuten Seitenabruf. Werden einzelne Listen von Hand umgeschaltet, zeigt die Checkbox bei teils offenen und teils geschlossenen Listen einen Mischzustand; der nächste Klick öffnet alle Listen. Ohne JavaScript bleiben alle Listen zunächst geöffnet und einzeln bedienbar; nur die Checkbox bleibt verborgen, die Spaltenüberschrift bleibt lesbar. Nach einem erneuten Seitenabruf sind die Listen wieder geöffnet.

**Raum-Gruppen:** Ein Raum kann über `HK2-HKG-Liste` als Teil einer Gruppe konfiguriert sein, d.h. er wird bei der Buchung anderer Ressourcen mitgeheizt. Skript 2 löst diese Gruppen auf und fasst für denselben Raum Einträge mit gleichen ursprünglichen Terminzeiten und gleichem Steuerungswert zusammen. Das Addon verwendet die bereits raumbezogenen Einträge aus `HK2-Schaltliste`. So erscheint ein gemeinsamer Termin beispielsweise für Foyer und WCs nicht doppelt, wenn beide Säle diese Räume zuschalten. Die beiden Säle behalten jeweils ihre eigene Raumzeile.

**Hinweis:** Die Seite zeigt ausschließlich Heizdaten. Der ursprüngliche Terminname aus dem Kalender ist in der Schaltliste nicht enthalten.

---

## Alarmmeldungen

Ab Addon 0.13.0 erscheint direkt unter dem Menü je gesetzter Alarmvariable des
ausgewählten Heizkalenders eine eigene kompakte gelbe Box mit braunem Rand,
mit kleinen runden Ecken. Oben stehen Dreiecksymbol und Alarmtitel, etwa „Alarm
Protokollsicherung“, darunter die Meldung. Eine zusätzliche Überschrift
„Warnung“ entfällt. Lange Texte dürfen umbrechen. Ohne gesetzte Alarme
werden keine Warnboxen angezeigt.
Normale Logikvariablen und Geräte-Servicemeldungen werden nicht übernommen.

![Raumübersicht mit zwei getrennten Beispiel-Alarmmeldungen](images/raumuebersicht-alarm.png "Heizkalender: Alarmmeldungen in der Raumübersicht")

Die drei vorgesehenen Bereiche sind
[Protokollsicherung](../heizkalender/entwickler.md#hk-alarm-protokollsicherung),
[Open-Meteo](../heizkalender/entwickler.md#hk-alarm-aussentemperatur), [Temperaturabfrage](../heizkalender/entwickler.md#hk-alarm-temperaturabfrage) und
[Termineinlesen](../heizkalender/entwickler.md#hk-alarm-termineinlesen). Die Alarm-Variablen
müssen manuell oder durch die Heizkalender-Installation eingerichtet werden; die Anzeige / das Addon selbst legt keine an.

Der Warnblock ist lesend. Er quittiert und löscht keine Meldungen. Ein gesetzter
Alarm kann auch nach einem später erfolgreichen Skriptlauf sichtbar bleiben;
er ist kein Beweis eines weiterhin bestehenden Fehlers. Die Anzeige wird beim
Seitenaufruf aktualisiert, nicht automatisch auf einer offen gelassenen Seite.
Es gibt keinen E-Mail- oder Push-Versand durch diese Anzeige.

Bestehende Seitenhinweise behalten ihre bisherige Farbgebung und Darstellung
mit einer linken Markierung, ohne vollständige Umrandung und mit kleinen runden Ecken.
Hinzu kommt das SVG-(i)-Symbol. Schlägt die technische Alarmabfrage fehl, erscheint ein solcher
Hinweis statt einer vermeintlich leeren Alarmliste. Die Fehlerdetails werden
nicht als Rohdaten ausgegeben.

Für Einträge in `HK4-Frostschutz` zeigt die Raumübersicht ein Warnsymbol vor
dem Kalendertermin. Symbol und Termintext erscheinen dunkel-orange wie die
Alarmwarnung; die zusätzliche Textzeile entfällt. Ohne Kalendertermin bleibt
das Warnsymbol sichtbar. Die Anforderung besitzt keine feste Endzeit und ist kein Nachweis
eines bereits eingeschalteten Aktors. Raumstatus und tatsächliche
Aktorausführung bleiben davon zu unterscheiden.

![Raumübersicht beim HK4-Test vom 05.12.2026: UG-Raum 1 mit Warnsymbol vor dem Termin und korrekt dargestelltem Frostschutzalarm](images/raumuebersicht-frostschutz.png)

Die Aufnahme vom 05.12.2026 zeigt einen kontrollierten Test mit intern
simulierten 2,4 °C für UG-Raum 1. Die Isttemperatur von 16,5 °C ist der echte
Sensorwert, die 2,4 °C im Alarm sind keine echte Frostmessung. Das Warnsymbol
kennzeichnet die Anforderung; Status Ein allein bestätigt keine Wärmeversorgung.

Der native Alarm `HK-Alarm-Frostschutz` erscheint in der bestehenden
Alarmanzeige als **Alarm Frostschutz**. In der Systemvariablenansicht sind
alle vier Variablen für Skript 4 mit eigenen Info-Links enthalten:
[HK4-Frostschutz](../heizkalender/entwickler.md#hk4-frostschutz),
[HK-Alarm-Frostschutz](../heizkalender/entwickler.md#hk-alarm-frostschutz),
[HK4-Log](../heizkalender/entwickler.md#hk4-log) und
[HK4-Logging](../heizkalender/entwickler.md#hk4-logging).
Sie werden durch das eigene Skript-4-Init manuell angelegt.
Die älteren Bildschirmfotos zeigen noch den bisherigen Alarmnamen
`HK4-Alarm-Frostschutz`. Bei der Umstellung auf den aktuellen Stand den
vorhandenen Alarm nach der [Umstellungsanleitung](../heizkalender/entwickler.md#umstellung-von-den-bisherigen-schutzstunden)
umbenennen, nicht löschen.

Die Anzeige ist lesend: Sie aktiviert kein Programm, schaltet keine Heizung
und quittiert keinen Alarm. Eine leere Anforderungsliste bedeutet nicht
zwingend, dass das CCU-Programm deaktiviert ist. Das Abschaltverfahren ist
unter [HK4-Frostschutz](../heizkalender/entwickler.md#aktivieren-und-beenden)
beschrieben. Im HK-Log kann die Quelle **Skript 4** separat gefiltert werden.

### Manuelle Anzeigeprüfung

Voraussetzung ist die gemeinsam übernommene Addon-Version 0.13.0 einschließlich
beider neuer Tcl-Dateien. Das Skript
`Tools/Debug+Test/Test-Alarmmeldungen.hsc` wird manuell auf der CCU ausgeführt:

Das bewusst kurze Skript setzt die beiden vorhandenen echten Variablen
`HK-Alarm-Protokollsicherung` und `HK-Alarm-Aussentemperatur` mit Beispieltexten
auf TRUE. Der Protokolltext nennt `HK-Log_2026-11-30.log` als exemplarische
Datei; diese Datei wird nicht angelegt oder verändert. Danach die Addon-Seite
neu laden und die zwei getrennten Boxen prüfen.

Die Alarm-Initialisierung muss bereits ausgeführt sein. `vrp` bei Bedarf
passend zur Installation setzen. Das Skript prüft weder Existenz, Typ noch
vorhandene Alarme und überschreibt die Beschreibungstexte dieser zwei Variablen.
Es gibt keine Variablenanlage, Schutzprüfungen oder Rücksetz-Moduslogik.
Heizungssteuerung, Wetterwerte und Protokolldateien bleiben unberührt.
Das Skript ist nur zur manuellen Anzeigeprüfung vorgesehen, nicht als
regelmäßig laufendes CCU-Programm.

## Heizkurvenkontrolle

**Erreichbar unter:** `/addons/heizkalender/hkkurve.cgi`

Die Heizkurvenkontrolle wertet die aufgezeichneten Heizereignisse aus dem USB-Stick-Archiv aus und zeigt, wie gut die Heizung die gewünschte Temperatur zum Terminbeginn erreicht hat.

![Heizkurvenkontrolle mit gefilterten Heizereignissen](images/heizkurvenkontrolle.png "Heizkalender: Heizkurvenkontrolle")

> [!NOTE]
> **Voraussetzung:** USB-Stick mit HK-Log-Dateien (siehe [HK-Log](#hk-log)).
> Da `HK-SystemProtokoll sichern.hsc` alle 29 Minuten läuft, kann die Anzeige bis zu 29 Minuten hinter dem aktuellen Geschehen zurückliegen.

**Filter:**

| Filter | Bedeutung |
| ------ | --------- |
| Zeitraum | Heute (Standard), Gestern, letzte 7 Tage, letzte 30 Tage oder letzte 90 Tage |
| Raum | Alle Räume oder ein bestimmter Raum (inkl. Gruppenräume) |
| Ereignis | Alle Ereignisse (Standard) oder ein bestimmter Typ |
| Raumtemperatur anzeigen | Checkbox direkt nach dem Ereignisfilter, standardmäßig ausgeschaltet. Blendet vorhandene zusätzliche Raumtemperatur-Zeilen ein. |

Nach Auswahl der Filter auf **Anzeigen** klicken. Die Seite lädt erst dann Daten.

Die Checkbox wirkt zusätzlich zu Zeitraum, Raum und Ereignis. Ohne Häkchen bleiben Zeilen mit dem Ereignisnamen `Raumtemperatur` auch bei „Alle Ereignisse“ ausgeblendet. Mit Häkchen werden sie einbezogen, sofern die anderen Filter passen. Die Option verändert nur die Anzeige und erzeugt keine Messwerte oder Protokolleinträge.

**Ereignistypen:**

Die Tabelle zeigt die Ereignisse Heizbeginn, Terminbeginn, Zieltemperatur, Terminende, Heizende und Fehler. Falls die Logdateien zusätzliche Ereignisse vom Typ `Raumtemperatur` enthalten, können diese über die Checkbox eingeblendet werden. Die Zeilen haben einen alternierenden Hintergrund (grau/weiß).

Die Spalte **Δ min** gibt an, wie viele Minuten vor (negativ) oder nach (positiv) dem Terminbeginn das Ereignis eingetreten ist.

**Einfärbung der Zieltemperatur-Ereignisse:**

Zeilen vom Typ *Zieltemperatur* werden anhand der Vorlaufzeit (Δ min) farblich bewertet:

| Farbe | Bewertung | Δ min (Standard) | Bedeutung |
| ----- | --------- | ----------------- | --------- |
| Grün | Perfekt | −20…+5 min | Zieltemperatur rechtzeitig erreicht |
| Gelb | Akzeptabel | −45…−20 oder +5…+15 min | Etwas zu früh oder zu spät |
| Rot | Kritisch | < −45 oder > +15 min | Deutlich zu früh (Energieverschwendung) oder zu spät |

Die Schwellwerte lassen sich über die optionale Systemvariable `HK2-HKK-Zieltemperatur` anpassen. Format: vier Semikolon-getrennte Werte `Kritisch-vor;Perfekt-von;Perfekt-bis;Kritisch-nach`, z.B. `-90;-60;-30;-15`. Ohne die Variable gelten die oben gezeigten Standardwerte.

**Beispiel mit angepassten Schwellwerten** (`-90;-60;-30;-15`):

| Farbe | Bewertung | Δ min | Bedeutung |
| ----- | --------- | ----- | --------- |
| Grün | Perfekt | −60…−30 min | Zieltemperatur 60 bis 30 min vor Termin erreicht |
| Gelb | Akzeptabel | −90…−60 oder −30…−15 min | Bis 30 min zu früh oder bis 15 min vor Termin |
| Rot | Kritisch | < −90 oder > −15 min | Alles andere |

**Indikatoren in der Spalte „Ist-Temp.":**

In den Zeilen *Terminbeginn* und *Terminende* erscheint neben der Temperatur ein farbiges Symbol:

| Symbol | Farbe | Bedeutung |
| ------ | ----- | --------- |
| ▲ | Grün | Ist-Temperatur hat die Zieltemperatur erreicht |
| ▼ | Rot | Ist-Temperatur lag noch unter der Zieltemperatur |

---

## Vorheizzeit-Rechner

**Erreichbar unter:** `/addons/heizkalender/hkrechner.cgi`

Der Vorheizzeit-Rechner simuliert die Vorheizzeit-Berechnung aus HK-Skript 2 für einen frei konfigurierbaren Simulationsraum. Er erlaubt es, Parameteränderungen zu testen, ohne auf einen echten Schaltvorgang warten zu müssen.

![Vorheizzeit-Rechner mit Eingabefeldern und Diagrammen](images/hkrechner.png "Heizkalender: Vorheizzeit-Rechner")

Die Vorbelegung der Felder stammt direkt aus den Systemvariablen der CCU (`HK2-Kurve`, `HK2-Kurvenversatz`, `HK2-Grundtemperatur`, `HK2-Aussentemperatur`, `HK2-A.Temp.Grenze`) sowie aus der ersten Raumvariable der CCU. Alle Eingaben werden live im Browser ausgewertet; ein Seiten-Reload ist nicht nötig.

**Eingabefelder:**

| Feld | Bedeutung | Bereich |
| :--- | :--- | :--- |
| Außentemperatur | Aktuelle oder hypothetische Außentemperatur | -40 bis 40 °C |
| Grundtemperatur | Globale Grundtemperatur aus `HK2-Grundtemperatur`; wird als Fallback für Räume ohne raumindividuelle Abweichung verwendet | 5 bis 30 °C |
| Außentemp.-Grenze | Außentemperatur-Grenze aus `HK2-A.Temp.Grenze`; ab diesem Wert heizt das Skript nicht; wird im Heizkurven-Verlauf als rote gestrichelte Linie angezeigt | -40 bis 40 °C |
| Vorzeitiger Heizbeginn (Global) | Wert aus `HK2-Kurvenversatz`; wird zur raumspezifischen Vorheizzeit *addiert* (nicht überschrieben) | 0 bis 960 min |
| Individuelle Eigenschaften des Raumes laden | Dropdown zum Übernehmen der Werte aus einer Raumvariable der CCU. Es erscheinen nur Räume mit Modus H oder HS. | |
| Ist-Temperatur | Aktuelle Raumtemperatur; wird beim Raumwechsel automatisch aus der Temperaturquelle des gewählten Raums übernommen (bei HS auch aus einer CCU-Systemvariable vom Typ Zahl) (Fallback: 18 °C) | -40 bis 40 °C |
| Wohlfühltemperatur | Gewünschte Raumtemperatur zum Terminbeginn | 5 bis 40 °C |
| Abw. Grundtemperatur | Raumindividuelle Grundtemperatur; wird mit der globalen Grundtemperatur aus `HK2-Grundtemperatur` vorbelegt, sofern keine raumindividuelle Abweichung definiert ist | 5 bis 30 °C |
| Vorzeitiger Heizbeginn (Raum) | Fixer raumspezifischer Offset; entspricht Feld 4 der Raumvariable | 0 bis 960 min |
| Faktor Heizkurve | Raumspezifischer Multiplikator auf den kurvenabhängigen Anteil (`faktor1HK2Kurve`) | 0,20 bis 5,0 |
| Mindest-Vorlauf | Untergrenze der Gesamtvorheizzeit; verhindert vollständiges Wegrechnen durch den Heizbedarf-Faktor | 1 bis 480 min |
| HK2-Kurve | Acht semikolongetrennte Stützwerte der Heizkurve (Minuten je AT-Stufe) | 8 Zahlen ≥ 0 |

**Ergebnisanzeige:**

Die Ergebnistabelle schlüsselt alle Zwischenwerte auf. Jede Zeile zeigt den Beschreibungstext gefolgt vom Formelzeichen aus der Legende. Wenn die Mindest-Vorlaufzeit greift, wird die Ergebniszeile rot hervorgehoben.

Erreicht oder überschreitet die Außentemperatur die eingetragene Außentemperaturgrenze, beträgt die effektive Vorheizzeit 0 Minuten, auch im Raumvergleich. Der Raumvergleich zeigt dann einen Abschalthinweis statt Heizzeiten. Im Temperaturverlauf erscheint bei 0 Minuten ein Hinweis statt einer Aufheizkurve. Ist das Grenzfeld leer, wird diese Abschaltung nicht angewendet.

**Berechnungsformeln:**

$$
\text{VLZ}_{\text{roh}} = (V + V_{\text{global}} + f_1 \cdot \text{HK2}(T_{\text{at}})) \cdot f_2(T_{\text{ist}})
$$

$$
\text{VLZ}_{\text{eff}} = \max(\text{VLZ}_{\text{roh}}, T_{\text{Mindest}})
$$

$$
\text{HK2}(T_{\text{at}}) = k_i + \frac{k_{i+1}-k_i}{a_{i+1}-a_i}\cdot(T_{\text{at}}-a_i)
$$

Dabei sind $a_i$ die Außentemperatur-Stützpunkte und $k_i$ die zugehörigen Werte aus `HK2-Kurve`.

Vier Grunddiagramme und ein optionaler Raumvergleich veranschaulichen die Berechnung:

- **Heizbedarf-Kurve:** Zeigt das Zwei-Geraden-Modell des Heizbedarf-Faktors *f*₂ in Abhängigkeit von der Ist-Temperatur zwischen Grundtemperatur und Wohlfühltemperatur. Ein roter Marker zeigt den aktuellen IST-Wert mit dem berechneten *f*₂.
- **Zeitanteile:** Drei Balkenzeilen: oben Rohwerte vor der Raumtemperatur-Anpassung, in der Mitte die damit skalierten Anteile und unten die effektive Gesamtvorheizzeit einschließlich Mindestvorlauf. Die Rohwerte sind blau und orange, die skalierten Anteile heller, die effektive Gesamtzeit grün. Es gibt hier keinen gestrichelten Reduktionsbereich und keine rote Mindestlinie.
- **Temperaturverlauf:** Zeigt den modellierten Temperaturanstieg vom Start bis zur Wohlfühltemperatur über die berechnete Vorheizzeit. Eingezeichnet sind Grundtemperatur (blaugrau), Wohlfühltemperatur (grau gestrichelt) und die aktuelle Ist-Temperatur als roter Punkt auf der Kurve.
- **Heizkurven-Verlauf:** Zeigt die interpolierte HK2-Kurve über den gesamten Außentemperaturbereich sowie die mit *f*₁ und *f*₂ skalierten Zeitanteile. Die Y-Achse berücksichtigt alle drei Kurven einschließlich ihrer extrapolierten Werte an den Rändern des dargestellten Bereichs. Eine grüne gestrichelte Linie markiert die aktuell eingegebene Außentemperatur. Ist eine Außentemperaturgrenze (`HK2-A.Temp.Grenze`) definiert, erscheint sie als rote gestrichelte Linie.
- **Raumvergleich:** Erscheint bei gültiger Berechnung und mehr als einem verfügbaren Rechnerraum. Die gemeinsame Ist-Temperatur aus dem Eingabefeld wird mit den individuellen Raumparametern kombiniert; das Diagramm zeigt die simulierten Zeitanteile und die Wirkung der Mindestvorlaufzeit. Es liest nicht für jeden Vergleichsraum eine neue Temperaturmessung ein.

**Hinweis zum Vorzeitigen Heizbeginn:** Der globale Wert (`HK2-Kurvenversatz`) wird zur raumspezifischen Vorheizzeit *addiert*. Ein Raum mit 30 min eigener Vorheizzeit und einem globalen Versatz von 10 min startet also 40 min vor Terminbeginn. Der globale Versatz greift nur bei Heizvorgängen (Heiztyp H/HS), nicht bei reinen Schaltvorgängen.

---

## Grundeinstellungen

**Erreichbar unter:** `/addons/heizkalender/hkconfig.cgi`

Die Seite zeigt die wichtigsten Einstellungen des Heizkalenders in aufbereiteter Form: Logging-Flags, Kurveneinstellungen und eine Übersicht aller Raumkonfigurationen. Die Abschnitte entsprechen 1:1 den Seiten des Windows-Installers und dienen als Nachschlagewerk, wenn man gerade nicht am passenden PC sitzt oder remote auf die CCU zugreift. Die Seite ist rein lesend. Änderungen werden über den Installer vorgenommen.

Im Modus **Schalten** stehen alle Schaltziele in der Spalte **Schaltaktor**; **Thermostat / Sensor** bleibt leer. Das gilt auch für die Raumkonfiguration auf der Seite **Systemvariablen**. Im Modus **Heizen+Schalten** bleibt das erste Ziel der Temperatursensor, die folgenden Ziele sind Schaltaktoren.

![Ansicht der Grundeinstellungen des Heizkalenders](images/grundeinstellungen.png "Heizkalender: Grundeinstellungen")

---

## HK-Log

**Erreichbar unter:** `/addons/heizkalender/hklog.cgi`

Das HK-Log zeigt die auf dem USB-Stick archivierten Protokolleinträge des Heizkalenders. Die Einträge werden aus den tages- oder wochenweisen Logdateien gelesen, die `HK-SystemProtokoll sichern.hsc` auf den USB-Stick schreibt.

![Ausschnitt aus dem HK-Log](images/hk-log.png "Heizkalender: HK-Log")

> [!NOTE]
> **Voraussetzung:** USB-Stick an der CCU angeschlossen, Logdateien vorhanden (`HK-Log_JJJJ-MM-TT.log`). Es werden Dateien der letzten 60 Tage angezeigt.
> Da `HK-SystemProtokoll sichern.hsc` alle 29 Minuten läuft, kann die Anzeige bis zu 29 Minuten hinter dem aktuellen Geschehen zurückliegen.

**Zeitstempel-Format:** `JJJJ-MM-TT HH:MM:SS` (aus der CCU-Historiendatenbank).

**Filter:**

| Filter | Bedeutung |
| ------ | --------- |
| Quelle | Alle Einträge oder HK1 (Kalender), HK2 (Berechnung), HK3 (Aktoransteuerung), Außentemperatur, Heizkurvenkontrolle, HK-Log oder Nachtabschaltung |
| Log-Datei | Auswahl der Tagesdatei |
| Letzte Zeilen | Anzahl der angezeigten Zeilen (Standard: 50, max. 5000) |

Ohne Quellenfilter werden die letzten N Zeilen der Datei angezeigt. Mit Quellenfilter wird zuerst die Quelle ausgewählt und danach auf die letzten N Treffer begrenzt. Die Ausgabe ist chronologisch, älteste oben und neueste unten. Die derzeitige Implementierung liest die gesamte Datei in den Speicher; die Anzeigegrenze ist keine Speichergrenze.

Über das **Log-Datei:**-Label (als Link) kann die gewählte Logdatei heruntergeladen werden.

---

## Syslog

**Erreichbar unter:** `/addons/heizkalender/syslog.cgi`

Das Syslog zeigt die letzten Einträge aus dem Linux-Systemprotokoll der CCU (`/var/log/messages`).

![Ausschnitt aus dem Syslog](images/syslog.png "Heizkalender: Syslog")

**Zeitstempel-Format:** `Mmm DD HH:MM:SS` (Linux-Syslog-Format, ohne Jahreszahl).

| Einstellung | Bedeutung |
| ----------- | --------- |
| Letzte Zeilen | Anzahl der angezeigten Zeilen (Standard: 50, max. 2000) |

Die Anzeige entspricht einem `tail`: älteste Zeilen oben, neueste unten.

---

## Systemvariablen

**Erreichbar unter:** `/addons/heizkalender/sysvars.cgi`

Die Seite zeigt die Systemvariablen der ausgewählten Heizkalender-Installation mit ihrem aktuellen Wert und einer kurzen Beschreibung. Die globale Auswahlvariable [`HK-Addon-Prefix`](#hk-addon-prefix) wird, sofern vorhanden, zusätzlich angezeigt. Die Variablen sind nach ihrem Basisnamen gruppiert:

![Ausschnitt aus der Systemvariablen-Übersicht](images/systemvariablen.png "Heizkalender: Systemvariablen")

| Abschnitt | Präfix | Inhalt |
| --------- | ------ | ------ |
| Allgemein | `HK-*` | Logging-Flags und Log-Variablen |
| Kalender | `HK1-*` | Variablen für Skript 1 (Termineinlesen) |
| Schalten | `HK2-*` | Variablen für Skript 2 (Schalten und Heizen) |
| Räume | `HKG-Raum-*` | Individuelle Raumkonfigurationen |

Die Seite ist rein lesend. Werte können nur direkt in der CCU-Weboberfläche geändert werden.
