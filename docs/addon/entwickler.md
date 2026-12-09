# Heizkalender Addon: Entwicklerdokumentation

## Überblick

Das Heizkalender Addon ist ein reines Weboberflächen-Addon ohne eigenen Daemon. Es liefert CGI-Scripte, die auf der CCU laufen und Daten über die HomeMatic ReGa-API sowie direkt aus dem Dateisystem lesen.

Die Oberfläche ist grundlegend responsiv gestaltet (Navigation bricht um, Tabellen scrollen horizontal). Eine vollständige Optimierung für Mobilgeräte ist nicht angestrebt, da die breiten Datentabellen auf kleinen Displays immer eine horizontale Scrollmöglichkeit erfordern.

Referenz für das allgemeine CCU-Addon-Format: [ccu-addon-howto](https://github.com/homematic-community/ccu-addon-howto)

---

## Verzeichnisstruktur

```txt
Addon/
  build.sh                         Build-Skript
  src/
    VERSION                        Versionsnummer (z.B. 0.1.0)
    update_script                  Installations-/Update-Script (Shell)
    rc.d/
      heizkalender                 rc.d-Script (start/stop/info/uninstall)
    heizkalender/
      www/
        index.cgi                  Raumübersicht
        index.js                   Gemeinsames Auf-/Zuklappen der Termindetails
        hkkurve.cgi                Heizkurvenkontrolle
        hkrechner.cgi              Vorheizzeit-Rechner
        hkrechner.js               Berechnungslogik und Canvas-Visualisierungen (clientseitig)
        hkrechner.css              Styles für den Vorheizzeit-Rechner
        hklog.cgi                  HK-Log (USB-Stick-Archiv)
        hklogdownload.cgi          HK-Log-Datei-Download
        syslog.cgi                 Syslog (/var/log/messages)
        sysvars.cgi                Systemvariablen-Übersicht
        hkconfig.cgi               Grundeinstellungen
        update_check.cgi           Versionsabruf (VERSION aus dem main-Branch)
        heizkalender.css           Eigenes Stylesheet
        hkalerts.tcl              Gemeinsame Warn- und Hinweisblöcke
        hkalerts-data.tcl         Lesende ReGa-Abfrage der Alarmvariablen
        hk-logo-200.png            Logo (Navigation)
        hk-logo-50.png             Logo (CCU-Zusatzsoftware-Seite)
        favicon.ico                Favicon
        favicon-16x16.png          Favicon 16x16
        favicon-32x32.png          Favicon 32x32
        apple-touch-icon.png       Apple Touch Icon
        android-chrome-192x192.png Android-Icon 192x192
        android-chrome-512x512.png Android-Icon 512x512
        site.webmanifest           Web-App-Manifest
  build/                           Ausgabeverzeichnis (per .gitignore ausgeschlossen)
```

**Auf der CCU** wird das Addon unter `/usr/local/addons/heizkalender/` installiert. Die Webinhalte sind über einen Symlink unter `/usr/local/etc/config/addons/www/heizkalender` erreichbar und damit im Browser unter `/addons/heizkalender/` verfügbar.

---

## Gemeinsame Alarm- und Hinweisblöcke

Ab 0.13.0 binden alle sieben HTML-CGIs `hkalerts.tcl` relativ zum eigenen
Skriptpfad ein und geben `hk_alerts_render` unmittelbar nach der Navigation aus.
Download- und Versionsabruf-Endpunkte erhalten keinen HTML-Warnblock.

`hkalerts-data.tcl` liefert über `hk_alerts_read` die Namen und Beschreibungen gesetzter Alarmvariablen. Die ReGa-Abfrage liest den eingestellten `HK-Addon-Prefix` selbst aus und berücksichtigt die dazu passenden binären Alarmvariablen mit den Namenspräfixen `HK-`, `HK1-`, `HK2-` und `HK3-`.
Unabhängig vom eingestellten `HK-Addon-Prefix` enthält die Liste auch alle ausgelösten Systemalarme, deren Name mit `WatchDog:` beginnt. Normale Logikvariablen und Geräte-Servicemeldungen bleiben unberücksichtigt.

**Bekannte WatchDog-Alarme (OpenCCU) **

| Typ / Kategorie | WatchDog-Alarm | Bedeutung / Auslöser |
| :--- | :--- | :--- |
| **Dienste & Prozesse** | `WatchDog: crond-restart` | Zeitsteuerungs-Dienst (*crond*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: dbus-restart` | Systembus-Dienst (*dbus*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: hmipserver-restart` | Homematic IP Server (*HMIPServer*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: hs485d-restart` | Wired-Daemon (*hs485d*) für Homematic Wired wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: irqbalance-restart` | Dienst zur Interrupt-Verteilung (*irqbalance*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: klogd-restart` | Kernel-Logging-Dienst (*klogd*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: lighttpd-restart` | Webserver (*lighttpd*) der WebUI wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: multimacd-restart` | Multiplexer-Daemon (*multimacd*) für gemeinsame Funkmodul-Nutzung wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: regahss-restart` | Logikschicht (*ReGaHss*) ist abgestürzt oder hat nicht mehr reagiert und wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: rfd-restart` | Funk-Daemon (*rfd*) für klassisches Homematic (BidCoS-RF) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: rngd-restart` | Zufallszahlengenerator-Dienst (*rngd*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: ssdpd-restart` | UPnP-Erkennungsdienst (*ssdpd*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: syslogd-restart` | System-Logging-Dienst (*syslogd*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: tailscaled-restart` | Tailscale-VPN-Dienst (*tailscaled*) wurde neu gestartet. |
| **Dienste & Prozesse** | `WatchDog: udevd-restart` | Geräteverwaltungs-Dienst (*udevd*) wurde neu gestartet. |
| **Hardware & Strom** | `WatchDog: high-temp` | CPU- oder Systemtemperatur hat den kritischen Schwellenwert überschritten. |
| **Hardware & Strom** | `WatchDog: rpi-rf-mod` | Funkmodul (*RPI-RF-MOD* / *HmIP-RFUSB*) nicht erkannt oder Kommunikationsfehler. |
| **Hardware & Strom** | `WatchDog: under-voltage` | Unterspannung erkannt (meist zu schwaches Netzteil oder defektes Kabel am Raspberry Pi). |
| **Hardware & Strom** | `WatchDog: usb3-gpio` | Gerät an einem blauen USB-3.0-Port (Raspberry Pi 4) stört das GPIO-Funkmodul. |
| **Netzwerk & Internet** | `WatchDog: eth0-carrier` | Netzwerkkabel getrennt oder Link-Verlust am Ethernet-Anschluss (`eth0`). |
| **Netzwerk & Internet** | `WatchDog: hb-rf-eth-connection` | Netzwerkverbindung zur abgesetzten Funkmodul-Platine *HB-RF-ETH* unterbrochen. |
| **Netzwerk & Internet** | `WatchDog: no-internet` | Keine Internetverbindung über mehrere Prüfzyklen hinweg erreichbar. |
| **Netzwerk & Internet** | `WatchDog: wlan0-carrier` | WLAN-Verbindung (`wlan0`) abgebrochen. |
| **Sicherheit** | `WatchDog: port-forwarding` | Unsichere Portweiterleitung aus dem Internet direkt auf die OpenCCU erkannt. |
| **Speicher & System** | `WatchDog: bad-blocks` | Defekte Speicherblöcke auf der SD-Karte oder dem Datenträger erkannt. |
| **Speicher & System** | `WatchDog: cpu-usage` | CPU-Auslastung über längere Zeit extrem hoch. |
| **Speicher & System** | `WatchDog: disk-space` | Freier Speicherplatz auf `/usr/local` oder im Root-Dateisystem wird knapp. |
| **Speicher & System** | `WatchDog: emmc-wear` | Verschleißgrenze (Wear Leveling > 90 %) des internen eMMC-Speichers erreicht. |
| **Speicher & System** | `WatchDog: memory-usage` | Arbeitsspeicher (RAM) dauerhaft stark ausgelastet. |
| **Speicher & System** | `WatchDog: unclean-shutdown` | System wurde beim letzten Mal nicht sauber heruntergefahren (z. B. Stromausfall). |
| **Speicher & System** | `WatchDog: usb-ro` | Angeschlossener USB-Speicherstick ist wegen Fehlern nur noch lesbar (*read-only*). |
| **Speicher & System** | `WatchDog: userfs-ro` | Benutzer-Dateisystem (`/usr/local`) wurde wegen Dateisystemfehlern auf *nur-lesen* gesetzt. |


Die Logseiten laden `tclrega.so` erst bei Bedarf. Bereits vorhandene ReGa-Befehle bleiben erhalten.

Das Datenprotokoll besitzt eindeutige Start- und Endmarkierungen. Prozentzeichen,
Tabulatoren, Zeilenumbrüche und geschweifte Klammern werden vor der Ausgabe
kodiert und in Tcl genau einmal dekodiert. Der äußere ReGa-STDOUT-Block wird
mit Tiefenzählung ausgewertet. Eine fehlerhafte Antwort wird nicht als leere
Alarmliste behandelt: Der Wrapper zeigt einen generischen blauen Hinweis ohne
Rohfehlermeldung.

Native ReGa-Ausgaben auf der CCU verwenden CRLF-Zeilenenden. Der Reader
normalisiert diese Protokoll-Zeilenenden vor der Markerprüfung. Kodierte
Zeilenumbrüche in Meldungstexten bleiben davon unberührt.

`hk_alerts_html` maskiert Namen und Meldungen vor der HTML-Ausgabe. Deutsche
Umlaute und ß werden dabei als ASCII-HTML-Entities ausgegeben; gespeicherte
Alarmtexte bleiben unverändert. Rohe Entity-Texte werden weiterhin maskiert,
bereits erzeugte Entities nicht erneut. Jede gesetzte
Variable erhält eine eigene kompakte Warnbox mit 4-Pixel-Rundungen. Eine feste Zuordnung
liefert die Titel der drei bekannten Alarmbereiche; unbekannte Namen werden
weiterhin maskiert ausgegeben. Bei leerer Liste entfallen alle Boxen.
Die Symbole sind ASCII-basierte Inline-SVGs, die
Gestaltung liegt in `heizkalender.css`. Es gibt keine Quittierung, automatische
Aktualisierung, neue JavaScript-Funktion oder zusätzliche Hintergrundkomponente.

`hk_note_html` maskiert Rohtext. `hk_note_trusted_html` ist ausschließlich für
feste, bereits sicher formatierte Seitenhinweise mit Links und Hervorhebungen
vorgesehen. Externe Werte müssen dort vorher maskiert sein; bereits formatierte
HTML-Ausgaben dürfen nicht nochmals als Rohtext escaped werden. Die bisherigen
Seitenhinweise behalten ihre alte Farbgebung und linke Markierung ohne
vollständige Umrandung; SVG-(i) und kleine Rundungen kommen hinzu.

`index.cgi` liest die optionale Anforderungsliste `HK4-Frostschutz` derselben
Installation und zeigt bei exakt passenden Raumvariablennamen
das bestehende Warnsymbol vor dem Termin an. Symbol und Termintext erhalten
die dunkel-orange Warnfarbe, ohne zusätzliche sichtbare Textzeile. Die Bedeutung
„Frostschutz angefordert“ bleibt über die zugängliche Beschriftung erhalten;
ohne Kalendertermin erscheint nur das Warnsymbol. Kalendertermine, Sortierung und Ableitung der
normalen Heizzeiten bleiben erhalten. Anforderungen sind keine Kalenderbuchungen,
haben keine festen Endzeiten und belegen keine Aktorausführung. Die bisherige
Darstellung interner `-4`-Schutzphasen entfällt.

Alarm- und Systemvariablenabfragen berücksichtigen zusätzlich den Namensbereich
`HK4-*`, weiterhin mit dem gewählten Installationspräfix. `sysvars.cgi`
verlinkt `HK4-Frostschutz`, `HK-Alarm-Frostschutz`, `HK4-Log` und `HK4-Logging`
auf jeweils eigene Dokumentationsanker und zeigt ihre Werte HTML-sicher an.
Der Alarmtitel „Alarm Frostschutz“ verwendet die bestehende Alarmanzeige.
Die HK-Logseite bietet einen eigenen Quellenfilter für Skript 4; HK4-Namen
werden in der Syslog-Ansicht als Heizkalender-Einträge kenntlich gemacht.
Lokale CGI-/Daten-Mocktests stehen unter `Tests/Addon-Frostschutz/` und
`Tests/Addon-Alarmmeldungen/`.

Beide Tcl-Dateien, alle sieben CGIs und das Stylesheet gehören zu demselben
Addon-Stand und müssen gemeinsam übertragen werden. Der Paketbau und die
Installation übernehmen das gesamte `www`-Verzeichnis, einschließlich der
beiden neuen Module. Lokale Daten- und CGI-Prüfungen stehen unter
`Tests/Addon-Alarmmeldungen/`; sie bestätigen weder Tcl 8.2.3 noch einen CCU-Lauf.

## Paketformat und Installation

Das Installationspaket ist ein tar.gz-Archiv mit dem Namen `heizkalender-addon-<Version>.tar.gz` (z.B. `heizkalender-addon-0.3.0.tar.gz`).

**Paketstruktur:**

```txt
heizkalender-addon-<Version>.tar.gz
├── VERSION
├── update_script
├── heizkalender-addon.sha256
├── heizkalender/
│   └── www/
│       ├── index.cgi
│       ├── index.js
│       ├── hkkurve.cgi
│       ├── hkrechner.cgi
│       ├── hkrechner.js
│       ├── hkrechner.css
│       ├── hklog.cgi
│       ├── hklogdownload.cgi
│       ├── syslog.cgi
│       ├── sysvars.cgi
│       ├── hkconfig.cgi
│       ├── update_check.cgi
│       ├── heizkalender.css
│       ├── hkalerts.tcl
│       ├── hkalerts-data.tcl
│       ├── hk-logo-200.png
│       ├── hk-logo-50.png
│       ├── favicon.ico
│       ├── favicon-16x16.png
│       ├── favicon-32x32.png
│       ├── apple-touch-icon.png
│       ├── android-chrome-192x192.png
│       ├── android-chrome-512x512.png
│       └── site.webmanifest
└── rc.d/
    └── heizkalender
```

**Archiv erstellen** (aus dem Projektverzeichnis):

```bash
./Addon/build.sh
```

Das Skript liest die Version aus `Addon/src/VERSION` und legt das Archiv unter `Addon/build/heizkalender-addon-<Version>.tar.gz` ab. Das `build/`-Verzeichnis ist per `.gitignore` vom Repository ausgeschlossen.

Das Archiv enthält im Root `VERSION`, `update_script`, `heizkalender-addon.sha256` und die Verzeichnisse `heizkalender/` und `rc.d/`. Der Paketbau erstellt das Prüfsummenmanifest aus den tatsächlich archivierten regulären Dateien einschließlich VERSION, Installationsskript, Webdateien und rc.d-Skript. Das Manifest selbst wird nicht gehasht. Ein isoliertes Build-Verzeichnis verhindert erzeugte Dateien unter `Addon/src/`; macOS-Metadaten werden ausgeschlossen. Für SHA256 wird `sha256sum` oder ersatzweise `shasum -a 256` verwendet.

**Ablauf bei Installation/Update durch die CCU:**

1. Die Firmware entpackt das Archiv unter `/usr/local/tmp/`. OpenCCU prüft vor der Skriptausführung die obersten `*.sha256`-Dateien mit `sha256sum -sc` und bricht bei Fehlern ab. Die ursprüngliche CCU3-Installation erfolgt beim Herunterfahren im Chroot und bietet im dokumentierten Ablauf keine entsprechende automatische Prüfung. Unser `update_script` enthält bewusst keine zusätzliche Prüfsummenprüfung.
2. `update_script HM-RASPBERRYMATIC` erstellt die erforderlichen Verzeichnisse, entfernt die eigenen alten Webdateien und kopiert die neuen Dateien.
3. Es kopiert das rc.d-Skript, setzt dessen Ausführungsrechte und erstellt den Web-Symlink. Der tatsächliche Symlinktyp und das Ziel werden geprüft. Die Metadatenpflege über das rc.d-Kommando `info` bleibt davon getrennt.
4. Erforderliche Dateioperationen werden auf Fehler geprüft. Bei Fehlern wird unter der Syslog-Kennung `heizkalender-addon` protokolliert und mit Status `1` abgebrochen. Bei erfolgreicher Neuinstallation und Aktualisierung bleibt der Status `0`. Das Addon fordert keinen Neustart an. OpenCCU führt daher keinen installationsbedingten Neustart aus. Die ursprüngliche CCU3-Firmware startet nach dem Hochladen unabhängig vom Rückgabewert neu.

Es gibt bewusst kein Rollback: Scheitert das Kopieren nach dem Entfernen der alten Webdateien, muss die Installation manuell repariert werden. Paket-Prüfsummen erkennen fehlende oder beschädigte Quelldateien, nicht spätere Kopierfehler oder die Echtheit eines Pakets. Lokale Installationsfehler- und Pakettests stehen unter `Tests/Addon-Installation/`; sie ersetzen keinen Firmware-Installationstest.

Da das Addon keinen Daemon hat, entfällt das Starten und Stoppen eines Service.

---

## rc.d-Script

Die Quelle liegt unter `Addon/src/rc.d/heizkalender`. Im Paket liegt sie unter `rc.d/heizkalender`; `update_script` kopiert sie nach `/usr/local/etc/config/rc.d/heizkalender` und setzt die Ausführungsrechte. Der separat angelegte Symlink betrifft die Webinhalte, nicht das rc.d-Skript.

Da das Addon keinen eigenen Daemon hat, implementiert das Script nur die Pflicht-Kommandos:

| Kommando | Verhalten |
| -------- | --------- |
| `info` (oder kein Argument) | Gibt Name, Version, Info-HTML und Config-URL aus; aktualisiert `hm_addons.cfg` |
| `uninstall` | Entfernt Symlinks, Addon-Verzeichnis und Eintrag aus `hm_addons.cfg` |
| alle anderen | Exit 1 |

**`info`-Ausgabe (Key-Value-Format):**

```txt
Name: Heizkalender
Version: <VERSION>
Info: <HTML-Infotext mit Logo>
Config-Url: /addons/heizkalender/index.cgi
Update: /addons/heizkalender/update_check.cgi
Operations: uninstall
```

Das `Info:`-Feld enthält HTML, das die CCU auf der Seite **Einstellungen > Zusatzsoftware** darstellt. Es enthält das Logo (`hk-logo-50.png`), den Addon-Namen als `<b>` und einen Link zur GitHub-Projektseite. Das Logo wird dabei über einen relativen Pfad (`../addons/heizkalender/hk-logo-50.png`) eingebunden, weil die Zusatzsoftware-Seite selbst nicht unter `/addons/` liegt.

Die `hm_addons.cfg`-Aktualisierung im `info`-Zweig erfolgt über ein eingebettetes Tcl-Script, das Tcl 8.2-kompatibel ist (kein `dict`).

**Tooltip auf der CCU-Systemsteuerungsseite:** Unter *Startseite > Einstellungen > Systemsteuerung* zeigt die CCU beim Überfahren des Addon-Buttons einen Tooltip. Der Text wird über das Feld `CONFIG_DESCRIPTION` in `hm_addons.cfg` gesteuert. Das rc.d-Script schreibt dort eine HTML-`<ul>`-Liste mit den Seitennamen:

```tcl
set tooltip {<li>Raumübersicht</li><li>Heizkurve</li>...}
set addons($id) "... CONFIG_DESCRIPTION {de {$tooltip} en {$tooltip}} ..."
```

**Bekannter CCU-Bug (`<h1>`-Element):** Die CCU generiert auf der Systemsteuerungsseite für jeden Addon-Eintrag ein `<h1>`-Element, das den Addon-Namen enthalten soll. In der Praxis bleibt das Element leer, obwohl `CONFIG_NAME` korrekt gesetzt ist. Das ist ein CCU-seitiger Darstellungsfehler, der sich nicht über das Addon beeinflussen lässt.

---

## CGI-Seiten

Alle CGI-Scripte sind in Tcl geschrieben und laufen unter `/bin/tclsh` (Tcl 8.2.3 auf CCU3-Originalfirmware 3.89.11).

Die ReGa-Fehlerseiten von `index.cgi`, `hkconfig.cgi`, `sysvars.cgi` und `hkkurve.cgi` verwenden wie die normalen HTML-Seiten ISO-8859-1 im Content-Type und im Meta-Tag. Fehlertexte werden vor der HTML-Ausgabe mit `htmlquote` geschützt. Lokale Prüfungen: `python3 Tests/Addon-Fehlerseiten/test_error_pages.py`. Diese Tests führen die echten CGIs mit simulierten ReGa-Fehlern im lokalen Tcl aus; sie sind kein Tcl-8.2- oder CCU-Laufzeitnachweis.

### Auswahl der Installation mit HK-Addon-Prefix

Die optional und manuell angelegte Zeichenketten-Systemvariable `HK-Addon-Prefix` ist die globale Installationsauswahl des Addons. Ihr eigener Name ist immer unpräfigiert. Fehlt sie oder enthält sie eine leere Zeichenkette, bleibt der bisherige Zugriff ohne Installationspräfix erhalten. Der Windows-Installer und die manuellen Init-Skripte pflegen sie bewusst nicht. Einrichtung und Beispiele stehen im [Anwenderhandbuch](anwenderhandbuch.md#hk-addon-prefix).

Die folgenden Variablennamen sind Basisnamen. `index.cgi`, `hkkurve.cgi`, `hkrechner.cgi`, `hkconfig.cgi` und `sysvars.cgi` lesen den konfigurierten Präfix und stellen ihn den nachgeschlagenen HK-/HKG-Namen voran. Die Programmerkennung in `hkconfig.cgi` berücksichtigt ihn ebenfalls. Ein gesetzter Präfix wird nicht durch eine Suche in anderen Installationen ersetzt.

Referenzen in Raum- und Schaltlisten bleiben vollständige CCU-Variablennamen, damit Ressourcen, Gruppen und Schaltzeiten weiter richtig zugeordnet werden. Nur für Anzeigenamen, Gruppierung, Sonderformatierung und Dokumentationslinks wird der Installationspräfix exakt entfernt. `sysvars.cgi` zeigt auch die globale Variable `HK-Addon-Prefix` mit einem eigenen Dokumentationslink.

Die Heizkurvenkontrolle sucht nach der Protokollquelle aus Installationspräfix plus `HK-LogHeizkurvenkontrolle`. Die gemeinsamen Logdateinamen und -pfade werden nicht verändert. `hklog.cgi`, `hklogdownload.cgi` und `syslog.cgi` bleiben installationsübergreifende Dateiansichten, unabhängig von der Auswahlvariable.

Lokale Präfixprüfungen: `python3 Tests/Addon-Prefix/test_prefix.py`. Sie führen die echten CGIs mit synthetischen ReGa-Rückgaben aus und prüfen zusätzlich Abfrageverträge anhand des Quelltexts. Das ist kein ReGa-Interpreter und kein Laufzeitnachweis für Tcl 8.2.3 oder die CCU; die tatsächliche Auswahl auf der Zielplattform muss dort gesondert überprüft werden.

### index.cgi: Raumübersicht

Verwendete Systemvariablen:

- `HK2-Schaltliste`: Raumbezogene berechnete Heiz-/Schaltvorgänge (`Raumvariable;Terminstart;Terminende;Sonderbefehl;Heizstart;Heizende;Außentemperatur;Isttemperatur#...`)
- `HK2-Aussentemperatur`: Gleitender Außentemperatur-Durchschnitt für Vorheizzeitberechnung
- `HK2-Aussentemperatur-Abrufzeit`: Optionale Zeichenkette mit lokalem Datum-/Zeittext `JJJJ-MM-TT HH:MM:SS` des letzten erfolgreichen Open-Meteo-Abrufs; manuelle Einrichtung, keine Schreibzugriffe des CGI
- `HKG-Raum-*`: Raumvariablen (Status, Modus, Wohlfühltemperatur, opt. Sensorkanal)

Ablauf:

1. `HKG-Raum-*` auslesen: Status, Modus, Wohlfühltemperatur, optionaler Sensorkanal.
2. `HK2-Schaltliste`: Die Einträge direkt anhand des vollständigen Raumvariablennamens zuordnen. Skript 2 hat Ressourcen-/Mehrraumzuordnungen bereits aufgelöst und gleiche Raumtermine mit gleichem Steuerungswert zusammengefasst. `index.cgi` benötigt weder `HK1-Schaltliste` noch `HK1-R-Liste`, `HK2-HKG-Liste` oder `HK2-Schaltzeiten`.
3. Die ursprünglichen Terminzeiten aus den Feldern 1 und 2 nach Terminbeginn aufsteigend anzeigen. Keine Bevorzugung laufender oder zukünftiger Termine und kein zusätzlicher Filter für abgelaufene Einträge. Es erscheinen nur Einträge der berechneten Schaltliste, keine außerhalb dieser Liste vorhandenen Kalenderbuchungen.
4. Vorlauf und „Heizen ab“ aus demselben ersten chronologischen Eintrag ableiten: Vorlauf in Minuten ist die Differenz zwischen ursprünglichem Terminbeginn (Feld 1) und berechnetem Heiz-/Schaltbeginn (Feld 4), auf ganze Minuten abgeschnitten; bei 0 Minuten bleibt die Vorlaufzelle leer. „Heizen ab“ zeigt Feld 4. Beide Spalten bleiben auch ohne Eintrag vorhanden, ihre Zellen bleiben dann leer. Fehlende oder leere `HK2-Schaltliste` lässt die Raumzeilen und verfügbaren Status-/Sensorwerte bestehen, ohne HK1-Ersatzanzeige.
5. Feld 6 liefert die aktuelle Isttemperatur aus einem Sensorkanal oder bei HS aus einer CCU-Systemvariable vom Typ Zahl. Ein Sensorkanal kann zusätzlich die Luftfeuchtigkeit liefern. Die gespeicherten Temperaturwerte in `HK2-Schaltliste` sind Berechnungswerte und ersetzen keine aktuellen Sensorwerte.

Bei mehreren Terminen pro Raum erzeugt das CGI ein standardmäßig geöffnetes HTML-`details`-Element. Die chronologische Reihenfolge bleibt auch beim Auf- und Zuklappen unverändert. `index.js` ermöglicht das gemeinsame Öffnen oder Schließen ausschließlich dieser Termindetails, ohne erneuten Seitenabruf. Die Checkbox „Alle aufklappen“ im Spaltenkopf „Termin“ ist im HTML mit `checked` vorbelegt. Ihr `change`-Ereignis setzt den `open`-Zustand der Termindetails gemäß `checked`. Einzelne Listen bleiben über ihr `summary` bedienbar; deren `toggle`-Ereignisse gleichen die Checkbox ab: alle offen bedeutet angehakt, alle geschlossen bedeutet nicht angehakt. Bei gemischtem Zustand werden `checked=false` und `indeterminate=true` gesetzt, sodass der nächste Klick alle Listen öffnet.

Ohne JavaScript bleiben die Listen beim Laden geöffnet und einzeln bedienbar. Nur das Label `#hk-termine-control` mit der Checkbox wird erst nach erfolgreicher JavaScript-Initialisierung sichtbar; der Titel „Termin“ bleibt immer lesbar. Ohne Mehrfachtermine wird keine Checkbox ausgegeben. Die vorbereitete Termin-Kopfzelle bleibt Bestandteil der Raumtabelle. Es werden weder Einstellungen gespeichert noch Systemvariablen geschrieben.

Die Temperaturinfo wird als eigener Absatz (`p.hk-hint`) vor der Tabelle ausgegeben. Der getrennte Hinweis zu Vorlauf und Heizbeginn (`div.hk-hint`) bleibt unterhalb der Tabelle. Ohne Räume steht die Temperaturinfo vor der Leermeldung; der Vorlauf-Hinweis entfällt dann. Wetterwerte und Abrufwarnung bleiben unverändert. Es gibt weder ein separates Filter-Fieldset noch einen gemeinsamen Flex-Wrapper für Checkbox und Temperaturinfo.

Schaltlisten-Zeitstempel (`JJJJ-MM-TT HH:MM:SS`) werden mit einer eigenen `parse_ts`-Prozedur in Unix-Timestamps umgewandelt, da `clock scan` in Tcl 8.2 kein ISO-Datumsformat versteht (nur US-Format `MM/DD/JJJJ HH:MM:SS`).

Die Wetterabrufzeit wird als lokaler Datum-/Zeittext gespeichert. Das CGI verwendet die vorhandene `parse_ts`-Auswertung: Felder aus `JJJJ-MM-TT HH:MM:SS` extrahieren und für Tcl 8.2 mit `clock scan` im Format `MM/TT/JJJJ HH:MM:SS` lesen. Nur gültige positive Zeitstempel bis zum aktuellen Zeitpunkt erlauben eine Altersbewertung. Bei einem Alter von mehr als 10800 Sekunden erscheint eine Warnung; genau drei Stunden gelten noch nicht als veraltet. Fehlende, leere, ungültige oder zukünftige Werte werden nicht als frisch behandelt. Numerische Unixsekunden werden nicht als Altformat unterstützt. Die Seite bleibt ausschließlich lesend.

Skript und CGI müssen dieselbe CCU-Zeitzone verwenden. Der Text enthält keinen UTC-Versatz; während der bei der Sommerzeitumstellung doppelt auftretenden lokalen Stunde ist der ursprüngliche Unixzeitpunkt nicht eindeutig rekonstruierbar. Lokale Tests belegen nicht die Kalender- und Zeitgrenzen der älteren Tcl-Laufzeit auf der CCU.

### hkkurve.cgi: Heizkurvenkontrolle

Verwendete Systemvariablen:

- `HKG-Raum-*`: Raumvariablen; der Suffix (z.B. `UG-Büro`) wird als Raumname im Dropdown verwendet und entspricht dem Raumname im Log-Format.
- `HK2-HKK-Zieltemperatur` (optional): Schwellwerte für die farbliche Bewertung der Zieltemperatur-Ereignisse. Format: `Kritisch-vor;Perfekt-von;Perfekt-bis;Kritisch-nach` (vier Ganzzahlen, Semikolon-getrennt). Default: `-45;-20;5;15`. Existiert die Variable nicht, gelten die Defaults.

Ereignisdaten stammen nicht aus Systemvariablen, sondern aus den HK-Log-Dateien auf dem USB-Stick (`/media/usb0/HK-Log_*.log`), gefiltert nach der Quelle `HK-LogHeizkurvenkontrolle` mit dem ausgewählten Installationspräfix. Die Dateien werden von `HK-SystemProtokoll sichern.hsc` befüllt, das alle 29 Minuten läuft. Die Anzeige im Addon kann daher bis zu 29 Minuten hinter dem aktuellen Geschehen zurückliegen.

Die Checkbox „Raumtemperatur anzeigen“ steht direkt nach dem Ereignis-Dropdown. Nur `raumtemperatur=1` aktiviert sie; ohne Parameter oder bei anderen Werten bleiben Ereignisse mit dem exakten Namen `Raumtemperatur` ausgeblendet. Der Zustand wird im Formular erhalten, die Anzeige über den vorhandenen Submit aktualisiert. Raum-, Zeitraum- und Ereignisfilter wirken weiterhin zusätzlich. Der vorhandene Ereignisparser wird unverändert verwendet; das CGI erzeugt keine neuen Logeinträge und benötigt dafür weder neue Systemvariablen noch JavaScript. Lokale Mockprüfungen stehen unter `Tests/Addon-Heizkurven-Raumtemperatur/`.

**Log-Format (geschrieben von `HK-Heizkurvenkontrolle.hsc`):**

Jede Zeile in der Logdatei hat den Tab-getrennten Aufbau:

```text
YYYY-MM-DD HH:MM:SS \t HK-LogHeizkurvenkontrolle \t <Nachricht>
```

Die `<Nachricht>` hat je nach Ereignistyp eines der folgenden Formate:

```text
Name(ID) Heizbeginn: <delta>min, Ist: <ist>, Ziel: <ziel>, AT: <at>
Name(ID) Heizende: <delta>min, Ist: <ist>, Ziel: <ziel>, Max.: <max>
Name(ID) Zieltemperatur: <delta>min, Ist: <ist>, Ziel: <ziel>, Max.: <max>
Name(ID) Terminbeginn: <delta>min, Ist: <ist>, Ziel: <ziel>, Max.: <max>
Name(ID) Terminende: <delta>min, Ist: <ist>, Ziel: <ziel>, Max.: <max>
Name(ID): Kein Temperatur-Sensor konfiguriert (Feld 6 leer) - ...
Name(ID): Temperatur-Sensor <Kanalname> existiert nicht - ...
```

| Platzhalter | Bedeutung |
| ----------- | --------- |
| `Name(ID)` | Raumname mit Ressourcen-ID, z.B. `EG-Saal(5)` |
| `<delta>` | Minuten relativ zum Terminbeginn (negativ = vor, positiv = nach); mit führendem `+` wenn positiv |
| `<ist>` | Ist-Temperatur zum Zeitpunkt des Ereignisses (1 Dezimalstelle) |
| `<ziel>` | Ziel-/Wohlfühltemperatur des Raums (1 Dezimalstelle) |
| `<at>` | Außentemperatur (nur bei Heizbeginn) |
| `<max>` | Maximale gemessene Temperatur in dieser Heizphase (alle außer Heizbeginn) |

Fehler-Zeilen (kein Sensor) haben statt Leerzeichen vor dem Ereignis einen Doppelpunkt: `Name(ID): ...`. Der Parser in `hkkurve.cgi` erkennt dieses Muster und ordnet sie als Ereignistyp `Fehler` ein.

**Herkunft der Namen im Log:**

Kalender-Ressourcen und CCU-Räume müssen nicht gleich heißen. `HK1-R-Liste` enthält Ressourcen-IDs mit optionalem Kalendernamen; `HK2-HKG-Liste` ordnet ihnen positionsbasiert die Raumvariablen zu. Eine Ressource kann mehrere Räume enthalten, und ein Nebenraum benötigt nicht zwingend eine eigene Kalenderressource.

Der Logname enthält Ressourcenname und ID sowie bei abweichendem Raum einen Raum-Suffix:

- `UG-Büro(22)`: `log_raumname` extrahiert `UG-Büro` vor der Klammer.
- `EG-Eltern-Kind-Raum(11)-UG-Büro`: `log_raumname` extrahiert den Suffix `UG-Büro` nach `)-`.

Das Dropdown wird direkt aus den vorhandenen `HKG-Raum-*`-Systemvariablen aufgebaut. Der Vergleich verwendet den ausgewählten Raum und den extrahierten Lograum nach der vorhandenen ASCII-Normalisierung auf Gleichheit. Es ist keine Teilstringsuche: Der Gruppenlogeintrag gehört zum Raum `UG-Büro`, nicht automatisch zu jedem im Ressourcenpräfix enthaltenen Namen. Die Normalisierung ist eine technische Einschränkung, keine Zusage einer vollständigen Unicode-Namensidentität.

### hkrechner.cgi: Vorheizzeit-Rechner

Interaktive Simulationsseite für die Vorheizzeit-Berechnung. Das Tcl-CGI lädt beim Seitenaufruf folgende Systemvariablen von der CCU als Vorbelegung und gibt eine statische HTML-Seite mit vorausgefüllten Formularfeldern zurück. Fehler beim CCU-Zugriff werden abgefangen; ohne gelieferte Werte bleiben die vorhandenen Vorbelegungen erhalten, unter anderem 0,8 für die Kurvenanpassung und 10 für die Grundtemperatur.

| Variable | Verwendung |
| -------- | ---------- |
| `HK2-Kurve` | Stützwerte der Heizkurve (8 Werte, semikolongetrennt) |
| `HK2-Kurvenversatz` | Globaler Einschalt-Versatz in Minuten |
| `HK2-Aussentemperatur` | Aktueller Außentemperatur-Durchschnitt |
| `HK2-Kurvenanpassung` | Kurvenanpassungsfaktor K (Default 0,8; Bereich 0,3..1,0) |
| `HK2-Grundtemperatur` | Globale Grundtemperatur; Fallback für Räume ohne raumindividuelle Abweichung |
| `HK2-A.Temp.Grenze` | Außentemperatur-Grenze; wird als rote Linie im Heizkurven-Verlauf angezeigt |
| `HKG-Raum-*` | Befüllt das Raum-Dropdown; Räume mit Modus `V` werden herausgefiltert; Feld 6 (Sensorkanal oder bei HS eine CCU-Systemvariable vom Typ Zahl) wird für die Ist-Temperatur-Vorbelegung ausgelesen |

Die fünf globalen Zahlenwerte werden vor der Formularausgabe formatiert: Kurvenversatz und Kurvenanpassung mit `%g`, Außentemperatur, Grundtemperatur und Außentemperaturgrenze mit einer Nachkommastelle. Die ungenutzte aktuelle Außentemperatur wird im Rechner nicht zusätzlich abgefragt; die Systemvariable bleibt für andere Skripte und Ansichten bestehen. Scheitert die Formatierung eines gelieferten Wertes, übernimmt der Rechner dessen ursprünglichen Text als Ersatzwert. Dieser Ersatzpfad macht einen ungültigen Text nicht zu einer gültigen Zahl; die bestehende clientseitige Eingabeprüfung bleibt erforderlich. HTML- und JavaScript-Ausgaben verwenden weiterhin die vorhandenen Escape-Funktionen.

Lokale Fehlerpfadtests: `python3 Tests/Addon-Rechner-Fehlerbehandlung/test_fallbacks.py`. Sie führen den tatsächlichen Einleseblock mit synthetischen Werten im lokalen Tcl aus und prüfen gültige Zahlen sowie Rohtext-Ersatzwerte für alle fünf Parameter. Das ist kein ReGa-, Tcl-8.2- oder CCU-Laufzeitnachweis.

**Gruppeneinträge in `HK2-HKG-Liste`:** Ein Eintrag kann mehrere Raumvariablen mit `+` verbunden enthalten, z.B. `HKG-Raum-EG-Eltern-Kind-Raum+HKG-Raum-EG-Eltern-Kind-Raum-Schalten`. Der Rechner liest die Räume direkt aus `HKG-Raum-*`-Systemvariablen (nicht aus `HK2-HKG-Liste`). Feld 6 des Raumwertes enthält optional den Sensorkanal oder bei HS den Namen der CCU-Systemvariable vom Typ Zahl für die Ist-Temperatur-Vorbelegung.

Die gesamte Berechnungslogik (Zwei-Geraden-Modell für faktor2HeizBedarf, lineare Interpolation der HK2-Kurve, Mindest-Vorlaufzeit-Clamp) läuft clientseitig in `hkrechner.js`. Die Berechnung wird bei jedem `input`-Event live ausgelöst, ohne Seiten-Reload. Ungültige Felder erhalten die CSS-Klasse `hkr-invalid` (rote Umrandung) und eine einzeilige Fehlermeldung. Berechnung und Canvas werden nur aktualisiert, wenn alle Felder gültig sind.

`hkrechner.js` verwendet vier Grunddiagramme und einen zusätzlichen, bedingten Raumvergleich:

- **faktor2HeizBedarf-Kurve:** Zeigt das Zwei-Geraden-Modell im Bereich GT bis ZIEL; IST-Wert mit rotem Marker.
- **Zeitanteile:** Drei horizontale Balkenzeilen: Rohwerte vor dem Heizbedarf-Faktor, getrennt skalierte Anteile nach dessen Anwendung und effektive Gesamtvorheizzeit einschließlich Mindestvorlauf. Die Rohanteile sind blau beziehungsweise orange, die skalierten Anteile heller dargestellt, die effektive Zeit grün. Ein gestrichelter Reduktionsbereich oder eine rote Mindestlinie wird in diesem Diagramm nicht gezeichnet.
- **Heizkurven-Verlauf:** Zeigt die interpolierte HK2-Kurve über den Außentemperaturbereich sowie die skalierten Zeitanteile. Eine grüne gestrichelte Linie markiert die aktuelle Außentemperatur; ist `HK2-A.Temp.Grenze` definiert, erscheint sie als rote gestrichelte Linie.
- **Temperaturverlauf:** Zeigt den modellierten Temperaturanstieg vom Start bis zur Wohlfühltemperatur über die berechnete Vorheizzeit (inverses Zwei-Geraden-Modell); eingetragen sind Grundtemperatur (blaugrau), Wohlfühltemperatur (grau gestrichelt) und IST-Punkt (roter Marker).
- **Raumvergleich:** Wird bei gültiger Berechnung und mehr als einem verfügbaren Rechnerraum eingeblendet. Er verwendet die gemeinsame Ist-Temperatur aus dem Eingabefeld sowie raumindividuelle Ziel-, Grund- und Vorheizparameter. Die Mindestvorlaufwirkung und die Außentemperaturgrenze werden getrennt angezeigt. Das ist eine Simulation, keine neue Messung jedes Raums.

#### Layout-Ansatz: Basisbreiten und dynamische Canvasgrößen

Die Rechnergruppen haben eine CSS-Basisbreite von 1180 Pixeln und `max-width: 100%`. Die vier Grunddiagramme berechnen ihre Canvasbreite aus dem verfügbaren Elternbereich; die internen Pixelmaße berücksichtigen zusätzlich `devicePixelRatio`. Der zusätzliche Raumvergleich verwendet dagegen eine feste CSS-Breite von 1146 Pixeln. Die Darstellung bleibt auf große Bildschirme ausgerichtet. Diese Beschreibung dokumentiert das vorhandene Verhalten, es werden keine JavaScript- oder CSS-Breiten geändert.

Der Rechner ist für die Nutzung an einem großen Monitor ausgelegt. Idealerweise sind alle Gruppen und Kurven ohne Scrollen auf einem Blick sichtbar. Mobiler Einsatz ist nicht der Fokus; auf kleinen Bildschirmen scrollt die Seite horizontal.

### hkconfig.cgi: Grundeinstellungen

Zeigt Logging-Flags, Kurveneinstellungen und eine Raumübersicht in aufbereiteter Form. Rein lesend.

### hklog.cgi: HK-Log

Liest direkt aus Logdateien auf dem USB-Stick. Kein ReGa-Aufruf. Ohne Quellenfilter zeigt die Seite die letzten N Dateizeilen; mit Filter werden zuerst die passenden Einträge ausgewählt und anschließend die letzten N Treffer angezeigt. Die Ausgabe ist chronologisch. Die gesamte Datei wird eingelesen, die Anzeigegrenze begrenzt daher nicht den Speicherbedarf.

Zeitstempel im Log haben das Format `JJJJ-MM-TT HH:MM:SS` (aus der CCU-Historiendatenbank, geschrieben von `HK-SystemProtokoll sichern.hsc`). Da dieses Skript alle 29 Minuten läuft, kann die Anzeige im Addon bis zu 29 Minuten hinter dem aktuellen Geschehen zurückliegen.

### hklogdownload.cgi: HK-Log-Download

Liefert eine Logdatei vom USB-Stick als Download (`Content-Disposition: attachment`). Wird von `hklog.cgi` über den **Log-Datei:**-Link aufgerufen. Der Dateiname wird als Query-Parameter übergeben; das Script prüft, dass der Pfad innerhalb des Log-Verzeichnisses bleibt (kein Directory Traversal).

### syslog.cgi: Syslog

Liest `/var/log/messages` direkt. Kein ReGa-Aufruf. Zeitstempel im Linux-Syslog-Format (`Mmm DD HH:MM:SS`). Zeigt die letzten N Zeilen (tail-Prinzip, älteste oben). Liefert `Cache-Control: no-cache, no-store`, damit der Browser bei jedem Aufruf frische Daten holt.

**Abgrenzung zum CCU-Systemprotokoll:** Die CCU-Weboberfläche unter *Startseite > Status und Bedienung > Systemprotokoll* zeigt das ReGa-interne Ereignisprotokoll (Programmausführungen, `WriteLog()`-Ausgaben der HomeMatic-Skripte). Diese Daten liegen im ReGaHss-Prozessspeicher. `system.logList()` steht auf CCU3-Firmware 3.x nicht mehr zur Verfügung; das ReGa-Protokoll ist damit vom Addon nicht abrufbar.

### sysvars.cgi: Systemvariablen

Liest die `HK-*`-, `HK1-*`-, `HK2-*`-, `HK3-*`- und `HKG-Raum-*`-Variablen der ausgewählten Installation sowie die globale Auswahlvariable `HK-Addon-Prefix` über die ReGa-API. Rein lesend. Gruppierung und Dokumentationslinks verwenden die Basisnamen ohne Installationspräfix.

In `HK2-HKG-Liste` bleiben leere Einträge am Anfang, zwischen Raumzuordnungen und am Ende als eigene Tabellenzeilen mit „(keine Raumzuordnung)“ sichtbar. Damit bleibt die positionsbasierte Zuordnung zu `HK1-R-Liste` erkennbar. Eine vollständig leere Zeichenkette wird weiterhin als „(leer)“ angezeigt.

Besondere Darstellung für `HK-RäumeHeizkurvenkontrolle`: Der Wert hat das Format `#Raumvariable;Status;IstTemp#...`. Der Status-Wert ist ein Bitmap:

| Bit | Wert | Bedeutung |
| --- | ---- | --------- |
| 0 | 1 | Heizung an |
| 1 | 2 | Zieltemperatur erreicht |
| 2 | 4 | Heizung ausgeschaltet |
| 3 | 8 | Hinweis „kein Temperatursensor" bereits geloggt |

### update_check.cgi: Update-Check

Liefert den Versionsstand aus der VERSION-Datei des `main`-Branches. Unterstützte Query-Parameter (`cmd`):

| Kommando | Verhalten |
| -------- | --------- |
| `check_version` | Liest VERSION aus dem `main`-Branch und gibt eine gültige Versionszeichenkette als Plaintext zurück, sonst `n/a` |
| `download` | Liefert eine HTML-Seite mit Meta-Refresh zur GitHub-Releases-Seite; der Nutzer lädt das Paket dort selbst herunter |

Die installierte lokale VERSION-Datei wird von diesem CGI nicht gelesen, der übergebene Versionsparameter nicht verglichen. Ein möglicher Versionsvergleich durch die CCU-Oberfläche liegt außerhalb dieser CGI-Implementierung und wurde hier nicht geprüft. Der Branch-Stand ist nicht automatisch das neueste veröffentlichte Release.

---

## CSS und Assets

`heizkalender.css` enthält das gesamte eigene Styling. Es ergänzt das CCU-eigene Stylesheet, lädt dieses aber nicht mehr ein (der frühere Link auf `/config/style.css` wurde entfernt, da die CCU die Datei mit falschem MIME-Typ ausliefert).

Klassen-Übersicht (Auswahl):

| Klasse | Verwendung |
| ------ | ---------- |
| `.hk-nav` | Navigationsleiste oben |
| `.hk-hint` | Blauer Infoblock (Hinweise) |
| `.hk-table` | Basis-Tabellenklasse |
| `.hk-log-table` | Log-Tabellen (monospace, automatische Spaltenbreiten) |
| `.hk-schaltliste-table` | Raumübersichts-Tabelle |
| `.hk-kurve-table` | Heizkurvenkontrolle-Tabelle |
| `.hk-nowrap` | Verhindert Zeilenumbrüche in allen Tabellenzellen |
| `.hk-has-header` | Tabellen mit Spalten-Überschriften: fetter, dunkler Header |
| `.hk-log-error/hk1/hk2/hk` | Zeilenfärbung in Log-Tabellen |
| `.hk-kurve-heizbeginn` etc. | Zeilenfärbung in Heizkurven-Tabelle |

**Tooltips:** Spaltenüberschriften mit erklärungsbedürftigem Inhalt erhalten ein `title`-Attribut direkt am `<th>`-Element. Der Text erscheint beim Überfahren mit der Maus als Browser-nativer Tooltip. Kein JavaScript erforderlich.

**Logos:** Die eingebundenen Logo-Dateien stammen aus dem Verzeichnis `Logos/` im Projektroot. Dort liegen vorgerenderte PNGs in verschiedenen Größen. Für das Addon werden zwei Größen verwendet:

| Datei | Verwendung | Quelle |
| ----- | ---------- | ------ |
| `hk-logo-200.png` | Navigationsleiste in der Weboberfläche | `Logos/HK-Logo (200px).png` |
| `hk-logo-50.png` | Zusatzsoftware-Seite der CCU (im `Info:`-Feld des rc.d-Scripts) | `Logos/HK-Logo (50px).png` |

---

## Update-Check

`update_check.cgi` liest den Versionsstand des `main`-Branches aus folgender Datei, nicht aus der GitHub-Releases-API:

```txt
https://raw.githubusercontent.com/xMRi/Homematic-Heizungskalender/main/Addon/src/VERSION
```

Das entspricht dem Vorbild von `hm-watchdog`. Kein JSON-Parsing, kein fester Asset-Name. Beim Download-Befehl liefert das Skript eine HTML-Weiterleitung zur Releases-Seite. Ein abweichender Branch- und Releasestand ist möglich; der Abruf belegt nicht das neueste veröffentlichte Paket.

---

## Entwicklungsworkflow

Einzelne Dateien für schnelle Tests direkt auf die CCU übertragen:

```bash
scp Addon/src/heizkalender/www/index.cgi root@<CCU-IP>:/usr/local/addons/heizkalender/www/
```

Vollständiges Paket bauen (aus dem Projektverzeichnis):

```bash
./Addon/build.sh
```

Das Paket landet in `Addon/build/heizkalender-addon-<Version>.tar.gz`.

### Versionierung und Release-Prozess

Das Addon verwendet ein eigenes Versionierungsschema, unabhängig von den Datums-Tags der Skripte:

- Die Versionsnummer steht in `Addon/src/VERSION` (z.B. `0.5.0`).
- Git-Tags für Addon-Releases haben das Format `addon-v<Version>` (z.B. `addon-v0.5.0`). Tag nur in den eigenen Fork pushen (`git push fork addon-v<Version>`), nicht nach `origin`.
- Skript-Releases verwenden weiterhin Datums-Tags (`v2026-10-12`).

Release-Prozess:

1. `Addon/src/VERSION` auf die neue Version setzen.
2. `./Addon/build.sh` ausführen (legt Paket in `Addon/build/` ab).
3. Änderungen committen und pushen.
4. Tag setzen und in den Fork pushen: `git tag addon-v<Version> && git push fork addon-v<Version>`.
5. GitHub-Release mit dem Versions-Tag anlegen und `Addon/build/heizkalender-addon-<Version>.tar.gz` als Asset anhängen.

---

## Technische Besonderheiten (CCU3 / Tcl 8.2)

Verbindliche Regeln für alle CGI-Scripte (Tcl-8.2-Einschränkungen, Zeichenkodierung, HTML-Ausgabe, CSS-Konventionen, entschiedene Design-Fragen): siehe [DEVELOPMENT_STANDARDS.md](development-standards.md).

**ReGa-API:** Scripte mit `rega_script` ausführen, Rückgabe mit `extract_stdout` auswerten. Geschweifte Klammern in der Rückgabe erfordern eine manuelle Tiefenzählung (kein regulärer Ausdruck).

**Keine Authentifizierung:** Die CGI-Seiten prüfen keine Session-ID. Das Addon setzt voraus, dass der Zugriff auf das Netzwerk der CCU bereits ausreichend gesichert ist.
