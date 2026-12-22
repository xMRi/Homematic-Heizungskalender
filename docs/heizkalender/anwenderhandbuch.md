# Anwenderhandbuch

Der Heizkalender hilft, Energie und Kosten zu sparen, ohne auf Komfort verzichten zu müssen. Er wurde speziell für Gebäude entwickelt, deren Räume nur sporadisch oder unregelmäßig genutzt werden – beispielsweise Gemeindegebäude, Vereinsheime, Büros, Freizeitheime, Jugendherbergen oder Ferienwohnungen.

Die Steuerung erfolgt automatisch über externe Kalender, etwa Belegungs- oder Veranstaltungskalender. Sobald ein Raum gebucht ist, plant der Heizkalender anhand der Wettervorhersage, der aktuellen Raumtemperatur und der individuellen Vorheizzeit den optimalen Heizbeginn. So ist der Raum zum Nutzungstermin möglichst angenehm warm, ohne unnötig lange vorher beheizt zu werden. Nicht genutzte Räume bleiben auf einer energiesparenden Grundtemperatur.

Auch andere Geräte wie Außenbeleuchtungen oder Lüftungsanlagen lassen sich kalendergesteuert schalten. Über Systemvariablen können zudem eigene Skripte und komplexere Automatisierungen ausgelöst werden.

Das Ergebnis: weniger Energieverbrauch, geringerer Steuerungsaufwand und komfortabel vorbereitete Räume – ganz automatisch und abgestimmt auf die tatsächliche Nutzung.

Dieses Handbuch richtet sich an Administratoren, die den Heizkalender betreiben und
konfigurieren. Es erklärt die wiederkehrenden Aufgaben im laufenden Betrieb: Räume
benennen, das Heizverhalten über die Vorheizzeit einstellen und einzelne Termine mit
Sonderbefehlen steuern.

Durch die gesamte Installation führen folgende Dokumente:

- [Struktur planen](planung.md)
- [Einrichtung der CCU](ccu-einrichten.md)
- [Remote-Zugriff](remote-zugriff.md)
- [Zugangsdaten für Kalender beschaffen](kalender-einrichten.md)
- [Einrichtung des Heizkalenders mir der `HeizkalenderInstallation.exe`-Anleitung](../heizkalender-installation/readme.md).
- [Informationen zu Updates](updates.md)

> [!WARNING]
> **In dieser Beschreibung werden Systemvariablen direkt mir Ihrem Namen benannt. Wenn der `HeizkalenderInstallation.exe` verwendet wird, kann dieses Programm für die Einstellung aller hier beschrieben Parameter verwendet werden!**
>
> **Systemvariablen sollten nicht mit der Hand, oder anderen Tools verändert werden, außer man ist sicher über die Auswirkungen im klaren.**

Die vollständige Liste aller Systemvariablen findet sich in der
[Skript-Referenz](../skripte/readme.md).
Einen allgemeinen Überblick über das Projekt und weitere Varianten bietet auch die
Projekt-Homepage <https://heizkalender.de/>.

## Warum Homematic?

Homematic ist derzeit das einzige Smart-Home-System, für das der Heizkalender
implementiert wurde. Andere Systeme wären grundsätzlich denkbar, sobald sich
Entwickler finden, die entsprechende Skripte erstellen.

Gründe für die Wahl von Homematic:

1. **Skripte direkt auf der CCU:** Gegenüber anderen Systemen hat Homematic den
   großen Vorteil, dass man ohne zusätzliche Hilfsprogramme (IO-Broker, Home
   Assistant) Skripte direkt auf der Zentrale laufen lassen kann. Die Software
   der CCU3 ist weitgehend offen.

2. **Bidirektionale Kommunikation:** Das System meldet zurück, ob ein Aktor
   erfolgreich geschaltet wurde. Das ist in der Software direkt sichtbar.

3. **Stabil und qualitativ hochwertig:** Für den Heizkalender genügt eine CCU3
   oder ein Raspberry Pi, beide sind preisgünstig.

4. **Geräte untereinander verknüpft:** Die Geräte sind neben der Verknüpfung mit
   der Zentrale (CCU) auch untereinander direkt verknüpft, so dass sie bei Ausfall
   der Zentrale trotzdem noch funktionieren.

5. **Offene Programmierschnittstelle:** Das System ermöglicht das Schreiben eigener
   Programme. Das ist die Grundvoraussetzung für den Heizkalender.

6. **Weit verbreitet:** Homematic ist ein verbreitetes System mit entsprechender
   Marktpräsenz und Langzeitverfügbarkeit.

7. **Große Community:** Eine aktive Community im Internet bietet Hilfen, Tipps und
   beantwortet Fragen.

**Hinweis:** Homematic ist ein deutsches System der Firmengruppe eQ-3/ELV und leider
teurer als ZigBee und ähnliche Systeme. Das Heizkalender-Team ist offen für andere
Smarthome-Systeme und würde eine Verknüpfung unterstützen. Eine eigene Initiative dazu
ist jedoch nicht möglich.

## Wie/Was kann der Heizkalender steuern?

Der Heizkalender wurde ursprünglich für die zeitgesteuerte Steuerung von Heizungen entwickelt. Darüber hinaus lassen sich mit ihm auch beliebige andere Schaltaktoren ansteuern. In Verbindung mit eigenen Skripten können zudem komplexere Steuerungsaufgaben umgesetzt werden.

Dafür stehen drei Betriebsmodi zur Verfügung:

- **Heizen**
    Dies ist der Standardmodus für die Beheizung von Räumen. Anhand der Außentemperatur, der aktuellen Raumtemperatur, der individuellen Vorheizzeiten und der eingestellten Heizkurve berechnet der Heizkalender, wann mit dem Heizen begonnen werden muss, damit die gewünschte Wohlfühltemperatur zu den Nutzungszeiten erreicht wird.

    Außerhalb der Nutzungszeiten wird die Temperatur auf eine individuell einstellbare Grundtemperatur abgesenkt.
    Typische Anwendungsfälle sind die Steuerung von Heizgruppen oder Thermostaten.

    Damit die gemessene Raumtemperatur verwendet wird, muss der Temperaturkanal an erster Stelle stehen. Boolesche CCU-Systemvariablen können danach folgen. Der Heizkalender setzt sie beim Einschalten auf `true` und beim Ausschalten auf `false`. Im Installer werden die Variablennamen für diesen Modus manuell eingetragen.

- **Heizen und Schalten**
  Dieser Modus dient ebenfalls der zeitgesteuerten Beheizung von Räumen. Wie im Modus *Heizen* berücksichtigt der Heizkalender die Außentemperatur, die aktuelle Raumtemperatur, die individuellen Vorheizzeiten und die eingestellte Heizkurve, um die gewünschte Wohlfühltemperatur zu den Nutzungszeiten zu erreichen.

    Der Unterschied zum Modus *Heizen* liegt in der Art der Heizungssteuerung: Die aktuelle Raumtemperatur kommt von einem Homematic-Sensorkanal oder aus einer CCU-Systemvariable vom Typ **Zahl**. Ein externes Skript aktualisiert die Variable regelmäßig mit der gemessenen Raumtemperatur in °C. Separate Schaltobjekte schalten die Heizung ein und aus.

    Voraussetzung ist, dass die Heizung selbst über eine eigene Temperaturregelung verfügt. Dieser Modus eignet sich beispielsweise für Lüftungsheizungen.

    Typische Komponenten sind Thermostate zur Temperaturmessung und Schaltaktoren zur Steuerung der Heizung.

    Der erste Eintrag ist die Temperaturquelle. Danach können Schaltaktoren und boolesche CCU-Systemvariablen in derselben Liste stehen. Beim Einschalten setzt der Heizkalender die Variablen auf `true`, beim Ausschalten auf `false`. Im Installer kannst du die Variablennamen für HS im Feld **Schaltobjekte** manuell eingeben oder direkt in der Raumvariable ab Feld 7 eintragen. Ein vollständiges Beispiel findest du unter [Anbindung fremder Systeme](#anbindung-fremder-systeme).

    Im Raumdialog beider Installer kannst du für HS eine **Abweichende Grundtemperatur** festlegen. Kühlt etwa ein Saal in den Nutzungspausen auf 14 °C ab, kannst du für ihn 14 °C eintragen und die globale Grundtemperatur für die übrigen Räume bei 16 °C belassen.

    !!! warning "HS: keine automatische Grundtemperaturhaltung"

        Außerhalb der geplanten Heizphasen schaltet der Heizkalender die
        Schaltaktoren aus, sofern kein weiterer aktiver Termin oder Dauer-Ein
        besteht. Ohne zusätzlich aktivierten Frostschutz schaltet eine
        unterschrittene Raum- oder Grundtemperatur sie nicht automatisch wieder
        ein. Die Grundtemperatur dient in diesem Modus
        der Vorheizberechnung, nicht als aktiv geregelte Temperaturuntergrenze.

        Bei längeren terminfreien Zeiten, etwa während der Weihnachtsferien,
        ist deshalb eine ausreichende Temperaturhaltung durch die Anlage oder
        eine zusätzliche Schutzregelung sicherzustellen. Eine eingeschaltete
        Therme allein genügt nicht, wenn die Raumaktoren den Heizwasserdurchfluss
        sperren. Das separat einzurichtende
        [Frostschutzskript 4](entwickler.md#hk4-frostschutz) kann in der örtlichen
        Fassung `ccu/egn` unter 7 °C
        zusätzlichen Heizbedarf melden. Es arbeitet temperaturgeführt, ohne feste
        Schutzstunden. Das Programm muss ausdrücklich aktiviert werden und ist
        kein garantierter Leitungsschutz.
        Frostschutzfunktionen der Heizungsanlage sind davon
        getrennt zu prüfen.

- **Schalten**
    Dieser Modus dient zum zeitgesteuerten Ein- und Ausschalten beliebiger Geräte. Für jedes Gerät lassen sich individuelle Vor- und Nachlaufzeiten festlegen. Dadurch können Geräte bereits vor Beginn einer Nutzung eingeschaltet und nach deren Ende wieder ausgeschaltet werden.

    Während der vorgesehenen Nutzungszeit bleibt das Gerät eingeschaltet. Außerhalb der Nutzungszeit wird es ausgeschaltet. Die Schaltzeiten sind unabhängig von der Temperatur

    Typische Anwendungsfälle sind die Steuerung von Außenbeleuchtungen oder Belüftungsanlagen. Angesteuert werden in der Regel Schaltaktoren.

    In der Aktorenliste können Schaltaktoren und CCU-Systemvariablen gemischt werden. Beim Einschalten wird eine boolesche Systemvariable auf `true` gesetzt und beim Ausschalten auf `false`. CCU-Programme können auf diese Zustandsänderung reagieren.

## Anbindung fremder Systeme

Im Modus **Heizen und Schalten (HS)** wählst du die Quelle für die gemessene Raumtemperatur und die Schaltobjekte für die Heizanforderung unabhängig voneinander.

| Temperaturquelle | Schaltobjekt | So funktioniert die Anbindung |
| --- | --- | --- |
| Homematic-Sensorkanal | Homematic-Schaltaktor | Der Sensor misst die Raumtemperatur. Der Heizkalender schaltet den Aktor direkt ein und aus. |
| Systemvariable (Zahl) | Homematic-Schaltaktor | Ein externes Skript schreibt die gemessene Raumtemperatur in die Variable. Der Heizkalender schaltet den Aktor direkt ein und aus. |
| Homematic-Sensorkanal | Systemvariable (Logikwert) | Der Sensor misst die Raumtemperatur. Der Heizkalender setzt die Heizanforderung auf `true` oder `false`. Ein CCU-Skript kann den Wert auslesen und die Anlage entsprechend ansteuern. |
| Systemvariable (Zahl) | Systemvariable (Logikwert) | Ein externes Skript schreibt die Raumtemperatur in die erste Variable. Der Heizkalender setzt die Heizanforderung in der zweiten Variable. Ein CCU-Skript kann den Wert auslesen und die Anlage entsprechend ansteuern. |

Im Raumdialog des Installers gibst du die Temperaturquelle im ersten Feld **Thermostat-Aktor/Kanal** an (Feld 6 der Raumvariable). Eine Systemvariable muss die gemessene Raumtemperatur in °C enthalten. Im Feld **Schaltobjekte** kannst du Schaltaktoren und boolesche Systemvariablen gemeinsam eintragen (ab Feld 7 der Raumvariable). Verwende für die Temperaturquelle und die Schaltobjekte unterschiedliche Einträge.

### Beispiel mit zwei Systemvariablen

Diese Kombination eignet sich beispielsweise für eine Weishaupt-Anlage.

Lege für den Raum zwei Systemvariablen auf der CCU an und ordne sie im Raumdialog des Installers zu. Die Namen in der Tabelle sind Beispiele.

| Systemvariable | Typ in der CCU | Zuordnung im HS-Raum |
| --- | --- | --- |
| `Saal_Raumtemperatur` | Zahl, Einheit °C | Im ersten Feld **Thermostat-Aktor/Kanal** als Temperaturquelle auswählen (Feld 6 der Raumvariable). |
| `Saal_Heizanforderung` | Logikwert | Im Feld **Schaltobjekte** eintragen (ab Feld 7 der Raumvariable). |

1. **Raumtemperatur übertragen.** Ein externes Skript liest regelmäßig die gemessene Raumtemperatur aus der Anlage und schreibt sie in `Saal_Raumtemperatur`, beispielsweise 18,5 °C.
2. **Schaltzeiten berechnen.** Skript 2 liest die Temperatur aus dieser Variable. Aus dem Kalendertermin, der Zieltemperatur, der Außentemperatur und der Heizkurve berechnet es unter Berücksichtigung der Raumeinstellungen den nötigen Vorlauf und trägt die Ein- und Ausschaltzeiten in die Schaltliste ein.
3. **Heizanforderung setzen.** Zum berechneten Heizbeginn setzt Skript 3 die Variable `Saal_Heizanforderung` auf `true` (Ein). Zum berechneten Heizende setzt es sie auf `false` (Aus).
4. **Anlage ansteuern.** Ein Skript auf der CCU, beispielsweise ein Tcl-Skript, kann die Anlage ansteuern. Ein CCU-Programm kann das Skript bei einer Änderung von `Saal_Heizanforderung` aufrufen. Das Skript übermittelt über die Schnittstelle der Anlage bei `true` die Heizanforderung und nimmt sie bei `false` zurück. Beim Start des Skripts und nach jeder Verbindungsunterbrechung liest es die aktuelle Heizanforderung erneut und gleicht die Anlage damit ab. So wird auch ein während der Unterbrechung verpasster Ein- oder Ausschaltbefehl nachgeholt. Liefert die Anlage eine Rückmeldung, kann das Skript die Ausführung prüfen.

## Wie der Heizkalender funktioniert

Im Modus *Heizen* setzt der Heizkalender außerhalb der Nutzungszeiten die
Grundtemperatur als Sollwert am Thermostat. Das Thermostat kann diese Temperatur
nur halten, wenn die Wärmeversorgung verfügbar ist. Im Modus *Heizen und
Schalten* werden dagegen die Raumaktoren ausgeschaltet; eine automatische
Grundtemperaturhaltung ist dort nicht vorhanden. Kalendertermine bestimmen die
normalen Heizphasen; ein ausdrücklich aktiviertes Frostschutzprogramm kann
zusätzlichen Heizbedarf erzeugen.

Dadurch lassen sich 15 bis 25 Prozent Heizenergie sparen, ohne dass jemand vor Ort
die Heizung manuell bedienen muss.

Aus Praxis-Messungen ergibt sich ein konkretes Einsparpotential: Bei einem Gebäude,
das 1,5 von 7 Tagen auf voller Wohlfühltemperatur (21 °C) beheizt wird und sonst auf
Grundtemperatur (16,5 °C) läuft, ergibt sich rund 25 Prozent weniger Energieverbrauch
gegenüber Dauerbetrieb.

Der Ablauf im Überblick:

```mermaid
flowchart TD
    OpenMeteo["HK-Außentemperatur-Open-Meteo<br/>(stündlich)"] -->|"schreibt Außentemperatur"| ATVar[("HK2-Aussentemperatur")]

    CT["ChurchTools-Kalender"] -->|"Termine"| Skript1["HK-Skript 1_ChurchTools<br/>(alle 30 Minuten)"]
    Skript1 -->|"schreibt Termine"| Schaltliste[("HK1-Schaltliste")]

    Schaltliste --> Skript2["HK-Skript 2<br/>(alle 5 Minuten)"]
    ATVar --> Skript2
    Raumtemp["Aktuelle Raumtemperatur<br/>Vom Sensor oder im Modus HS aus einer Systemvariable"] --> Skript2
    SysVar --> Skript2
    Skript2 -->|"schreibt berechnete Schaltzeiten"| Schaltliste2[("HK2-Schaltliste")]
    Schaltliste2 --> Skript3["HK-Skript 3<br/>(alle 5 Minuten)"]
    Skript3 -->|"setzt Solltemperaturen / schaltet"| Thermostate["Thermostate / Aktoren"]

    Installationsprogramm["HeizkalenderInstallation.exe<br/>(bei Installation, Konfiguration<br/>und Updates)"]
    Installationsprogramm -->|"richtet ein und aktualisiert"| Programme[("Programme<br/>HK-Skript 1, HK-Skript 2, HK-Skript 3, HK*")]
    Installationsprogramm -->|"richtet ein und aktualisiert"| SysVar[("Systemvariablen<br/>HK1-*, HK2-*, HK3-*, HKG-Raum-*")]
```

Ablauf im Detail:

1. **Bei Installation/Konfiguration/Updates:** Die `HeizkalenderInstallation.exe` richtet die Programme (`HK-Skript 1`, `HK-Skript 2`, `HK-Skript 3` und weitere HK-Skripte) sowie die Systemvariablen auf der CCU ein und hält sie aktuell.
2. **Stündlich:** `HK-Außentemperatur-Open-Meteo` aktualisiert die Außentemperatur in `HK2-Aussentemperatur`.
3. **Alle 30 Minuten:** `HK-Skript 1_ChurchTools` liest die ChurchTools-Termine und schreibt sie in `HK1-Schaltliste`.
4. **Alle 5 Minuten:** `HK-Skript 2` berechnet aus den Terminen, der Außentemperatur und den Raumparametern die Schaltzeiten und schreibt `HK2-Schaltliste`.
5. **Alle 5 Minuten:** `HK-Skript 3` liest `HK2-Schaltliste` und steuert die Thermostate beziehungsweise Schaltaktoren.

## Voraussetzungen

### Kalender

Die Gebäudenutzung (Raumbelegung) muss möglichst konsequent über ein Kalendertool
gepflegt werden. Der Heizkalender unterstützt zwei technische Zugangsarten:

- **Application Programming Interface (API):** Programmierspezifischer Zugang, bietet
  mehr Möglichkeiten und ist die bevorzugte Variante (ChurchTools, Google).
- **Internet Calendar Scheduling (ICS/iCal):** Allgemeiner Kalenderstandard, universell
  verwendbar, aber im Funktionsumfang eingeschränkter (ChurchDesk, beliebige iCal-URLs).

Unterstützte Kalenderquellen:

- ChurchTools (via API)
- Google-Kalender (via API)
- ChurchDesk (mit spezieller ICS-Version)
- ChurchDesk (mit API Zugriff)
- Sonstige ICS/iCal-kompatible Kalender (mit allgemeiner ICS-Version)

### Homematic-Hardware

Alle Heizkörper der zu steuernden Räume müssen mit Homematic-Thermostaten ausgestattet
sein. Der Heizkalender unterstützt sowohl die Klassik-Serie (auslaufend) als auch die
IP-Serie (aktuell, empfohlen). Innerhalb einer zu schaltenden Gruppe müssen alle Geräte
derselben Serie angehören. Die Thermostatventile kosten ab ca. 25 Euro pro Stück.

Nebenräume (Flure, WCs), die dauerhaft auf Grundtemperatur bleiben sollen, benötigen
keinen steuerbaren Thermostat. Eine Grundtemperatur von 16 °C entspricht dem
Skalenwert 2 (Schneeflocken-Symbol) an üblichen Thermostatventilen.

### Central Control Unit (CCU)

Für die Installation der Heizkalender-Skripte und die Steuerung der Ventile wird
eine kompatible Smart-Home-Zentrale benötigt, die Internetverbindung für den
Kalender-Abruf hat. Empfohlen wird [OpenCCU](https://github.com/jens-maus/RaspberryMatic)
(bis Ende 2025 als „RaspberryMatic" bekannt): ein freies, OpenSource-Betriebssystem
für Homematic-CCU-Zentralen. Die Hersteller-Software der CCU3 von eQ-3 ist
abgekündigt; eQ-3 übergibt die Weiterentwicklung schrittweise an die Community
(bis Ende 2026 werden noch neue Homematic-IP-Produkte integriert, ab 2027 übernimmt
die Community). Hintergründe dazu sind auf der
[eQ-3-Informationsseite](https://homematic-ip.com/de/news/ccu3-smart-home-naechstes-kapitel)
nachzulesen. Es läuft auf eQ3-CCU3, ELV-Charly, RaspberryPi,
Tinkerboard, ODROID und zahlreichen weiteren Plattformen einschließlich
virtueller Maschinen (Proxmox, Docker, Home Assistant u.a.).

Kosten: ca. 80 Euro (Raspberry Pi mit einfachem Funkmodul) bis ca. 180 Euro
(CCU2 der Firma ELV mit erweiterten Smart-Home-Funktionen).

### Apps (optional)

Der Heizkalender kann vollständig ohne Apps eingerichtet und betrieben werden. Als
ergänzende Bedienoberfläche für die CCU sind folgende Apps geeignet:

- **Mediola:** vielfältig, Grundrisse möglich, aber aufwändig
- **@Home:** gut bei Grafiken, kostenlos mit Werbung
- **pocket control HM** (nur iPhone): gut im Verwalten, sehr geringe Kosten
- **TinyMatic** (nur Android): zum Erstellen von Systemvariablen kostenlos nutzbar

## Installation, Updates und Konfiguration mit der `HeizkalenderInstallation.exe`

Die `HeizkalenderInstallation.exe` ist das zentrale Werkzeug für die Installation und Verwaltung des Heizkalenders. Mit ihr lassen sich alle erforderlichen Skripte und Systemvariablen auf der CCU einrichten sowie die Verbindung zum verwendeten Kalendersystem konfigurieren.

Auch spätere Änderungen an der Konfiguration können bequem über das Programm vorgenommen werden. Stehen Updates zur Verfügung, unterstützt die Anwendung zudem die Aktualisierung des Heizkalenders.
[Weitere Informationen zu Programm-Updates finden sich hier](updates.md).

**Die Bedienung ist bewusst einfach gehalten:** Im Normalfall sind nur wenige manuelle Schritte über die Web-Oberfläche der CCU und deren Bordmittel erforderlich. Dadurch können auch technisch interessierte Anwender ohne tiefgehende Homematic-Kenntnisse die Installation, Konfiguration und Aktualisierung selbst durchführen.

**Grundsätzlich ist die manuelle Installation über die einzelnen *Init-Skripte* auch möglich.** [Informationen finden Sie bei der Erklärung der Skripte](../skripte/readme.md)

## Namenskonvention

Innerhalb der CCU dürfen **keine Namen doppelt auftreten**. Das gilt für Kanäle,
Geräte, Räume und Systemvariablen gleichermaßen. Doppelte Namen führen dazu, dass
die Skripte das falsche oder gar kein Objekt ansprechen.

Besondere Sorgfalt braucht die Raumbezeichnung im Kalender:

- **ChurchTools und ChurchDesk:** Der Administrator legt „Ressourcen" an, aus denen
  der Benutzer beim Eintragen eines Termins auswählt. Dadurch ist die Bezeichnung
  automatisch eindeutig. Wird keine Ressource ausgewählt, wird der Raum nicht beheizt.
- **Google-Kalender und ICS/iCal:** Hier muss der Raum mit einer eindeutigen, stets
  gleichen Bezeichnung (mit vorangestelltem `#`) im Termintitel eingetragen werden.
  Wählen Sie schon bei der Installation unverwechselbare Bezeichnungen und verwenden
  Sie bei jedem Termin genau diese fehlerfrei. Umgekehrt darf die Bezeichnung nicht
  auftauchen, wenn der Raum nicht gemeint ist.

## Räume verwalten und Raumvariablen konfigurieren

Das Anlegen der Räume kann weitgehend automatisch mit dem Programm `HeizkalenderInstallation.exe` erfolgen. Dabei werden die benötigten Raum-Systemvariablen in der Regel automatisch erstellt und für die Verwendung durch den Heizkalender vorbereitet.

Zusätzliche Räume, die ebenfalls geschaltet werden sollen, denen jedoch keine Kalender-Ressource zugeordnet ist, müssen manuell angelegt werden.

### Aufbau der Raumvariablen

Jeder Raum wird durch eine Systemvariable mit folgendem Namensschema repräsentiert:

`HKG-Raum-<Name>`

Beispiele sind `HKG-Raum-GrSaal` oder `HKG-Raum-Foyer`.

Die Raumvariable enthält die Konfigurationsdaten für den jeweiligen Raum. Dazu gehören unter anderem:

- der Betriebsmodus und der Gerätetyp des verwendeten Aktors,
- die gewünschte Wohlfühltemperatur,
- eine gegebenenfalls abweichende Grundtemperatur,
- individuelle Vorheizzeiten
- minimale Heizzeit (default 15min)
- Korrekturfaktoren für die Heizkurve
- der Zeitpunkt, zu dem die Heizung vor dem Ende eines Termins abgeschaltet werden soll,
- die zu steuernde Heizgruppe beziehungsweise das anzusteuernde Gerät.

Dadurch lässt sich das Heiz- und Schaltverhalten für jeden Raum individuell anpassen. Unterschiedliche Raumgrößen, Heizsysteme und Nutzungsanforderungen können so bei der Steuerung berücksichtigt werden.

Das genaue Format und die Bedeutung der einzelnen Felder sind in der [Entwickler-Dokumentation](entwickler.md#hkg-raum-) beschrieben.

### Beispiel einer Raumvariablen

`0;H;IP;21/16;60*1.5*45;30;Heizgruppe-xyz`
    wie oben, aber 21 °C Wohlfühltemperatur, 16 °C Grundtemperatur, 60 min Vorheizzeit mit Faktor 1,5, die Vorheizzeit beträgt mindestens 45min

Dieser Beispielwert beschreibt folgende Konfiguration:

| Wert | Bedeutung |
|---|---|
| `0` | Kein aktives Heizen |
| `H` | Betriebsmodus „Heizen“ |
| `IP` | Homematic-IP-Thermostat |
| `21` | Wohlfühltemperatur: 21 °C |
| `16` | Abweichene Grundtemperatur: 16 °C |
| `60` | 60min zusätzliche Vorheizzeit (wird gekürzt)|
| `1.5` | Die Vorheizzeit die aus der Heizkurve `HK2-Kurve` berechnet wird, wird um den Faktor 1.5 vergrößert |
| `45` | Die Vorheizzeit beträgt minimal 45min |
| `30` | Abschalten 30 Minuten vor Terminende |
| `Heizgruppe-xyz` | Bezeichnung der anzusteuernden Heizgruppe |

Die Werte zeigen beispielhaft, wie die einzelnen Eigenschaften eines Raums in der Systemvariablen hinterlegt werden. Die tatsächliche Konfiguration richtet sich nach dem verwendeten Betriebsmodus und den jeweiligen Anforderungen des Raums.

Wenn die Grund- oder Wohlfühltemperatur eines Raums von den Bezugstemperaturen der HK2-Kurve abweicht, können Sie den Raumfaktor entsprechend einstellen. Die [Berechnung des Raumfaktors](heizsteuerung-vorheizzeit.md#berechnung-des-raumfaktors) zeigt, wie Sie einen Ausgangswert ermitteln und ihn bei einer späteren Temperaturänderung anpassen.

## Raum- und Kalenderzuordnung

Die Zuordnung von Kalendern zu Räumen lässt sich bequem über das Installationsprogramm `HeizkalenderInstallation.exe` konfigurieren.

Die Zuordnungen werden in den Systemvariablen `HK1-R-Liste` und `HK2-HKG-Liste` verwaltet. Sie legen fest, welche Kalender-Ressourcen welchen Räumen beziehungsweise Heizgruppen zugeordnet sind und welche Räume bei einer Buchung gemeinsam gesteuert werden.

### Mehrere Räume gemeinsam schalten

Häufig werden für einen Termin mehrere Räume oder zusätzliche Geräte benötigt. Bei einem Gottesdienst, der beispielsweise für den großen Saal gebucht wird, sollen auch das Foyer und die Gäste-WCs verfügbar sein. Gegebenenfalls soll zusätzlich die Außenbeleuchtung eingeschaltet werden.

Der Heizkalender ermöglicht es, mehrere Räume und Geräte mit einer einzigen Kalenderbuchung zu steuern. Dabei wird jeder Raum individuell behandelt: Unterschiedliche Wohlfühl- und Grundtemperaturen sowie die jeweils erforderlichen Vorheizzeiten werden berücksichtigt. Zusätzliche Geräte können passend zum Termin ein- und ausgeschaltet werden.

**Der Vorteil:** Nur die tatsächlich benötigten Räume benötigen eine eigene Kalender-Ressource. Nebenräume und zusätzliche Geräte können einer oder mehreren Raumzuordnungen hinzugefügt werden, ohne dass sie selbst über einen eigenen Kalender verwaltet werden müssen.

Das ist besonders praktisch, wenn Räume gemeinsam genutzt werden. Beispielsweise können sowohl der große als auch der kleine Saal einer Kirchengemeinde auf dasselbe Foyer und dieselben Gäste-WCs zugreifen. Eine Buchung für einen der beiden Säle steuert dann automatisch auch die zugeordneten Nebenräume.

### Räume zu Gruppen zusammenfassen

In der Systemvariablen `HK2-HKG-Liste` lassen sich mehrere Räume mit dem Zeichen `+` zu einer gemeinsam geschalteten Gruppe zusammenfassen. Verschiedene Gruppen werden durch ein Semikolon (`;`) voneinander getrennt.

**Beispiel:**

`HKG-Raum-GrSaal+HKG-Raum-Foyer+HKG-Raum-GaesteWC;HKG-Raum-KlSaal+HKG-Raum-Foyer+HKG-Raum-GaesteWC;HKG-Raum-Jugend`

Diese Konfiguration bedeutet:

- **Gruppe 1:** Großer Saal, Foyer und Gäste-WCs werden gemeinsam einer Buchung zugeordnet und gesteuert.
- **Gruppe 2:** Der kleine Saal bildet eine eigene Gruppe wieder zusammen mit Foyer und Gäste-WCs .
- **Gruppe 3:** Der Jugendraum bildet eine eigene Gruppe.

Das Foyer und die Gäste-WCs können damit sowohl bei Buchungen des großen als auch des kleinen Saals berücksichtigt werden, ohne dass für diese Nebenräume jeweils eine eigene Kalender-Ressource erforderlich ist.

Der Jugendraum wird bei Nutzung alleine geschaltet.

## Dynamische Berücksichtigung von Terminänderungen

Im günstigsten Fall sollten alle Termine eingetragen und fix sein, bevor, die Heizphase eines Raumes beginnt. Die Heizphase hat immer eine Vorheiz- oder auch feste Vorlaufzeit. (siehe unten).

Es ist jedoch möglich, dass der Terminkalender sich kurzfristig ändert. Haben sich Termine geändert liest `HK-Skript 1`, die neuen Termine ein (normalerweise alle 30min).

Wird ein neuer Termin gefunden, dessen Heizphase bereits begonnen haben sollte, berechnet Skript 2 die Schaltzeiten und übergibt sie an Skript 3. Dieses schaltet beim nächsten passenden Lauf ein. Wegen des verspäteten Einlesens kann die erforderliche Vorheizzeit fehlen.

Wird ein laufender Termin gelöscht, aktualisiert Skript 2 die berechnete Schaltliste. Skript 3 prüft anschließend den fehlenden Eintrag und beendet die normale Heizphase im nächsten Lauf. Dauerzustände durch Sonderbefehle sind davon getrennt zu betrachten.

## Vorheizzeit

Die Vorheizzeit bestimmt, wie lange vor Terminbeginn ein Raum von der Grundtemperatur auf die Wohlfühltemperatur gebracht wird. Sie setzt sich aus zwei Anteilen zusammen:

1. der **individuell** in der Raum-Systemvariablen definierten Vorheizzeit und
2. der **automatisch anhand der Außentemperatur** errechneten Vorheizzeit (über die Heizkurve `HK2-Kurve`).

Ist ein Raum zu Beginn bereits wärmer als die Grundtemperatur (z. B. durch einen vorhergehenden Termin, Nachbarräume oder Sonneneinstrahlung), verkürzt `HK-Skript 2` die Vorheizzeit automatisch. Hat der Raum die Zieltemperatur bereits erreicht und sind Grund- und Zieltemperatur unterschiedlich, wird der Heizbedarf-Faktor 0. Die konfigurierte Mindestvorlaufzeit bleibt jedoch erhalten, standardmäßig 15 Minuten. Bereits begonnene Heizphasen werden gesondert übernommen.

**Bis zum Beginn des Heizvorgangs wird die Vorheizzeit alle 5 Minuten anhand aller relevanten Parameter (Außentemperatur, Isttemperatur und Zieltemperatur) neu berechnet.**

Grundsätzlich sollte die in der `HK2-Kurve` angegebene Vorheizzeit so bemessen sein, dass der Raum bei der jeweiligen Außentemperatur von der Grundtemperatur auf die Wohlfühltemperatur gebracht werden kann.

**Sobald der Heizvorgang begonnen hat, wird er nicht mehr unterbrochen. Er läuft bis zum regulären Heizende weiter, sofern der zugehörige Termin nicht vorzeitig entfernt wird.**

### Wann heizt ein Raum? (Entscheidungsablauf)

Bei neu berechneten normalen Heizterminen prüft Skript 2 die Außentemperaturgrenze und erstellt `HK2-Schaltliste`. Skript 3 prüft anschließend die berechneten Ein- und Ausschaltzeiten und den Raumstatus. Der folgende Ablauf ist vereinfacht für H und HS; Sonderbefehle und bereits begonnene, übernommene Heizphasen werden gesondert behandelt.

```mermaid
flowchart TD
    Start["HK-Skript 2: neue Berechnung"] --> AT{"Aussentemperatur<br/>unter Grenze?"}
    AT -->|"Nein"| KeinEintrag["Kein neuer Heizlisteneintrag"]
    AT -->|"Ja"| Liste["Schaltzeiten berechnen<br/>HK2-Schaltliste schreiben"]
    Liste --> S3["HK-Skript 3 (alle 5 Minuten)"]
    S3 --> Zeit{"Einschaltzeit erreicht und<br/>Ausschaltzeit noch nicht erreicht?"}
    Zeit -->|"Nein"| Warten["Nicht neu einschalten<br/>bzw. normale Heizphase beenden"]
    Zeit -->|"Ja"| Ein["Bei Raumstatus Aus<br/>verfuegbare Steuerobjekte ansteuern"]
```

Der Einschaltzeitpunkt selbst ergibt sich aus der Vorheizzeit (siehe oben): je
kälter es draußen und je kühler der Raum, desto früher wird eingeschaltet.

> [!NOTE]
> Als Außentemperatur verwendet der Heizkalender **nicht** den aktuellen Momentanwert,
> sondern einen gleitenden Mittelwert über die letzten 18 Stunden und die nächsten 6 Stunden. Das Skript
> `HK-Außentemperatur-Open-Meteo` bezieht diese Daten vom Deutschen Wetterdienst über die [Open-Meteo DWD-API](https://open-meteo.com/en/docs/dwd-api) (Modell: ICON-D2, 2,2 km Auflösung, Zentraleuropa). Verwendet werden die
> Geodaten der CCU. Das Ergebnis dieser Berechnung schreibt das Skript in die Systemvariable `HK2-Aussentemperatur`
> zur späteren Verwendung. Dadurch wirkt sich die Trägheit des Gebäudes realistischer aus, als es ein kurzfristiger
> Temperatursprung tun würde. Alternativ kann die Variable auch von einem eigenen Außentemperatursensor gesetzt
> werden.
>
> Optional kann das Außentemperatur-Skript zusätzlich die Systemvariable `HK2-Aussentemperatur-Aktuell`
> (Momentanwert) setzen. Diese dient der Anzeige und als Diagnosewert.

Über den optionalen `*Faktor` hinter der Vorheizzeit lässt sich die aus der
Außentemperatur errechnete Verschiebung skalieren (erlaubt zwischen 0.20 und 5.0;
ohne oder bei ungültigem Wert gilt Faktor 1.0). Ein Faktor > 1 heizt bei kalter
Außentemperatur steiler vor, z.B. für träge Fußbodenheizungen.

### Auswirkung der Nachtabsenkung am Heizkessel

> [!WARNING]
> **Bei vielen Heizkesseln ist eine Nachtabsenkung eingestellt. Sie kann die Vorheizzeit des Heizkalenders beeinträchtigen:** Muss der Heizkalender die Heizung so früh einschalten, dass die Vorheizzeit in die Nachtabsenkung fällt, wird die Heizung in dieser Zeit möglicherweise nicht ausreichend warm.
>
> **Dann erreichen die betroffenen Räume ihre gewünschte Temperatur eventuell nicht rechtzeitig.**

**Beispiel:** Ein Raum soll ab 08:00 Uhr genutzt werden. Der Heizkalender berechnet eine Vorheizzeit von fünf Stunden. Die Heizung startet deshalb bereits um 03:00 Uhr. Ist am Heizkessel eine Nachtabsenkung bis 06:00 Uhr eingestellt, heizt der Kessel während der ersten drei Stunden möglicherweise reduziert. Dadurch kann der Raum seine Zieltemperatur bis 08:00 Uhr verfehlen.

### Rückstellung am Terminende (manuelle Eingriffe)

Zum Ende der Heizphase stellt `HK-Skript 3` im Modus H den Thermostat wieder auf die
Grundtemperatur (`HK2-Grundtemperatur`) zurück. Zwei Systemvariablen steuern, ob eine
zwischendurch von Hand am Thermostat eingestellte Temperatur dabei Vorrang hat:

| Variable | Wirkung bei `true` |
| :--- | :--- |
| `HK2-Hand-Temp` | Wurde während der Heizphase die Temperatur manuell am Thermostat verändert, bleibt dieser Handwert beim Ausschalten erhalten, statt überschrieben zu werden. |
| `HK2-Hand-Grundtemp` | Aktiviert die Nachtschaltung in Skript 3 um 01:00 Uhr. Sie prüft die konfigurierten Zustände und setzt Thermostate beziehungsweise Schaltaktoren entsprechend zurück; Dauer-Ein bleibt berücksichtigt. |

Mit diesen Optionen lässt sich verhindern, dass der Heizkalender einen bewussten
Eingriff vor Ort baldmöglichst wieder zurücksetzt. Stehen beide auf `false` (Default),
setzt der Heizkalender immer auf die konfigurierte Grundtemperatur zurück oder schaltet die Geräte aus..

## Die Heizkurve `HK2-Kurve`

Die Heizkurve bestimmt die Vorheizzeit in Abhängigkeit von der Außentemperatur. Je kälter es draußen ist, desto länger muss in der Regel vorgeheizt werden.

Die Heizkurve definiert für acht Außentemperatur-Stützpunkte die jeweilige Vorheizzeit in Minuten. Zwischen diesen Stützpunkten interpoliert `HK-Skript 2` linear. Die Heizkurve gilt für alle Heizvorgänge.

### Wie wird die Heizkurve eingestellt?

Die Vorheizzeiten sollten so bemessen sein, dass ein Raum ausgehend von seiner eingestellten Grundtemperatur innerhalb der angegebenen Zeit die gewünschte Wohlfühltemperatur erreichen kann.

Beispiel: Ein Kurvenwert von 100 Minuten bei 0 °C bedeutet, dass ein Raum, der sich auf Grundtemperatur befindet, bei einer Außentemperatur von 0 °C etwa 100 Minuten benötigt, um die Wohlfühltemperatur zu erreichen.

Der Heizkalender berücksichtigt dabei auch die aktuelle Raumtemperatur: Ist der Raum bereits wärmer als die Grundtemperatur, verkürzt sich die erforderliche Vorheizzeit. Ist er kälter, verlängert sie sich entsprechend.

### Individuelle Anpassung einzelner Räume

Über den zusätzlichen *Faktor in der Raum-Systemvariablen lässt sich die berechnete Vorheizzeit für einzelne Räume skalieren. Damit können besondere bauliche Gegebenheiten berücksichtigt werden, beispielsweise viele Außenwände oder eine besonders träge Heizung.

Beispiel Fußbodenheizung: Fußbodenheizungen reagieren aufgrund ihrer thermischen Trägheit besonders langsam. Reicht die normale Vorheizzeit nicht aus, kann sie beispielsweise mit einem Faktor von *3.5 und einem festen Offset von 240 Minuten angepasst werden. So wird der Heizbeginn deutlich vorverlegt, damit die gewünschte Wohlfühltemperatur rechtzeitig erreicht werden kann.

Die konkreten Werte müssen an die Eigenschaften des jeweiligen Raums und der Heizungsanlage angepasst werden.

### Mindest-Vorlaufzeit pro Raum

Liegt die Isttemperatur eines Raums kurz vor einem Termin nahe an der Zieltemperatur, reduziert der Heizkalender die berechnete Vorlaufzeit stark, weil kaum noch Heizbedarf besteht. In Räumen, die über Nacht trotzdem etwas abkühlen und eine gewisse Anlaufzeit benötigen, kann die Vorlaufzeit dadurch auf nur wenige Minuten sinken, selbst wenn der Raum in der Realität länger braucht.

Mit dem optionalen dritten Wert im `Vorheizzeit*Faktor`-Feld lässt sich eine Untergrenze für die Gesamtvorlaufzeit in Minuten festlegen:

```text
Vorheizzeit*Faktor*MindestMinuten
0*0.5*90    → mindestens 90 Minuten Vorlauf (z.B. UG-Büro)
480*1.4*15  → mindestens 15 Minuten Vorlauf (Default)
480*1.4     → kein dritter Wert: Default von 15 Minuten gilt
```

Der Default von 15 Minuten stellt sicher, dass die Heizung sichtbar läuft, bevor der Raum genutzt wird. Räume mit nachweislich längerer Anlaufzeit trotz warmer Isttemperatur sollten einen höheren Wert erhalten.

Ein Wert von 0 ist nicht erlaubt; der Heizkalender verwendet dann den Default von 15 Minuten. Gültige Werte liegen zwischen 1 und 480 Minuten. Die Mindest-Vorlaufzeit ist bewusst nicht deaktivierbar: sie verhindert, dass die Vorlaufzeit bei einer Isttemperatur nahe der Zieltemperatur auf null weggerechnet wird.

Greift die Mindest-Vorlaufzeit, erscheint im HK-Log ein Hinweis `[Mindest]` in der betreffenden Zeile.

### Kurvenanpassungsfaktor `HK2-Kurvenanpassung`

Die Stärke der Reduzierung bei bereits vorgeheizten Räumen lässt sich über die optionale
Systemvariable `HK2-Kurvenanpassung` einstellen. Der Wert bestimmt, wie aggressiv die
berechnete Vorlaufzeit sinkt, wenn die Raumtemperatur sich bereits der Zieltemperatur nähert.

| Wert | Wirkung |
| :--- | :--- |
| 1,0 | Lineare Gerade: maximale Reduzierung, keine Reserve |
| 0,8 | Standardkurve mit Reserve in der Mitte (Vorgabe) |
| 0,6 | Empfehlung für Brennwertkessel mit schwerer Bausubstanz |
| 0,3 | Minimalwert: geringste Reduzierung, längste Vorlaufzeiten |

Fehlt die Variable, gilt automatisch 0,8. Werte außerhalb 0,3..1,0 werden begrenzt.

**Wann ist eine Anpassung sinnvoll?** Wenn ein Raum beim Termin noch nicht die Wohlfühltemperatur
erreicht hat, obwohl die Heizkurve `HK2-Kurve` eigentlich ausreichend bemessen ist, kann
`HK2-Kurvenanpassung` auf 0,6 gesetzt werden. Die Vorlaufzeit bei Raumtemperaturen über 15 °C
wird dann weniger stark verkürzt.

### Werte der Heizkurve

| Außentemperatur | −10 °C | −5 °C | 0 °C | 8 °C | 10 °C | 12 °C | 15 °C | 17,5 °C |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Vorheizzeit (min) | 162 | 130 | 100 | 59 | 50 | 41 | 30 | 20 |

Diese Werte sollten bei der Installation an das eigene Gebäude angepasst werden.
Eine ausführliche Erklärung der Berechnung mit Beispielrechnungen findet sich in dem Artikel
[Heizsteuerung-Vorheizzeit](heizsteuerung-vorheizzeit.md).

Als Orientierungshilfe sind drei Beispielkurven bekannt:

| Kurventyp | −10 °C | −5 °C | 0 °C | 8 °C | 10 °C | 12 °C | 15 °C | 17,5 °C | Einsatz |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :--- |
| Konservativ (Default) | 162 | 130 | 100 | 59 | 50 | 41 | 30 | 20 | Gut gedämmte Gebäude |
| Mittel | 220 | 180 | 144 | 95 | 85 | 75 | 61 | 50 | Typische Gemeindegebäude |
| Großzügig | 451 | 370 | 297 | 196 | 174 | 154 | 125 | 103 | Träge Heizsysteme / Fußbodenheizung |

Zur Veranschauchlichung hier die Heizkurven in einer Grafik visualisiert:

![Heizkurven](bilder/Heizkurven.png)

## Die richtige Grundtemperatur: Heizversuch

Die Grundtemperatur sollte so gewählt werden, dass die Wände nicht zu stark
auskühlen (sonst wird das Wiederaufheizen lang und teuer), aber auch nicht unnötig
hoch. Der passende Wert lässt sich näherungsweise durch einen Heizversuch ermitteln:

1. Dazu sollte es draußen kalt sein, idealerweise nahe der mittleren
   Außentemperatur der Heizperiode. Man braucht eine Möglichkeit, die Raumtemperatur
   in Schritten von höchstens 15 Minuten aufzuzeichnen (z.B. über ein Wandthermostat)
   und grafisch darzustellen.
2. Die Thermostate auf Frostschutz stellen und den Raum über mehrere Tage auskühlen
   lassen (z.B. von Sonntag nach dem Gottesdienst bis zum folgenden Samstag), dabei
   den Temperaturverlauf aufzeichnen.
3. Rechtzeitig vor der nächsten Nutzung auf die Wohlfühltemperatur aufheizen (nicht
   höher „um schneller aufzuheizen"). In der Aufheizkurve zeigt sich nach einem
   steilen Anstieg (Raumluft) ein Knick zu einer flacheren Kurve: Dort beginnt das
   Aufheizen der Wände. Der Knick liegt typischerweise rund 2 °C unter der
   Wohlfühltemperatur.
4. Für die Grundtemperatur wählt man einen Wert rund 2 °C über der beobachteten
   Auskühltemperatur und prüft Auskühl- und Aufheizverhalten erneut.

Richtig eingestellt wird die Energie fast vollständig in die Erwärmung der Raumluft
investiert, da die Wände über die Woche mit geringem Aufwand auf ihrer
Speichertemperatur gehalten werden.

## Logging und Fehlerdiagnose

Der Heizkalender protokolliert wichtige Vorgänge, um die Heizungssteuerung nachvollziehbar zu machen und bei Problemen die Fehlersuche zu erleichtern. Die Protokollierung erfolgt dabei über das Systemprotokoll der CCU. Die Protokollierung hilft dabei, das Verhalten des Heizkalenders zu überprüfen und mögliche Fehler bei der Konfiguration oder Ausführung zu erkennen.

Insbesondere bei der zeit- und witterungsabhängigen Heizungssteuerung ist es hilfreich, nachvollziehen zu können, welche Termine berücksichtigt werden, wie die Vorheizzeiten berechnet werden und welche Schaltentscheidungen daraus resultieren.

Die Protokolle unterstützen sowohl bei der Inbetriebnahme als auch im laufenden Betrieb. Sie können beispielsweise helfen, eine unpassende Heizkurve, falsch konfigurierte Raumvariablen oder unerwartete Schaltvorgänge zu untersuchen.

Bei der Fehlersuche sollten neben den Protokolleinträgen auch die Raumvariablen, Kalenderzuordnungen und die Einstellungen des jeweiligen Heizsystems überprüft werden.

Das Logging richtet sich insbesondere an Anwender und Entwickler, die das Verhalten des Heizkalenders nachvollziehen und die Konfiguration gezielt optimieren möchten.

Das Logging wird grundsätzlich bei der Installation eingeschaltet. Es ist aber möglich die verschiedenen Log Typen einzeln ein und auszuschalten. Die entsprechenden *boolschen* Variablen sind im allgemeinen auf *Wahr(1)/true* gestellt. Um keine Logs eines Typs auszugeben wird die entsprechende Variable auf *Falsch(0)/false* gesetzt.

| Variable | Bedeutung |
| :--------------- | :--------- |
| HK-Logging | Allgemeine Heizkalender Logs vom Typ `HK-Log`. Diese umfasen zum Beispiel die Ermittlung der Außentemperatur |
| HK1-Logging | Logs vom Typ `HK1-Log` umfassen alle Ausgaben der Terminermittlung über `HK-Skript 1` |
| HK2-Logging | Logs vom Typ `HK2-Log` umfassen alle Ausgaben des Schaltskriptes `HK-Skript 2` |
| HK-LoggingHeizkurvenkontrolle | Ausgabe der Logs vom Typ `HK-LogHeizkurvenkontrolle`. Diese speziellen Log-Einträge erleichtern die Kontrolle der Vorheizzeiten und Temperaturen zu den Terminzeiten. |

Das [`Heizkalender Addon`](#heizkalender-addon)(siehe unten) erleichtert den Zugriff auf alle Protokolle des Heizkalenders und zeigt auch nützliche weitere Informationen aller Einstellungen und vorgenommenen Konfigurationen strukturiert an.

### Erweiterte Protokollierung mit einem  USB-Speicherstick

Das Systemprotokoll ist allerdings vom Volumen begrenzt. Je nach Anzahl der Räume und Aktoren kann es sein, dass nicht mal die Aktivitäten für einen ganzen Tag im Systemprotokoll sichtbar bleiben. Gleichfalls geht das Systemprotokoll verloren, wenn die CCU neu gestartet wird oder abstürzt.

Wird ein USB Stick eingesteckt sorgt das Programm `HK-Systemprotokoll sichern` dafür, dass das Systemprotokoll Wochenweise auf dem USB Stick gespeichert wird. Die Anzahl der Log-Dateien ist durch das Skript auf 30 beschränkt. Ab dem 31 Log wird die älteste Datei gelöscht.
Dieses kleine Programm speichert das aktuelle Systemprotokoll alle 29min in eine Log Datei auf dem USB-Stick.

Ist kein USB Stick installiert, dann führt das Programm `HK-Systemprotokoll sichern` auch keine Operationen aus.

### Messdaten exportieren und auswerten

Neben den Protokollen speichert die CCU3 auch Diagramm-Messwerte (Temperatur, Luftfeuchte etc.) im RRD4J-Format. Diese lassen sich exportieren und extern auswerten, um z.B. Temperaturverläufe über längere Zeiträume zu analysieren oder die Heizkurve zu optimieren.

Anleitung: [Messdaten-Auswertung](messdaten-auswertung.md)

## Warum sollte man die Vorheizzeit kontrollieren und anpassen?

Die Vorheizzeit bestimmt, wie lange vor einem geplanten Termin mit dem Heizen eines Raums begonnen wird. Sie soll so bemessen sein, dass die gewünschte Wohlfühltemperatur möglichst genau zum Nutzungsbeginn erreicht wird. In der Praxis lässt sich das jedoch nicht immer allein durch eine theoretische Berechnung sicherstellen. Jeder Raum und jedes Heizsystem reagiert anders auf die Außentemperatur, die vorhandene Raumtemperatur und die Dauer des Heizbetriebs.

Ist die Vorheizzeit zu lang, wird der Raum bereits beheizt, obwohl er noch nicht genutzt wird. Die gewünschte Temperatur wird möglicherweise deutlich vor Terminbeginn erreicht. Dadurch kann unnötig Energie verbraucht werden. Außerdem kann die Raumtemperatur bis zum Nutzungsbeginn weiter ansteigen, obwohl der Heizbedarf bereits gedeckt ist.

Ist die Vorheizzeit dagegen zu kurz, erreicht der Raum seine Wohlfühltemperatur erst zum Terminbeginn oder sogar erst während der Nutzung. Die Folge sind möglicherweise unzufriedene Nutzer, weil der Raum anfangs noch ungemütlich oder zu kalt ist. Gerade bei Räumen mit Fußbodenheizung, vielen Außenwänden oder großen Fenstern kann das Aufheizen deutlich länger dauern als bei gut gedämmten Räumen mit schnell reagierenden Heizkörpern.

Eine regelmäßige Heizkurvenkontrolle hilft, solche Abweichungen zu erkennen. Sie zeigt, ob die berechneten Vorheizzeiten unter den tatsächlichen Bedingungen des Gebäudes ausreichen oder unnötig lang sind. Auf dieser Grundlage lassen sich die Heizkurve und bei Bedarf die individuellen Einstellungen einzelner Räume gezielt anpassen.

Ziel ist eine möglichst bedarfsgerechte Heizungssteuerung: Die Räume sollen rechtzeitig die gewünschte Wohlfühltemperatur erreichen, ohne unnötig früh beheizt zu werden. Das verbessert den Komfort und hilft, Energie zu sparen.

### Die Heizkurvenkontrolle

Die Heizkurvenkontrolle hilft dabei, die Vorheizzeiten des Heizkalenders zu überprüfen und an die tatsächlichen Gegebenheiten eines Raums anzupassen.

Die Heizkurve legt abhängig von der Außentemperatur die Grundlage für die Berechnung der Vorheizzeit. Der Heizkalender berücksichtigt zusätzlich die aktuelle Raumtemperatur sowie individuelle Einstellungen wie Vorheizzeiten, Offsets und Korrekturfaktoren. Die berechnete Vorheizzeit ist deshalb nicht zwangsläufig bei jedem Termin gleich: Ein bereits warmer Raum benötigt weniger zusätzliche Heizzeit als ein ausgekühlter Raum.

Mit der Heizkurvenkontrolle lässt sich nachvollziehen, wann das Heizen beginnt, wann die Zieltemperatur erreicht wird und wie sich die Raumtemperatur bis zum Terminende entwickelt. So kann überprüft werden, ob ein Raum bei unterschiedlichen Außentemperaturen rechtzeitig seine gewünschte Wohlfühltemperatur erreicht.

Ist ein Raum bei Nutzungsbeginn noch zu kalt, können die Vorheizzeiten angepasst oder raumspezifische Korrekturen vorgenommen werden. Wird die Zieltemperatur dagegen deutlich zu früh erreicht, lassen sich die Werte entsprechend reduzieren. Dabei sollten nicht nur einzelne Termine betrachtet werden. Erst die Auswertung mehrerer Heizvorgänge bei unterschiedlichen Außentemperaturen liefert eine brauchbare Grundlage, um die Einstellungen dauerhaft zu verbessern.

### Das Protokoll der Heizkurvenkontrolle

Die Heizkurvenkontrolle erzeugt Log-Einträge für jeden Raum.

Betrachtet werden zusammenhängende Heizphasen: Überlappende oder unmittelbar aneinander anschließende berechnete Heizintervalle gehören zu einer gemeinsamen Phase. Ein bloßer Wechsel des ausgewählten Termins innerhalb dieser Phase erzeugt keine zusätzlichen Heizbeginn- oder Heizende-Ereignisse. Das Ereignis **Terminende** richtet sich nach dem spätesten Original-Terminende dieser Phase, nicht allein nach dem gerade ausgewählten Termin. Getrennte zukünftige Heizphasen verlängern dieses Ende nicht.

Beim Beginn einer getrennten neuen Heizphase werden die Ereignismerker und die Maximaltemperatur neu begonnen. Auch ein beobachteter Wechsel vom protokollierten Aus-Zustand zum Softwarestatus Ein innerhalb des aktuellen Heizintervalls startet einen neuen Protokollzyklus; das bestätigt nicht die tatsächliche Aktorausführung. Die relativen Minutenangaben beziehen sich weiterhin auf den aktuell ausgewählten relevanten Termin. Wechselt dieser innerhalb einer gemeinsamen Phase, können sich auch die Bezugszeiten ändern. Zusätzlich werden ungefähr stündlich **Raumtemperatur**-Werte protokolliert.

Die Einträge enthalten folgende Ereignisarten und Zusatzinformationen:

- Ereignisart
    - Heizbeginn
    - Terminbeginn
    - Zieltemperatur erreicht
    - Heizende
    - Terminende
    - Raumtemperatur (ungefähr stündlich)
- Zeit relativ zum Terminbeginn
- Außentemperatur bei Heizbeginn
- aktuelle Raumtemperatur zum jeweiligen Ereignis
- bisher erreichte maximale Raumtemperatur zum jeweiligen Ereignis

Der Zeitwert zeigt, wie weit das Ereignis vor oder nach dem Terminbeginn liegt. Negative Werte kennzeichnen Ereignisse vor dem Terminbeginn, positive Werte Ereignisse danach. Der Wert `+0min` entspricht dem Terminbeginn.
Der Eintrag **Zieltemperatur** entsteht, wenn die gewünschte Temperatur erreicht wird. Er kann fehlen, wenn die Zieltemperatur während des überwachten Heizvorgangs nicht erreicht wird. Das ist ein wichtiger Hinweis bei der Auswertung: Fehlt dieser Eintrag, darf nicht einfach angenommen werden, dass die Vorheizzeit passend war.

**Beispiel:**

Hier ein Auszug aus dem Textprotokoll. Alle Zeilen, die nicht zum Heizkurvenprotokoll gehören, wurden entfernt.

```txt
2026-10-20 18:25:30 HK-LogHeizkurvenkontrolle Ju-HuRaum(5)-JuHu Heizbeginn: -64min, Ist: 19.2, Ziel: 20.0, AT: 8.9 (akt=8.9)
2026-10-20 19:00:30 HK-LogHeizkurvenkontrolle Ju-HuRaum(5)-JuHu Zieltemperatur: -29min, Ist: 20.1, Ziel: 20.0, Max.: 20.1
2026-10-20 19:30:30 HK-LogHeizkurvenkontrolle Ju-HuRaum(5)-JuHu Terminbeginn: +0min, Ist: 20.7, Ziel: 20.0, Max.: 20.7
2026-10-20 20:30:30 HK-LogHeizkurvenkontrolle Ju-HuRaum(5)-JuHu Heizende: +60min, Ist: 20.7, Ziel: 20.0, Max.: 20.7
2026-10-20 21:00:30 HK-LogHeizkurvenkontrolle Ju-HuRaum(5)-JuHu Terminende: +90min, Ist: 21.1, Ziel: 20.0, Max.: 21.1
```

Sich im reinen Textprotokoll einen Überblick über einzelne Räume und mehrere Termine zu verschaffen, kann mühsam sein. Das [Heizkalender Addon](#heizkalender-addon) erleichtert die Auswertung, indem es die zugehörigen Log-Einträge übersichtlich aufbereitet.

![Heizkurven](bilder/HeizkurvenKontrolle.png)

Die fünf Einträge zeigen beispielhaft den Ablauf eines Heizvorgangs:

- **Zeile 1: Heizbeginn**
  Bei einer effektiven Außentemperatur von 8,9 °C und einer aktuellen Raumtemperatur von 19,2 °C beginnt das Heizen 64 Minuten vor dem Termin. Die Zieltemperatur beträgt 20 °C. In Klammern wird — sofern die optionale Systemvariable vorhanden ist — der aktuelle Momentanwert (`akt`) angezeigt.

- **Zeile 2: Zieltemperatur**
  Die Zieltemperatur wird 29 Minuten vor Terminbeginn erreicht. Die Vorheizzeit war damit ausreichend. Ob sie auch optimal war, lässt sich besser anhand mehrerer Termine beurteilen.

- **Zeile 3: Terminbeginn**
  Zum Terminbeginn beträgt die Raumtemperatur 20,7 °C. Die Temperatur liegt somit 0,7 °C über dem Zielwert. Das zeigt, dass die Raumtemperatur nach Erreichen der Zieltemperatur noch weiter angestiegen ist.

- **Zeile 4: Heizende**
  Das Heizen endet 60 Minuten nach Terminbeginn, also 30 Minuten vor dem geplanten Terminende. Die bisher erreichte maximale Raumtemperatur beträgt weiterhin 20,7 °C.

- **Zeile 5: Terminende**
  Zum Terminende beträgt die Raumtemperatur noch 21,1 °C und liegt damit weiterhin über der gewünschten Wohlfühltemperatur von 20 °C. Das kann auf die Wärmespeicherung des Raums oder des Heizsystems zurückzuführen sein.

> [!WARNING]
> **Ein Neustart der CCU kann dazu führen, dass Einträge der Heizkurvenkontrolle verändert werden und nicht verlässlich sind. Nach dem Neustart melden Thermostate eine Isttemperatur von 0°C bis ein erster neuer Funkkontakt hergestellt wird. Dies kann die Protokollierung und Berechnung von Schaltzeiten stören. Die Berechnung und Einträge der Heizkurvenprotokolle sollten sich nach einer Stunde sich wieder normalisiert.**

### Wie verschafft man sich schnell einen Überblick, ob die Vorheizzeiten passen?

Auch hier bietet das Heizkalender Addon eine hilfreiche Übersicht. Für eine erste Beurteilung eignet sich insbesondere das Ereignis **Zieltemperatur**. Entscheidend ist dabei der Zeitwert relativ zum Terminbeginn.

Idealerweise wird die Ziel- beziehungsweise Wohlfühltemperatur kurz vor dem Terminbeginn erreicht. In der Praxis ist eine gewisse Abweichung normal. Wie groß sie sein darf, hängt unter anderem vom Raum, vom Heizsystem und von der gewünschten Komfortreserve ab.

- Wird die Zieltemperatur deutlich vor dem Terminbeginn erreicht (großer negativer Zeitwert), könnte die Vorheizzeit zu lang sein.
- Wird die Zieltemperatur kurz vor oder ungefähr zum Terminbeginn erreicht (kleiner negativer oder positiver Zeitwert), ist die Vorheizzeit in der Regel gut abgestimmt.
- Wird die Zieltemperatur erst deutlich nach dem Terminbeginn erreicht (großer positiver Zeitwert), ist die Vorheizzeit wahrscheinlich zu kurz.

**Achtung:** Bei einer ersten Kontrolle sollte zunächst geprüft werden, ob die Zieltemperatur überhaupt in allen Räumen erreicht wird. Wird sie während des überwachten Heizvorgangs nicht erreicht, fehlt der entsprechende Eintrag in der Auswertung. Solche Räume müssen gesondert betrachtet werden, bevor die Vorheizzeiten anhand der übrigen Einträge beurteilt werden.

In der nachfolgenden Abbildung ist zu sehen, dass die Zieltemperatur in den meisten Räumen ungefähr rechtzeitig erreicht wird, häufig 10 bis 30 Minuten vor Terminbeginn. Eine deutliche Ausnahme ist der KiGo-Raum: Dort wird die Wohlfühltemperatur erst 75 Minuten nach Terminbeginn erreicht – also eine Stunde und 15 Minuten zu spät.

![Heizkurven](bilder/HeizkurvenKontrolle2.png)

Der KiGo-Raum liegt unter dem Dach und hat viele Außenwände sowie große Fenster. Für diesen Raum wurden bereits eine zusätzliche Vorheizzeit und ein Korrekturfaktor eingestellt. Die Auswertung zeigt jedoch, dass die bisherigen Korrekturen offenbar noch nicht ausreichen.

In einem solchen Fall sollte zunächst geprüft werden, ob die Einstellungen und die gemessenen Raumtemperaturen plausibel sind. Anschließend kann die Vorheizzeit schrittweise erhöht oder der raumspezifische Korrekturfaktor angepasst werden. Die folgenden Heizvorgänge zeigen dann, ob die Änderung den gewünschten Effekt hat.

Die Heizkurvenkontrolle ist damit kein einmaliger Vorgang, sondern ein Werkzeug zur schrittweisen Optimierung. Besonders nach Änderungen am Heizsystem, an der Gebäudenutzung oder an den Raumeinstellungen lohnt es sich, die Ergebnisse erneut zu überprüfen.

## Globale Einstellungen (Systemvariablen für `HK-Skript 2`)

Diese Systemvariablen gelten global für alle Räume und werden bei der Installation
angelegt.

**Alle diese Werte lassen sich im Programm `HeizkalenderInstallation.exe` einfach anpassen.**

Die folgenden Werte haben sich in der Praxis bewährt.

| Variable | Bedeutung | Wert/Empfehlung | Beschreibung |
| :--- | :--- | :--- | :--- |
| `HK2-Grundtemperatur` | Temperatur außerhalb der Nutzungszeit | **16 °C**|Nicht zu niedrig, sonst kühlen die Wände aus; einzelne Räume können abweichen)<br>Eine abweichende Grundtemperatur kann je Raum individuell eingestellt werden. |
| `HK2-A.Temp.Grenze` | Grenze für neue Heizphasen (H und HS) | **19–20 °C** | Erreicht oder überschreitet die gemittelte Außentemperatur die Grenze, entfällt die neue Heizphase. Für einen [Heiztest bei warmer Witterung](schnellstart.md#heiztest-bei-warmer-witterung) die Grenze bei Bedarf vorübergehend erhöhen. |
| `HK2-Hand-Grundtemp` | Nächtliche Rückstellung auf Grundtemperatur um 01:00 Uhr | **Wahr (1) / True**|Thermostate, die nicht auf Grundtemperatur stehen, werden zurückgestellt (außer in einer aktiven Heizphase). Das gilt auch für Schaltungen. Ist der Schalter *Falsch (0)/False* bleiben alle Schaltungen und Thermostate unverändert.|
| `HK2-Hand-Temp` | Manuelle Temperatur hat beim Terminende Vorrang | **Falsch (0) / False**|Ist der Schalter *Falsch (0) / False* wird eine manuell eingestellte Temperatur nicht beibehalten und die Grundtemperatur eingestellt. Ist der Schalter *Wahr (1) / True*, wird eine manuell abweichende Temperatur von Thermostaten beibehalten. |
| `HK2-VorzeitAus` | Globale Minuten, um die vor Terminende abgeschaltet wird | **0**|Besser je Raum einstellen; nicht gleichzeitig mit der raumbezogenen VorzeitAus nutzen (beide Werte addieren sich). Das vorzeitige Heizende kann besser je Raum individuell gesteuert werden. Dieser Wert gilt nur für Heizvorgänge, nicht beim reinen Schalten.<br>**Dieser Wert sollte nicht verwendet werden er existiert nur noch aus Gründen der Rückwärtskompatibilität.** |
| `HK2-Kurvenversatz` | Gibt einen globalen Einschalt-Offset an | **0**|Minuten vor Terminbeginn und ist das Gegenstück zu `HK2-VorzeitAus`.  Das vorgezogene Heizbeginn kann besser je Raum individuell gesteuert werden. Dieser Wert gilt nur für Heizvorgänge, nicht beim reinen Schalten.<br>**Dieser Wert sollte nicht verwendet werden er existiert nur noch aus Gründen der Rückwärtskompatibilität.** |

## Einstellungen für `HK-Skript 1` (Termineinlesen)

| Variable | Bedeutung |
| :--- | :--- |
| `HK1-Vorlaufzeit` | Optional. Zeithorizont für die Terminabfrage in Minuten: wie weit in die Zukunft schaut `HK-Skript 1` beim Lesen des Kalenders. Default: 720 min (12 Stunden). Wird die Variable nicht angelegt, bleibt der Defaultwert aktiv. Sinnvolle Werte: 60 bis 1380 (23 Stunden). |

## Unterstützte Homematic-Geräte

Leider haben die unterschiedlichen Generationen von Heizkörperthermostaten und Temperatursensoren unterschiedliche Kanäle und Datenpunkte. Der Heizkalender muss dazu wissen, mit welcher Gerätegeneration er es zu tun hat.

Die Kennung in der Raum-Systemvariablen (Feld `Heiztyp`) bestimmt, welcher Datenpunkt des
Aktors angesprochen wird. Die konkrete Kanalnummer legt der Administrator bei der
Aktor-Zuordnung selbst fest (als Teil der Aktor-Adresse); die Spalte „Kanal" nennt
den dabei üblichen Kanal. Die Kanalnummer ist nur in der CCU3 relevant; der Name des
Datenpunktes ist entscheidend:

| Kennung | Kanal | Gerätetyp | Datenpunkt |
| :--- | :--- | :--- | :--- |
| `IP` | 1 | IP-Thermostate (z.B. BWTH_V1/V2, TRV-/V1–V4, WTH-/2\_V1) | `SET_POINT_TEMPERATURE` |
| `RT` | 4 | Klassik HM-CC-RT-DN | `SET_TEMPERATURE` |
| `TC` | 2 | Klassik HM-CC-TC | `SETPOINT` |
| `IT` | 2 | Klassik HM-TC-IT-WM-W-EU | `SET_TEMPERATURE` |
| `SW` | 1 (oder 1+2) | Schalt-Aktoren (z.B. HM-LC-Sw1-FM, HM-LC-Sw2-FM) | `STATE` |

Innerhalb einer zu schaltenden Gruppe müssen alle Aktoren der gleichen Serie (Klassik
oder IP) angehören. Nebenräume (Flure, WCs), die nur auf konstanter Grundtemperatur
bleiben sollen, benötigen keinen steuerbaren Thermostat: am Ventil entspricht der
Skalenwert 2 (Symbol Schneeflocke) üblicherweise 16 °C.

Eine aktuelle vollständige Geräteübersicht mit Kanalnummern findet sich in der [Homematic-IP-Gerätedokumentation](https://homematic-ip.com/sites/default/files/downloads/hmip_device_documentation.pdf).

### Räume mit mehreren Heizkörperthermostaten (Homematic-Heizgruppe)

Befinden sich in einem Raum mehrere Heizkörperthermostate (z.B. zwei HmIP-eTRV-2),
werden diese über eine **Homematic-Heizgruppe** (Gerätetyp `HmIP-HEATING` in der CCU)
zusammengefasst werden. Der Heizkalender steuert dann nur die Heizgruppe: ein
Schreibzugriff auf den Datenpunkt `SET_POINT_TEMPERATURE` der Gruppe wird von der CCU
automatisch an alle Thermostate in der Gruppe weitergeleitet.

**Es wird dringend empfohlen Heizgruppen zu nutzen, wenn mehrere Thermostate in einem Raum vorhanden sind. Oft empfiehlt es sich auch einen zusätzlichen Temperatursensor in der Gruppe zu nutzen.**

Die reine Steuerung von Thermostaten ist möglich, aber ungenau, weil die Isttemperatur am Thermostat (nahe des Heizkörpers) gemessen wird und nicht an einer Heizkörper abgewendeten Stelle. Zusätzlich steuer ein Temperatursensor in einer Heizgruppe alle Thermostate eines Raumes auf einmal an. Das erleichtert auch die manuelle Bedienung.

**Voraussetzung für eine Heizgruppe:** Alle Thermostate der Gruppe müssen vom Typ Homematic IP sein. Ist
ein älterer Klassik-Sensor im Spiel, ist die Kopplung aufwändiger (direkte Verbindungen
müssen manuell eingerichtet werden, die CCU übernimmt das nicht automatisch).

#### Einrichtung einer Heizgruppe in der CCU:

1. In der CCU-WebUI unter „Geräte" eine neue Heizgruppe vom Typ `HmIP-HEATING` anlegen
   und die betreffenden Thermostate hinzufügen.
2. Einen Temperatursensor als Referenzsensor der Gruppe zuweisen (empfohlen: ein
   wandmontierter Sensor, nicht der Sensor am Thermostatventil selbst).
3. **Heizgruppe auf manuellen Modus setzen:** Im Skript-Testen der CCU das Tool
   `Tool-Heizgruppen Modus zurücksetzen.hsc` ausführen. Es setzt `CONTROL_MODE=1` auf
   der Gruppenadresse; die Heizgruppe überträgt diesen Modus automatisch auf alle
   zugehörigen Thermostate. Im manuellen Modus überschreibt der Heizkalender die
   Solltemperatur zuverlässig; im Auto-Modus könnte das Wochenprogramm des Thermostats
   Vorrang bekommen.

**Sonderfall nach Firmware-Update:** In seltenen Fällen kann ein Thermostat nach einem
Firmware-Update den Gruppenmodus nicht übernehmen und auf Auto stehen, obwohl die Gruppe
auf Manuell gesetzt ist. In diesem Fall das Tool `Tool-Heizgruppen eTRV Modus setzen.hsc`
ausführen: Es setzt `CONTROL_MODE` direkt auf den Einzelthermostaten und korrigiert so
den Zustand. Danach genügt wieder das normale Tool für den Regelbetrieb.

#### Konfiguration im Heizkalender

Anmerkung: Die `HeizkalenderInstallation.exe`erlaubt eine einfache Zuordnung von Raum und zugehöriger Heizgruppe oder Thermostat.

Die Zuordnung erfolgt in der Raum-Systemvariablen. Die Heizgruppe als Aktor eingetragen, mit Heiztyp `IP` und
Kanal 1:

```text
0;H;IP;21/16;60;0;EG-Kinder-Raum INT0000001:1
                              ↑
              Adresse der Homematic-Heizgruppe, Kanal 1
```

Die Adresse der Heizgruppe (`INT0000001` o.ä.) lässt sich in der CCU-WebUI unter den
Geräteeigenschaften der Heizgruppe ablesen.

Die `HeizkalenderInstallation.exe` übernimmt die Adresse, wenn der Raum dort entsprechend konfiguriert wird.

#### Schaltaktor (Therme)

Soll gleichzeitig ein Schaltaktor (z.B. für das Ventil an
der Therme) gesteuert werden, empfiehlt sich ein separates CCU-Programm nach folgendem
Muster: „Wenn Solltemperatur der Heizgruppe ungleich Grundtemperatur, Schaltaktor ein,
sonst aus." Diesen Aktor **nicht** über den Heizkalender (Modus Heizen+Schalten)
steuern: der Heizkalender kennt dann keine Thermostate mehr und die Vorheizlogik
entfällt.

## Zusammenspiel von `HK-Skript 1` und `HK-Skript 2`

Die Verbindung von Kalender und Schaltvorgang erfolgt über eine Systemvariable `HK1-Schaltliste`.

Diese Variable ist die interne Schnittstelle zwischen `HK-Skript 1` und `HK-Skript 2` und wird
von den Skripten automatisch befüllt und ausgelesen. Sie sollte **niemals manuell
verändert werden**. Das Format ist dokumentiert, damit Fehlermeldungen im Log
besser verstanden werden können. Die vollständige Feldbeschreibung findet sich in der
[Entwickler-Dokumentation](entwickler.md#hk1-schaltliste).

`HK-Skript 1` liest die Kalenderressource und übernimmt Termine innerhalb des konfigurierten Vorlaufs, standardmäßig 12 Stunden. Abgelaufene Termine bleiben grundsätzlich 30 Minuten erhalten. Ein negatives raumbezogenes `VorzeitAus` verlängert diese Aufbewahrung um den größten konfigurierten Nachlauf, damit ein späteres Ausschalten noch verarbeitet werden kann. Das ist keine zusätzliche Heizzeit durch die Aufbewahrung selbst.
`HK-Skript 2` berechnet aus `HK1-Schaltliste` die Heiz- und Schaltzeiten und schreibt `HK2-Schaltliste`. `HK-Skript 3` liest diese zweite Liste und steuert die Aktoren.

Beispiele:

- `4;2026-10-14 18:30:00;2026-10-14 20:30:00;-2;S;`: Ressource 4, 14.10.2026 18:30 Uhr bis 20:30 Uhr, dauerhaft einschalten (`-2` = `#EIN#`), Schalt-Modus. `-1` bedeutet `#AUS#`, `-3` bedeutet RESET.
- `18;2026-10-14 18:30:00;2026-10-14 20:30:00;0;S;`: Ressource 18, gleicher Zeitraum, normal einschalten, Schalt-Modus.
- `16;2026-10-14 18:30:00;2026-10-14 20:30:00;0;H;`: Ressource 16, gleicher Zeitraum, heizen. Skript 2 berechnet Vorlaufzeit und Zieltemperatur aus der Raum-Systemvariablen; Skript 3 setzt die Steuerung um.

Das abschließende Semikolon nach dem Modus gehört zu jedem Eintrag und trennt ihn vom nächsten Ressourcenfeld.

## Sonderbefehle in Terminen

Mit Sonderbefehlen lassen sich Heizung und Schaltung für einzelne Termine beeinflussen. In welches Feld Du den Befehl einträgst, hängt vom Kalender und der verwendeten Variante von Skript 1 ab.

So lässt sich das Heizverhalten eines einzelnen Termins individuell steuern. Die entsprechenden Befehle werden in `#...#` eingeschlossen. Groß- und Kleinschreibung spielt keine Rolle.

Diese Sonderbefehle können eine Heizung dauerhaft ein oder dauerhaft ausschalten (Urlaubsbetrieb). Es ist auch möglich einen Termin zu planen, also den Raum zu reservieren ohne die Heizung oder Schaltung zu aktivieren. (siehe unten)

!!! warning "Sonderbefehle mit Bedacht verwenden"

    Sonderbefehle greifen in die reguläre Heizungs- und Schaltsteuerung ein
    und sollten daher nur in begründeten Ausnahmefällen verwendet werden.
    Dies gilt insbesondere für individuelle Temperaturvorgaben sowie
    Befehle zum dauerhaften Ein- und Ausschalten.

    Bei überlappenden Heizphasen bestimmt der zuerst gestartete Heizvorgang
    die Solltemperatur für die gesamte zusammenhängende Heizphase.
    Nachfolgende Temperaturvorgaben werden nicht wirksam. Durch die
    berechneten Vorheizzeiten können sich Heizphasen auch dann
    überschneiden, wenn sich die Termine im Kalender nicht überschneiden.

    Bei Raumgruppen gelten Sonderbefehle zudem für sämtliche zugeordneten
    Räume.

    Die Sonderbefehle `#NH#` und `#NS#` zur Unterdrückung der Heizung
    bzw. Schaltung sind dagegen für die reguläre Terminplanung geeignet.

    Beachte hierzu auch die Erläuterungen unter
    [Temperaturvorgaben bei überlappenden Heizphasen](#temperaturvorgaben-bei-uberlappenden-heizphasen).

!!! info "ChurchTools: Sonderbefehle optional sperren"

    Mit der optionalen Logik-Systemvariable
    [`HK1-Sonderbefehle-Sperren`](entwickler.md#hk1-sonderbefehle-sperren) lässt
    sich die gesamte Auswertung für das ChurchTools-Abrufskript deaktivieren.
    Wahr bedeutet „Gesperrt“; Falsch oder eine fehlende Variable lassen das
    bisherige Verhalten unverändert. Ein vorhandener Installationspräfix gehört
    auch vor diesen Variablennamen.

    Bei aktiver Sperre werden alle Termine als normale Buchungen behandelt.
    Auch `#NH#` und `#NS#` verhindern dann keine Beheizung mehr. Die Sperre hebt
    bereits bestehende Dauerzustände nicht auf und verändert keine Zugriffsrechte.

    Das manuelle ChurchTools-Init-Skript legt die Variable mit Wahr an; vorhandene
    Werte bleiben erhalten. Der Windows-Installer legt sie nicht an. Die anderen
    Kalenderabrufskripte werden durch diese Variable nicht verändert.

| Befehl | Wirkung |
| :--- | :--- |
| `#EIN#` | Dauerhaft an |
| `#AUS#` | Dauerhaft aus |
| `#RESET#` / `#NORMAL#` | Hebt ein vorheriges `#EIN#`/`#AUS#` wieder auf ud aktiviert das normale Schaltungsverhalten |
| `#GT#` | Wohlfühltemperatur ignorieren, stattdessen die Grundtemperatur schalten |
| `#NS#` / `#NH#` | Nicht schalten / nicht heizen: der Termin wird nicht in die Schaltliste aufgenommen |
| `#<Zahl>...#` | Temperaturvorgabe, auch mit Nachkommastellen. Der ChurchTools-Adapter akzeptiert vor Formatierung strikt $0 < T < 30$ Grad; genau 0 und 30 werden nicht als Temperaturvorgabe übernommen. Gerätegrenzen und Rundung gelten zusätzlich. |

**Bei `#EIN#`, `#AUS#` und `#RESET#`/`#NORMAL#` spielt das Terminende keine Rolle. Skript 3 verarbeitet den Befehl im offenen Zeitfenster von 160 Sekunden vor bis 160 Sekunden nach dem Terminstart.** Die tatsächliche Ausführung hängt vom Skriptlauf ab und kann vor oder nach dem Start liegen. Ein ausgefallener oder verspäteter Lauf kann den Befehl vollständig verpassen; eine Nachholung ist nicht implementiert.

Für Temperaturbeispiele wird der Dezimalpunkt verwendet, etwa `#20.5#`. In den hier ausgeführten Prüfläufen wurde die Verarbeitung des Dezimalkommas nicht adapterübergreifend getestet. Die oben genannten Grenzen beziehen sich auf die Eingabe vor Rundung, nicht allein auf die Fähigkeiten des Aktors.

**Anwendungsbeispiel `#NS#`/`#NH#`:** Reinigt eine Firma die Räume, soll die
Ressource als belegt gelten, aber nicht geheizt werden. Mit `#NS#` oder `#NH#`
entscheidet `HK-Skript 1`, dass dieser Termin nicht in die Schaltliste kommt.

**Wo stehen die Sonderbefehle?**

- **ChurchDesk:** in den „Internen Notizen" des Termins (nicht in der öffentlichen
  Beschreibung, sonst wären sie für alle sichtbar).
- **ChurchTools-API:** Der Sonderbefehl kann wahlweise in den Titel, den Untertitel oder die Beschreibung des Termins eingetragen werden. Pro Termin kann nur einen Sonderbefehl benutzt werden. Die Auswertung erfolgt, wenn die optionale Sperrvariable fehlt oder auf „Falsch“ steht.
- **iCal, Google:** Hier werden Sonderbefehle in der
  Terminbeschreibung bzw. im Titel ausgewertet, abhängig von der jeweiligen
  Skript-1-Variante.

> [!WARNING]
> **Wird mit einem Termineintrag eine Gruppe von Räumen geschaltet (Saal, Foyer, WCS) dann gilt ein Sonderbefehl für diese gesamte Gruppe. `#AUS#` und `#EIN#` deaktivieren oder aktivieren alle  zugeordneten Räume.**
>
> **Das gilt auch für Temperatur Befehle. #21# setzt die Raumtemperatur von 21 Grad für alle Räume auch wenn unterschiedliche Grund- und Wohlfühltemperaturen für diese Räume definiert sind.**

### Temperaturvorgaben bei überlappenden Heizphasen

Bei mehreren Terminen für denselben Raum bestimmt der Heizvorgang, der zuerst startet, die Solltemperatur für die gesamte zusammenhängende Heizphase. Maßgeblich sind der berechnete Heizbeginn und das Heizende jedes Termins. Durch das Vorheizen können sich die Heizphasen auch dann überschneiden, wenn die Termine im Kalender zeitlich getrennt sind.

Läuft die Heizung bereits mit der üblichen Wohlfühltemperatur, bleibt diese eingestellt, auch wenn für einen hinzukommenden Termin beispielsweise `#22#` eingetragen ist. Startet dagegen der Heizvorgang für den Termin mit `#22#` zuerst, bleiben 22 °C auch für die nachfolgenden überlappenden Heizphasen eingestellt. Das gilt auch dann, wenn der Termin mit der Temperaturvorgabe bereits beendet ist und ein weiterer Termin den Raum noch in seiner Heizphase hält.

## Laufende Schaltlistenprüfung

Unabhängig von der Nachtschaltung prüft `HK-Skript 3` bei jedem Lauf die Räume aus `HK2-HKG-Liste`. Für Räume im normalen Schaltzustand Ein (Status 1) wird geprüft, ob ein passender aktiver Listeneintrag vorhanden war. Fehlt er, etwa nach Terminlöschung oder verpasstem Ausschaltzeitpunkt, setzt die Auffanglogik den Raum auf Aus und steuert die Aktoren entsprechend an.

Die Schaltlistenprüfung ist das Gegenstück zur Nachtschaltung: sie greift sofort im laufenden Betrieb, während die
Nachtschaltung als nächtliche Generalabsicherung dient.

Dauer-Aus und Dauer-Ein (Status 2 beziehungsweise 3) werden durch diese normale Auffangbedingung nicht wie Status 1 behandelt. Ein verpasstes RESET wird dadurch nicht automatisch nachgeholt.

## Nachtschaltung

Eine optionale Nachtschaltung soll verhindern, dass Heizungen manuell eingeschaltet werden und eingeschaltet bleiben.

Würde eine Heizung manuell eingeschaltet werden und der Nutzer vergisst das Ausschalten, dann hätte dies zur Folge, das die Heizung bis zum nächsten programmierten Schalttermin angeschaltet bleibt.

Ist `HK2-Hand-Grundtemp` auf `true` gesetzt, führt Skript 3 im Zeitfenster um 01:00 Uhr die Nachtschaltung aus:

- Eine normale aktive Heizphase (Status 1) wird dabei übersprungen.
- Bei Status 0 oder Dauer-Aus (Status 2) wird die konfigurierte Grundtemperatur beziehungsweise Aus angesteuert.
- Dauer-Ein (Status 3) bleibt als dauerhafter Zustand berücksichtigt: Zieltemperatur beziehungsweise Ein wird angesteuert.
- Im Modus HS werden die Schaltobjekte ab Feld 7 angesteuert. Feld 6 ist die Temperaturquelle.

Die Nachtschaltung wertet jeden Raum einzeln aus. Verwenden mehrere Räume denselben Schaltaktor, kann die Nachtschaltung ihn ausschalten, obwohl ein anderer Raum ihn weiter benötigt.

Die Prüfung und das Schalten erfolgen direkt am Aktor auf der CCU, nicht nur in
der Systemvariablen.

Die Nachtschaltung gleicht die Aktoren mit diesen Zuständen ab. Sie ist keine Garantie gegen jedes dauerhafte Heizen, etwa nach einem verpassten RESET oder einem nicht erreichbaren Aktor.

| Systemvariable | Bedeutung |
| :--- | :--- |
| `HK2-Hand-Grundtemp` | `true`: Nachtschaltung aktiv; `false`: deaktiviert |

**Wir raten dringend dazu die Nachtschaltung einzuschalten!**

## Heizkalender Addon

Das Heizkalender Addon stellt eine Weboberfläche auf der CCU bereit, über die der
laufende Betrieb beobachtet und konfiguriert werden kann (Raumübersicht, Heizkurvenkontrolle,
Einstellungen, HK-Log, Sysog, Systemvariablen).

Das Addon wird wie andere Zusatzsoftware auf der CCU über die *Einstellungen -> Systemsteurung -> Zusatzsoftware* installiert.

Das Addon bietet einen permanenten Zugriff auf alle wichtigen Informationen des Heizkalenders auch ohne das man sich an der CCU anmeldet. Das Addon kann direkt über die Seite *https://\<URL der CCU\>/addons/heizkalender* aufgerufen werden.
Dies funktioniert auch beim Einsatz Fernzugriffsoftware der CloudMatic über *https://\<CloudMatic Id\>.meine-homematic.de/addons/heizkalender/*

Die vollständige Beschreibung der Funktionen und Seiten findet sich im
[Addon-Anwenderhandbuch](../addon/anwenderhandbuch.md).

## Allgemeinde Informationen zum Betrieb

Nach einem CCU-Neustart wurden Raumtemperaturen von 0 °C beobachtet, bevor wieder nutzbare Sensordaten vorlagen. Skript 2 behandelt den Wert 0 °C als nicht verfügbaren Messwert; eine echte Nullmessung wird nicht davon unterschieden.

Ist bereits ein Schaltlisteneintrag vorhanden, bleibt er unverändert erhalten. Ohne vorhandenen Eintrag wartet Skript 2 bei 0 °C während der ersten 60 Minuten Betriebssystemlaufzeit mit der Neuberechnung. Ab 3600 Sekunden wird stattdessen mit dem Maximum aus Grund- und Außentemperatur gerechnet und eine Temperaturstörung protokolliert. Gleichzeitig löst Skript 2 den Alarm `HK-Alarm-Temperaturabfrage` aus und gibt den Namen des betroffenen Raums an. Sind mehrere Räume betroffen, zeigt der Alarm nur den zuletzt geprüften Raum mit fehlendem Messwert an.

Bei Abruffehler, leerem ersten Ausgabefeld oder einem nicht positiven Konvertierungsergebnis wird die Neuberechnung weiterhin verschoben. Die Laufzeit wird bei Bedarf einmal pro Skriptlauf aus `/proc/uptime` gelesen. Ein alleiniger ReGa-Neustart wird damit nicht erkannt.

Das erste durch ein Leerzeichen getrennte Feld enthält die Kernellaufzeit in Sekunden. Es wird direkt mit `ToFloat()` umgewandelt; Nachkommastellen müssen für den Vergleich mit 3600 Sekunden nicht abgeschnitten werden. Das Skript erwartet das reguläre Zahlenformat der Kerneldatei und prüft den Text nicht zusätzlich Zeichen für Zeichen. Eine vollständige Prüfung beliebig beschädigter Zahlenstrings ist nicht vorgesehen.

Eine Temperatur ungleich 0 °C wird auch in der ersten Stunde normal verarbeitet. Sobald nutzbare Messwerte vorliegen, verwendet die normale Neuberechnung wieder diese Werte. Bereits begonnene Heizphasen werden jedoch wie bisher gesondert übernommen; ein sofortiges Abbrechen nach einer neuen Messung wird nicht zugesagt. Die einstündige Startphase ist eine festgelegte Wartefrist, keine Garantie für die Wiederanmeldung aller Geräte.
