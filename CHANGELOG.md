# Changelog

Alle nennenswerten Änderungen an diesem Projekt werden in dieser Datei
dokumentiert.

Das Format orientiert sich an [Keep a Changelog](https://keepachangelog.com/de/1.1.0/).
Anstelle von SemVer-Versionsnummern verwendet dieses Projekt **Datums-Stände**
(passend zu den `vJJJJ-MM-TT`-Git-Tags) — alle Skripte eines Standes gehören
zusammen und müssen gemeinsam eingespielt werden.

Diese Datei **ergänzt** die Changelog-Blöcke in den Datei-Headern (`!// MRi:` /
`!// TT:`); diese bleiben erhalten und sind die feinste Änderungsebene.

## [Unveröffentlicht]

## [2026-12-22]

### Behoben

- HeizkalenderInstallation: MFC und Qt prüfen beim Testen und Speichern eines HS-Raums auch manuell eingetragene Temperaturquellen. Zulässig sind ein Sensorkanal, eine CCU-Systemvariable vom Typ Zahl oder ein leeres Feld für Räume ohne Messung.
- HeizkalenderInstallation: In MFC und Qt lässt sich die abweichende Grundtemperatur jetzt auch im Modus HS für die Vorheizberechnung einstellen.

## [2026-12-20]

### Geändert

- Dokumentation: Die KI-Anleitung zur Heizkurvenoptimierung bewertet `VorzeitAus` anhand der tatsächlichen Nutzungsdauer und unterscheidet zwischen Terminblöcken und verbindlichen Arbeitszeiten.

## [2026-12-18]

### Behoben

- HeizkalenderInstallation: MFC- und Qt-Installer setzen beim Anlegen von CCU-Programmen Vergleich und Auslöser erst nach dem Zeitmodul, damit ReGaHss ab [R1.00.0388.0270](https://github.com/OpenCCU/OpenCCU-Base/blob/main/src/ReGaHss/CHANGELOG.md#r10003880270-2026-11-24) sie nicht zurücksetzt. Bei Skriptaktivitäten setzen beide Installer das Ziel vor dem Wert.
- HeizkalenderInstallation: Version 6.0.1

## [2026-12-16]

### Geändert

- GitHub Actions: Nur betroffene Installer bauen, Add-on und Dokumentation separat prüfen und doppelte Builds bei offenen Pull Requests vermeiden.

## [2026-12-15]

### Geändert

- SetupQt: Temporäre vcpkg-Buildordner nach erfolgreicher Installation automatisch entfernen.
- Addon-Version für die korrigierte Schaltzielanzeige von 0.14.1 auf 0.14.2 erhöht.

### Behoben

- Addon: In `sysvars.cgi` und `hkconfig.cgi` die Ziele von Räumen im Modus S unter Schaltaktor statt Thermostat / Sensor anzeigen. Die Darstellung von H- und HS-Räumen bleibt unverändert.
- Heizgruppen-Tool: Internes CCU-Systemgerät vor der Gerätetypabfrage überspringen, damit beim Start keine XML-RPC-Warnung wegen einer leeren Schnittstellenadresse entsteht. Gruppenauswahl und Moduskorrektur bleiben unverändert.

## [Veröffentlicht]

## [2026-12-14] Release

### Hinzugefügt

- Heizkalender-Installer: Version 6.0.0 für Windows und Linux
- Heizkalender-Installer: Der neue Qt-Installer bietet unter Windows und Linux denselben Funktionsumfang für die Einrichtung und Aktualisierung der CCU wie der bisherige Windows-Installer (MFC). Beide Varianten verwenden dieselben Heizkalender-Skripte und Datenstrukturen. Sie können daher bei bestehenden Installationen ohne Migration zwischen den Installern wechseln.
- Heizkalender-Installer: Der Qt-Installer zeigt vor dem Speichern alle geplanten Änderungen an. Bei Programmen sehen Sie den Namen und die Aktion, bei Systemvariablen zusätzlich den neuen Inhalt. Sie können das Update direkt von der Seite „Verbinden“ aus prüfen und bestätigen.
- Heizkalender-Installer: Entpacken Sie das Linux-Archiv und lassen Sie die HSC-Dateien neben dem AppImage liegen. Der Installer merkt sich die letzten zehn Verbindungen. Passwörter kann er im Schlüsselbund der Desktop-Sitzung sichern.
- Dokumentation: Systemvoraussetzungen und Schnellstart für Windows und Linux aktualisiert.
- GitHub Actions: Release-Entwürfe mit Installationspaketen, Add-on und optionalem Beschreibungstext für Vorabversionen.

### Geändert

- Windows-Build: Qt-Werkzeuge und Installer verwenden dieselbe statische Qt-Installation.

## [2026-12-13] 

- HeizkalenderInstallation: Beim Aktualisieren bestehender numerischer Systemvariablen wurde bisher
nur der Untertyp `istInteger` berücksichtigt. Die vom Heizkalender
verwendeten numerischen Systemvariablen besitzen jedoch den Untertyp
`istGeneric`.
- HeizkalenderInstallation: Die Beschreibung (`DPInfo`) im Dialog für Systemvariablen anzeigen.
- HeizkalenderInstallation: Version 5.4.3

## [2026-12-11]

### Behoben

- HeizkalenderInstallation: Beim Speichern einer Raumkonfiguration erhält der Installer den aktuellen Schaltzustand der Raumvariablen. Dadurch bleiben auch Dauerbefehle erhalten, die nach dem Einlesen der Raumdaten gesetzt wurden.

### Hinzugefügt

- Die [Schnellstart-Anleitung](docs/heizkalender/schnellstart.md) zeigt am Beispiel eines Gemeindesaals die Zuordnung von ChurchTools-Ressource, Heizkalender-Raum und Heizgruppe. Ein Testtermin führt durch die Kontrolle von Heizbeginn und Absenkung.

## [2026-12-09] Release

### Hinzugefügt

- Im Modus HS kann eine extern aktualisierte CCU-Systemvariable vom Typ Zahl die Raumtemperatur für Vorheizzeit, Heizkurvenkontrolle und Frostschutz liefern. Der Installer unterstützt Auswahl und Test der Quelle. Raumübersicht und Vorheizrechner im Add-on zeigen ihren Wert an. Skript 2 protokolliert bei aktiviertem Logging den gelesenen Variablenwert und die Behandlung fehlender oder ungültiger Messwerte.

## [2026-12-08]

### Hinzugefügt

- Separates manuelles HK4-Testskript für UG-Raum 1 mit internem Messwert von 2,4 °C. Es verwendet die Skript-4-Prüfung, erzeugt echte Anforderungen und gegebenenfalls einen Alarm, verändert aber keine Sensorwerte. Andere Räume werden mit ihren echten Messwerten geprüft; die Aktoransteuerung bleibt bei Skript 3.
- Eigenes `HK-Skript 4_Frostschutz.hsc` für temperaturgeführte HS-Frostschutzanforderungen. Bei einem Messwert unter 7 °C (örtliche Fassung `ccu/egn`) und ungleich 0 werden die betroffenen Räume in `HK4-Frostschutz` eingetragen; bei erreichter Schwelle oder fehlendem gültigem Messwert entfällt die Anforderung. Skript 4 schaltet keine Aktoren und verändert keinen Raumstatus.
- Eigenes Skript-4-Init für `HK4-Frostschutz`, den nativen Alarm `HK4-Alarm-Frostschutz` sowie `HK4-Log` und `HK4-Logging`. Neue Anforderungen werden mit Raumnamen und Messwerten zusammengefasst alarmiert; das eigene Logging bleibt separat schaltbar. Vorhandene Objekte und aktive Alarme bleiben erhalten.
- Tools: `Tool-Init-Variablen.hsc` legt die optionalen Zeichenketten `Tool-Reboot`, `Tool-Nach-dem-Reboot` und `Tool-Heizgruppen-Modus-Zurücksetzen` mit dem Standard-Init-Code an. Vorhandene Werte bleiben erhalten.

### Geändert

- Skript 3: HK4-Anforderungen direkt bei der Verarbeitung prüfen statt eine zweite Frostschutzliste vorzubereiten; vorhandene Raumvariablen und den Treffer in der Raum-Aktoren-Liste wiederverwenden.
- Frostschutzalarm von `HK4-Alarm-Frostschutz` in `HK-Alarm-Frostschutz` umbenannt. Zuständigkeit und separate Initialisierung durch Skript 4 bleiben erhalten. Skript, Addon, Tests und Dokumentationsanker angepasst; vorhandene CCU-Alarme vor der Übernahme manuell umbenennen, das Init übernimmt keine Umbenennung.
- Skript 3: HK4-Frostschutz auf die aktuelle Standardsteuerung aufgesetzt. HS-Räume können auch im Frostschutz gemischte Schaltaktoren und Systemvariablen verwenden; Kalenderbedarf und Frostbedarf bleiben gemeinsam wirksam.
- Skript 4: Temperaturquellen vor der Datenpunktabfrage als Gerätekanäle prüfen. Die konfigurierbare Frostschutzschwelle von 7 °C bleibt erhalten.
- Addon-Version 0.14.0 beibehalten. Aktuelle Standardalarmnamen und WatchDog-Anzeige mit den vorhandenen HK4-Anzeigen und Dokumentationslinks zusammengeführt.
- Skript 4 (örtliche Fassung `ccu/egn`): Frostschutzschwelle auf Empfehlung der Energieberatung von 5 auf 7 °C erhöht und über die Skriptvariable `fsGrenze` im Kopf einstellbar gemacht. Bei Nicht-0-Messwerten unter der eingestellten Grenze wird Bedarf angefordert, ab dieser Grenze entfernt. Grenzwerttests und Dokumentation angepasst; die historische separate Testkopie bleibt bei 5 °C.
- Skript 4: Bewusst leere Temperaturquellen ohne wiederkehrenden Logeintrag überspringen. Diagnosen für eingetragene, aber fehlende Sensoren oder Temperaturdatenpunkte und für 0-Grad-Messwerte sowie die Protokollierung entfallener Anforderungen bleiben erhalten.
- Skript 3 berücksichtigt Kalenderbedarf oder gültige HK4-Frostschutzanforderungen und bleibt alleiniger Schreiber von Aktoren und Raumstatus. Normales Ausschalten, Nachtschaltung und Auffangprüfung berücksichtigen diesen Bedarf; die vorbereitete Raum-Aktoren-Liste bleibt erhalten. Skript 2 berechnet wieder ausschließlich Kalender-Heizphasen. Eine zusätzliche raumübergreifende Bedarfsprüfung gemeinsam verwendeter Kanäle ist nicht enthalten.
- Addon: Frostschutzanforderungen statt fester Schutzstunden in der Raumübersicht anzeigen. HK4-Variablen und Alarm in die Abfragen aufnehmen, eigene Dokumentationslinks und einen Skript-4-Logfilter ergänzen.
- Addon-Raumübersicht: Frostschutzbedarf mit dem vorhandenen Warnsymbol vor dem Termin markieren, Symbol und Termintext dunkel-orange darstellen. Die zusätzliche sichtbare Textzeile entfällt; ohne Kalendertermin bleibt das Warnsymbol sichtbar.
- CloudMatic-Diagramsicherung: Shell-Aufrufe an die Systemprotokollsicherung angeglichen. Die Sicherung schreibt synchron mit `printf`, protokolliert Schreibfehler und prüft das Zielverzeichnis auch bei USB-Symlinks.
- Reboot-Tools: Bei leerer Programmliste wird die jeweilige optionale Systemvariable gelesen. Die bisherigen Programmlisten sind als vollständige, auskommentierte Deklarationen verfügbar.


### Entfernt

- Skript 3: Gesonderte Behandlung alter `-4`-Einträge entfernt. Vor der Umstellung muss Skript 2 die Schaltliste ohne solche Einträge neu aufgebaut haben.
- Feste einstündige `-4`-Frostschutzphasen, die Unterstützung für `HK2-Frostschutz-Aktiv` und `HK2-Alarm-Frostschutz` sowie das bisherige Aktivierungstool. Bereits angelegte CCU-Variablen werden nicht automatisch gelöscht oder umbenannt. Zum Beenden des neuen Frostschutzes das Skript-4-Programm deaktivieren und die Anforderungsliste leeren.

### Behoben

- Skript 4: Bei aktivem Logging auch Läufe ohne Ereignis oder Diagnose mit einer datierten Abschlussmeldung protokollieren. Bestehende Meldungen bleiben erhalten; Frostbedarf, Alarmierung und Steuerlogik ändern sich nicht.
- Skript 3: Bei einem neuen Dauer-Aus-Sonderbefehl und gültigem HS-Frostbedarf das unnötige AUS mit anschließendem EIN vermeiden. Frostbedarf behält Vorrang, der Raumstatus wird Ein und Dauer-Aus wird nicht wiederhergestellt.
- Alarm-Init: Beschreibung des gemeinsamen Kalenderabrufalarms unabhängig von ChurchTools formuliert; Kommentar an die vier Standardalarme angepasst.
- Addon-Alarmanzeige: Deutsche Umlaute und ß in externen Namen und Meldungstexten als HTML-Entities ausgeben, ohne gespeicherte Alarmtexte oder die übrige Zeichenkodierung zu verändern.
- Lokale Prüfung der Wetter-Abrufzeitzeile an die bereits vorhandene HTML-Struktur der gemeinsamen Hinweisblöcke angepasst. Die Erwartungen an Zeitwerte, Warnungen und fehlende Werte bleiben unverändert.
- HeizkalenderInstallation: Das Präfix wird pro Host gespeichert. Beim Wechsel in der Host-Auswahlliste lädt der Installer das zugehörige Präfix. Fehlt ein gespeicherter Wert, wird das Präfixfeld geleert.
- Protokollsicherung: Fehlende Datenpunkte können beim Formatieren archivierter Werte keinen ungeschützten ID-Aufruf mehr auslösen.

## [2026-12-07]

### Geändert

- Skripte: Vergleiche und Negationen für die CCU-Auswertung explizit geklammert, Reststrings mit Substr ohne Längenargument gelesen und Sensorobjekte vor der Typprüfung abgesichert.
- Addon: Version 0.13.4
- HeizkalenderInstallation: Version 5.4.0
- Skript 3 schaltet CCU-Systemvariablen in H und S sowie nach der Temperaturquelle in HS. Modus V entfällt.
- HeikalenderInstallation: Der Installer bietet boolesche Systemvariablen in S an und übernimmt vorhandene V-Räume beim Einlesen als S.
- Addon: Der Add-on-Vorlaufrechner bietet nur H- und HS-Räume an und fragt nur für diese Räume die Temperaturquelle ab.

## [2026-12-06]

### Geändert

- Addon: Version 0.13.3
- HeizkalenderInstallation: Version 5.3.2
- HeizkalenderInstallation: Anlegen von Alarm Variablen etwas korrigiert. Internal(false) gesetzt und Wertezuweisung erst am Ende, des Anlegens.

### Hinzugefügt

- Skript 2: HK-Alarm-Temperaturabfrage eingeführt.
- HeizkalenderInstallation: HK-Alarm-Temperaturabfrage hinzugefügt
- Addon: HK-Alarm-Temperaturabfrage und alle OpenCCU watchdog Alarme hinzugefügt

## [2026-12-05]

### Geändert

- Alarmvariable von `HK1-Alarm-Termineinlesen` umbenannt nach `HK1-Alarm-Termineinlesen`
- HeizkalenderInstallation: Umbennenung der Alarmvariablen
- HeizkalenderInstallation: Version 5.3.1
- Addon: Version 0.13.2

## [2026-12-04]

### Geändert

- Skript 1: Google, ChurchDesk, iCal-Variante Aktivierung von Alarmvariablen ergänzt
- HeizkalenderInstallation: Version 5.3.0
- HeizkalenderInstallation: Anlegen neuer Alarmvariablen
- Skript 1: ChurchDesk iCal. Bei einem Lesefehler einer Ressource werden die Daten der alten Schaltliste übernommen.
- Skript 3: Optimierung der Nutzung der Aktorenliste. Zentrale Verwaltung Doppelten Code entfernt.

## [2026-12-02]

### Geändert

- HeizkalenderInstallation: Version 5.2.2
- HeizkalenderInstallation: Export Funktion für alle Skripte eingebaut. (Option -export)

### Hinzugefügt

- Optionale Alarmvariablen für Protokollsicherung, endgültigen Open-Meteo-Abruffehler und nicht verarbeitbare ChurchTools-Antworten. Manuelle Initialisierung legt sie inaktiv an und erhält vorhandene Objekte. Identische gesetzte Meldungen werden nicht erneut ausgelöst; geänderte Texte ersetzen die Meldung ohne Rücksetzung. Spätere Erfolge quittieren nicht automatisch. Die bisherigen Speicher-, Wetter- und Kalenderabläufe bleiben erhalten.
- Addon: Gemeinsamer Warnblock direkt unter dem Menü auf allen sieben HTML-Seiten. Jede gesetzte Alarmvariable der ausgewählten HK-Installation erhält eine Meldungszeile. Gewöhnliche Logikvariablen und Geräte-Servicemeldungen bleiben ausgeschlossen; ohne Alarme bleibt die Anzeige verborgen. Datenabfrage und Anzeige sind rein lesend.
- Lokale Tcl-, ReGa-Quellblock- und CGI-Mocktests für Alarmselektion, Kodierung, Fehlerpfade, Wiederholungen, manuelle Einrichtung und die seitenweite Anzeige.
- Manuelles Addon-Testskript für einen oder zwei isolierte Testalarme, mit Rücksetzmodus nur für diese Testwerte. Die Alarm-Initialisierung folgt der Formatierung der bestehenden Init-Skripte; vorhandene Alarmobjekte bleiben unverändert.
- ChurchTools: Optionale Logik-Systemvariable `HK1-Sonderbefehle-Sperren` zum Überspringen sämtlicher Kalender-Sonderbefehle. Nur Wahr aktiviert die Sperre; Falsch oder fehlend erhält die bisherige Auswertung. Das manuelle ChurchTools-Init-Skript legt die Variable bei Neuanlage mit Falsch an und erhält bestehende Werte; der Windows-Installer bleibt unverändert. Zugehörige lokale Quelltext- und Modellprüfungen ergänzen die Abdeckung.

### Geändert

- Addon-Version auf 0.13.1 erhöht für den Alarmnamen `HK1-Alarm-Termineinlesen`, den angepassten Anzeigetitel und die zugehörigen Dokumentationslinks.
- ChurchTools-Initialisierung: Standardwert von `HK1-Sonderbefehle-Sperren` auf Falsch gesetzt. Die Sperre bleibt eine ausdrücklich zu aktivierende örtliche Sonderlösung; vorhandene Werte, insbesondere eine bereits aktive Sperre, bleiben unverändert.
- Alarmvariable für ChurchTools in `HK1-Alarm-Termineinlesen` umbenannt; Addon-Anzeigetitel, Dokumentationslinks und Tests folgen dem neuen Namen. Bereits eingerichtete Variablen müssen manuell umbenannt werden. Kommentar und Dokumentation beschreiben die native Alarmkonfiguration ohne unbelegte Gleichsetzung mit dem WebUI-Anlegeweg; andere Kalenderquellen bleiben unverändert.
- Addon-Version auf 0.13.0 erhöht. Bestehende Seitenhinweise verwenden das blaue (i)-Muster; Warnungen das gelb/orange Warning-Muster. Fehlgeschlagene Alarmabfragen werden als Hinweis kenntlich gemacht, nicht als leere Alarmliste. Drei neue Dokumentationslinks in der Systemvariablenansicht ergänzen die Alarmbeschreibung.
- Addon-Version auf 0.12.1 erhöht; die Systemvariablenansicht verlinkt `HK1-Sonderbefehle-Sperren` auf den neuen Dokumentationsabschnitt, auch bei einem Installationspräfix.

### Behoben

- Dokumentation: Im Modus HS ausdrücklich auf die fehlende automatische Grundtemperaturhaltung und den fehlenden kalenderunabhängigen Frostschutz hinweisen. Die allgemeine Beschreibung der Temperaturhaltung auf den Thermostatmodus und eine verfügbare Wärmeversorgung begrenzen.

## [2026-11-30]

### Hinzugefügt

- Doku: Probleme eingrenzen und melden ergänzt

## [2026-11-29]

### Hinzugefügt

- Wetter- und Init-Skripte: Gezielte Quelltextprüfungen für sieben Stringverkettungen und die unveränderten, indexgleichen Initialisierungsarrays.
- Addon: Gezielte lokale CGI-Fehlerseitentests für HTML-Escaping und einheitliche Zeichensatzangaben.
- Protokollsicherung: Gezielte lokale Prüfungen der Shell-Argumente für konfigurierte Pfade, Präfixe und vorhandene Dateinamen mit Sonderzeichen.
- Skript 2: Gezielte lokale Prüfungen der bereinigten Ressourcenzuordnungsmeldung und beibehaltenen Raumversätze.
- Heizkalender-Testskript: Gezielte lokale Prüfungen der Status-, Schaltlisten- und VorzeitAus-Beschriftungen, der modusspezifischen Steuerobjekt-Diagnose sowie der weiteren Ausgabelabels und Bereinigungen.
- Addon-Rechner: Gezielte lokale Fehlerpfadtests für Zahlenformatierung und Rohtext-Ersatzwerte aller sechs globalen Parameter.
- Addon: Optionale, manuell gepflegte Zeichenketten-Systemvariable `HK-Addon-Prefix` zur Auswahl einer Installation mit Namenspräfix. Fehlend oder leer bleibt der bisherige Betrieb ohne Präfix erhalten; Installer und Init-Skripte pflegen die Auswahlvariable nicht.
- Addon: Lokale CGI-Mocktests für die Präfixauswahl, Raumzuordnungen, Sonderdarstellungen und Heizkurven-Protokollquelle.

### Geändert

- Addon-Version auf 0.12.0 erhöht: Die Raumübersicht verwendet ausschließlich die berechneten Heiz-/Schaltvorgänge aus `HK2-Schaltliste`. Vorlauf und Heizbeginn stammen aus demselben chronologisch ersten Raumtermin. Die bisherigen Zugriffe auf HK1-Termine, Ressourcen-/Raumgruppenlisten und die optionale `HK2-Schaltzeiten` entfallen; aktuelle Sensorwerte und Raumstatus bleiben erhalten.
- Wetter- und Init-Skripte: Stringverkettung mit # vereinheitlicht und Einrichtungshinweise zu ChurchTools-Zugangsvorgaben sowie zur Protokollarchivierung präzisiert. Abläufe, Variablendefinitionen und Standardwerte bleiben unverändert.
- Dokumentation: Variablenliste von Skript 3 an die tatsächlichen Zugriffe angepasst und das optionale Tool für Aktionen nach dem CCU-Neustart ergänzt.
- Git-Ignore: Den lokalen Ordner `Handbücher/` und die lokale `.gitleaks.toml` von der Versionierung ausnehmen.
- Addon-Version auf 0.11.3 erhöht; Dokumentation der Rechnerbreiten an die vorhandene CSS-/Canvas-Berechnung angepasst.
- ChurchTools-Skript: Fünf verbliebene Präfix-Stringverkettungen mit # statt + vereinheitlicht. Kalenderabruf und Debugausgaben bleiben unverändert.
- Skript 2: Lokale Neustartprüfungen an die bereits vorhandenen vier Laufzeitvariablen angepasst und den isolierten Fake-Test vor jedem Fall vollständig zurückgesetzt. Keine Änderung der produktiven Neustartlogik.
- Addon-Version für die Rechner-Fehlerpfadkorrektur auf 0.11.2 erhöht.
- Addon-Version auf 0.11.1 erhöht, einschließlich der CRLF-Korrektur nach 0.11.0.
- Addon: Raumübersicht, Heizkurvenkontrolle, Rechner, Grundeinstellungen und Systemvariablen berücksichtigen den ausgewählten Präfix. Dokumentationslinks verwenden die Basisnamen, Listenreferenzen behalten vollständige CCU-Namen. Allgemeine Logansichten und Archivdateipfade bleiben unverändert.

### Behoben

- Addon: Leere Einträge in `HK2-HKG-Liste` als „(keine Raumzuordnung)“ anzeigen, damit die positionsbasierte Zuordnung erhalten bleibt.
- Addon: ReGa-Fehlerseiten mit ISO-8859-1-Header, passendem Meta-Tag und HTML-geschütztem Fehlertext ausgeben. Ungenutzte aktuelle Außentemperaturabfrage im Rechner entfernt und veraltete USB-/Schwellenkommentare berichtigt. Normale Ansichten, JavaScript und CSS bleiben unverändert.
- Protokollsicherung: Apostrophe auch bei Prüf-, Such-, Lese- und Löschaufrufen korrekt an die Shell übergeben, ungenutztes aktDateTime entfernen sowie Kommentare und die Dokumentation der Dateidatumsbildung präzisieren. Dateinamen, Loginhalt und Rotation bleiben unverändert.
- Skript 2: Ungenutzte Aktorenlisten-Deklaration entfernt, fehlende Ressourcen-ID und das Überspringen ihres Schaltlisteneintrags korrekt melden sowie Kommentare zu festen S/V-Raumversätzen und die Variablenliste berichtigen. Berechnung und Fehlerbehandlung bleiben unverändert.
- Kommunikations-Tool: Logging-Vorgabe und globale Kanalabruf-Budgets korrekt erläutert, CONFIG_PENDING als Statusabruf statt als Übertragung beschrieben und Stringverkettung mit # vereinheitlicht. Die Vorgabe 0 übernimmt HK-Logging; die beiden Fünfergrenzen zählen Kanalaufrufe, nicht Geräte. Statusabrufe, Grenzen und Auswahlstrategie bleiben unverändert.
- Reboot-Tool: Ungenutzte Ausgabedeklarationen entfernt und den Kommentar zum verzögerten Neustart direkt dem Reboot-Befehl zugeordnet. Das ausführbare Verhalten bleibt unverändert.
- Heizkalender-Testskript: Dauer-Aus und Dauer-Ein richtig benennen, Steuerungswerte von Temperaturwerten unterscheiden sowie Außentemperatur, Isttemperatur und VorzeitAus korrekt beschriften. HS-Temperaturquelle getrennt von Schaltaktoren benennen und bei der Steuerobjekt-Diagnose Solltemperatur, Schaltzustand beziehungsweise Variablenwert passend zum Modus auslesen. Weitere Ausgabelabels und Kommentare berichtigen, fünf ungenutzte Parameterdeklarationen entfernen und vor der Weitergabe unmaskierter Zugangsdaten warnen. Keine Schaltbefehle oder Maskierung ergänzen.
- Addon-Rechner: Bei fehlgeschlagener Zahlenformatierung den vorgesehenen Rohtext-Ersatzwert übernehmen. Das bisherige zweite `catch`-Argument wurde als Variablenname statt als Fehlerbehandlung interpretiert.
- Heizgruppen-Tool: Den Istmodus direkt mit dem konfigurierten Zielmodus vergleichen, damit auch Urlaub auf Manuell zurückgesetzt wird. Auto-/Manuell-Vorgaben, Raumlisten, Wildcards und die optionale Systemvariable bleiben erhalten; bereits passende Gruppen erhalten keinen erneuten Modusbefehl.
- Addon: Abschließendes CR in den Präfixmetadaten entfernen. Bei CRLF-Zeilenenden wurde es als Teil des Installationspräfixes übernommen, wodurch Raumnamen ihren ersten Buchstaben verloren und weitere Präfixauswertungen fehlschlugen.
- Reboot-Tools: Ungenutzte Logging-Vorgaben entfernt und irreführende Kommentare sowie den Titel des Tools für Aktionen nach dem Neustart berichtigt. Das ausführbare Verhalten bleibt unverändert.

## [2026-11-26] Release

### Geändert
- HeizkalenderInstallation: Version 5.2.1

### Behoben
- HeizkalenderInstallation: Min/Max Werte waren zum Teil nicht korrekt definiert oder wirksam.

### Hinzugefügt

- Heizkalender-Dokumentation: KI Optimierung der Vorheizzeiten

## [2026-11-25]

### Hinzugefügt

- Addon-Raumübersicht: Kleines `index.js` und die Checkbox „Alle aufklappen“ im Spaltenkopf „Termin“ zum gemeinsamen Auf-/Zuklappen der Termindetails, ohne erneuten Seitenabruf. Einzelumschaltungen werden einschließlich Mischzustand berücksichtigt.

### Geändert

- Addon-Version auf 0.10.7 erhöht.
- Addon-Raumübersicht: Mehrere Termine pro Raum standardmäßig aufgeklappt anzeigen, auch ohne JavaScript. Die chronologische Reihenfolge bleibt erhalten; die Checkbox ist nur bei wirksamem JavaScript und vorhandenen Mehrfachterminen sichtbar.
- Addon-Raumübersicht: Die Checkbox sitzt platzsparend direkt im Spaltenkopf statt in einem separaten Filter-Fieldset. Die Temperaturinfo bleibt als eigene Zeile oberhalb der Tabelle, der erklärende Hinweis zu Vorlauf und Heizbeginn separat darunter.

### Behoben

- Heizkurvenkontrolle: Ereignismerker, Maximaltemperatur und Temperatur-Logzeitpunkt beim Wechsel in eine getrennte Heizphase zurücksetzen, auch ohne beobachteten Aus-Lauf. Zusammenhängende Heizintervalle bleiben eine gemeinsame Phase.
- Heizkurvenkontrolle: Das späteste Original-Terminende aller direkt oder indirekt verbundenen Heizintervalle berücksichtigen, ohne getrennte zukünftige Phasen oder entfernte Termine einzubeziehen. Stündliche Temperaturprotokolle und die bestehende Auswahl des Bezugstermins bleiben erhalten.

## [2026-11-24]

### Geändert

- Heizkalender-Installation:Version 5.2.0
- Heizkalender-Installation: Anlegen und Ändern von Variablen wurde vereinfacht. Es gibt nur noch eine Textdatei, die alle Grundwerte steuert. Eine entsprechende Excel Tabelle befindet sich nun auch im Projekt

## [2026-11-23]

### Hinzugefügt

- Wetterabrufzeit: Letzten erfolgreichen Open-Meteo-Abruf speichern und im Addon mit Aktualitätswarnung anzeigen, ohne das Heizverhalten zu ändern.
- Addon-Pakete enthalten ein SHA256-Manifest der archivierten regulären Dateien zur Integritätsprüfung durch OpenCCU.
- Heizkurvenkontrolle: Gesucht wird immer nur ein relevanter Raumeintrag in der Schaltliste,. Alle anderen können wir ignorieren.
- Heizkurvenkontrolle: Stündliche Protokollierung der aktuellen Raumtemperatur.
- Heizkurvenkontrolle im Addon: Zusätzliche Raumtemperatur-Zeilen standardmäßig ausblenden und über eine Checkbox nach dem Ereignisfilter einblenden.

### Geändert

- Addon-Version auf 0.10.6 erhöht.
- Historisches Addon-PRD nach `docs/archiv/` verschoben und als unverbindlichen Entwurf gekennzeichnet.
- Skript 2: Kernellaufzeit direkt aus dem ersten `/proc/uptime`-Ausgabefeld mit `ToFloat()` lesen; zusätzliche zeichenweise Zahlenprüfung entfernt. Wartefrist und Ersatzberechnung bleiben bestehen.
- Wetterabrufzeit als lesbaren lokalen Datum-/Zeittext speichern und im Addon auswerten; bisheriges Unixsekundenformat ohne Übergangsunterstützung ersetzt.
- Skript 3: Zusätzliche Gesamtprüfung vor normalem EIN zurückgenommen; vorhandene Aktoren trotz fehlender anderer Steuerobjekte wieder einzeln ansteuern. Fehlerprotokollierung und bisheriges Statusverhalten bleiben erhalten.

### Behoben

- Heizkurvenkontrolle: Wenn ein Termin in der AUS Phase ist, darf er für einen Heizbeginn nicht berücksichtigt werden. Er gehört vermutlich zu einem späteren SListen Eintrag.
- Skript 3: Ungültige oder leere Steuerkonfiguration verhindert im normalen H/HS-Einschaltpfad Befehle und Status EIN.
- ChurchDesk-iCal: Zertifikatsprüfung nicht mehr deaktiviert; Abruffehler warnen bei aktiviertem Logging vor fehlenden Ressourcenterminen.
- iCal: Monatspositionen, Wochenintervalle mit BYDAY und lokale TZID-Uhrzeiten korrigiert; Monatskandidaten nach UNTIL werden nicht übernommen.
- Google: Abrufgrenzen an lokale Tagesgrenzen und Vor-/Nachlauf angepasst, Zeitzonenversätze je Grenze berücksichtigt und unvollständige Ergebnisseiten gemeldet.
- Skript 2: Bei Temperaturwert 0 alte Planung erhalten; ohne Planung ab einer Stunde Kernellaufzeit mit dem Maximum aus Grund- und Außentemperatur rechnen. Bei unlesbarer Laufzeit weiter warten.
- Addon-Installation: Erforderliche Dateioperationen und Web-Symlink prüfen; Fehler protokollieren und mit Status 1 abbrechen. Erfolg bleibt Status 0, ohne automatisches Rollback.
- Heizkalender-Dokumentation: Berechnung und Aktorsteuerung getrennt beschrieben; Vorheizformeln, Beispiele, Raum- und Listenformate sowie Sonderbefehle berichtigt und Grenzen der Raumkennung dokumentiert.
- Addon- und Installer-Dokumentation: Rechnerdiagramme, Logfilter, Versionsabruf und Tool-Updates berichtigt; Update- und Einrichtungshinweise präzisiert.

## [2026-11-20]

### Geändert
- Docs: Erläuterung zu HK1-Vorlaufzeit verbessert.
- HeizkalenderInstallation: Version 5.1.2

### Behoben

- Skript 1 Google: Berechnung Nachlaufzeit war inkorrekt. Diese war immer 0.
- Skript 1 iCal: RRULE WEEKLY Berechnung war falsch. Es wurden aufeinanderfolgende Tage errechnet
- HeizkalenderInstallation: Installation berücksichtigt nur noch Variablen, die in unser Namensschema passen.
- HeizkalenderInstallation: Einige Variablen sollten nicht sichtbar sein.
- HeizkalenderInstallation: Das Update Skript enthielt überflüssigen Code, durch Variablen wurde die Struktur extrem vereinfacht.
- HeizkalenderInstallation: Beim Aktualisieren der Variablen kann es zu einem Syntax Fehler beim Update kommen.

### Hinzugefügt

- Skripte: HK1-Vorlaufzeit wird automatisch vergrößert bei Bedarf

## [2026-11-19]

### Hinzugefügt

- Skripte: Skript2 korrigiert HK1-Vorlaufzeit, wenn eine längere Vorheizzeit benötigt wird.
- Addon: Vorheizzeit-Rechner: Außentemperaturgrenze schaltet Vorheizzeit im Raumvergleich und Zeitbalken auf 0; Diagramme zeigen Hinweistext statt leerem Canvas.
- Addon: Vorheizzeit-Rechner: Ist-Temperatur wird beim Seitenaufruf mit dem Sensorwert des ersten Raums vorbelegt (Fallback 18 °C).
- Skripte: `HK-SystemProtokoll sichern.hsc`: Fehlermeldungen werden per `logger -p user.err` ins syslog geschrieben; Erfolgsmeldung per `logger -p user.info` (`HK-Protokollsicherung: Alles fertig`).

### Geändert

- HeizkalenderInstallation: Version 5.1.1
- HeizkalenderInstallation: Vorlaufzeit in den Settings ergänzt.
- HeizkalenderInstallation: Sicherheitsrelevante Variablen nicht mehr protokollieren.
- Addon: Vorheizzeit-Rechner: Außentemperatur-Feld wird mit dem Durchschnittswert (`HK2-Aussentemperatur`) vorbelegt, nicht mehr mit dem Aktuell-Wert; entspricht dem Verhalten von Skript 2.
- Addon: Vorheizzeit-Rechner: Extrapolation jenseits der Kurvenstützwerte setzt die äußere Gerade fort statt den Randwert zu verwenden; entspricht dem Verhalten von Skript 2.
- Addon: Startseite: Statusanzeige unterscheidet jetzt vier Zustände (`Ein`, `Aus`, `Dauer-Ein`, `Dauer-Aus`); `Dauer-Ein` wird wie `Ein` aktiv hervorgehoben.
- Skripte: `HK-SystemProtokoll sichern.hsc`: USB-Pfad auf `/media/usb0` geändert (CCU-Default-Symlink auf ersten USB-Stick); muss mit `usb_dir` in `hklog.cgi` übereinstimmen.
- Addon: `hklog.cgi`: USB-Pfad auf `/media/usb0` angepasst.

### Behoben

- Skripte: `HK-SystemProtokoll sichern.hsc`: Apostrophe in Log-Daten und Dateinamen werden korrekt maskiert (`printf` statt `echo -n`); Schreiben ist synchron (kein `&`); bei Schreibfehler wird Dateiname und Fehlerausgabe protokolliert und das Skript bricht ab.
- Skripte: `HK-SystemProtokoll sichern.hsc`: Verfügbarkeitsprüfung des USB-Pfads verwendet jetzt `test -d` statt `mount | grep`; funktioniert auch bei Symlinks (z.B. `usb0 -> usb1`).
- Skripte: `HK-SystemProtokoll sichern.hsc`: Fehlerprüfung nach `system.Exec` verwendet `stderr` statt `echo $?`; `echo $?` lieferte in der CCU-Umgebung keinen verwertbaren Rückgabewert.


## [2026-11-17] Release

### Geändert

- HeizkalenderInstallation: Version 5.1.0
- Addon: Version 0.10.3
- HeizkalenderInstallation: Außentemperatur aktuell ergänzt.

## [2026-11-15]

### Hinzugefügt

- AT-Skript: Momentanwert der letzten vollen Stunde wird in optionale Variable `HK2-Aussentemperatur-Aktuell` geschrieben.
- Init-Skript 2+3: Neue Variable `HK2-Aussentemperatur-Aktuell` wird angelegt.
- Addon hkkurve.cgi: AT-Spalte zeigt Durchschnitt aus `HK2-Aussentemperatur`, in eckigen Klammern den Aktuell-Wert aus `HK2-Aussentemperatur-Aktuell` (z.B. `1.8 °C [akt 1.6 °C]`).
- Addon: Version 0.10.3.

### Geändert

- AT-Skript: Wechsel von `icon_seamless` auf DWD ICON-D2 (`dwd-icon`-Endpunkt, `models=icon_d2`, 2,2 km Auflösung, alle 3h aktualisiert); `past_days` von 2 auf 1 reduziert; maximale `stundenZurueck` von 48 auf 24 begrenzt.

### Behoben

- Heizkurvenkontrolle: Letzter Listeneintrag wurde nicht gefunden (fehlendes abschliessendes `#` in Suche).
- Heizkurvenkontrolle: Absturz bei gelöschter Raumvariable — Null-Check für `dom.GetObject(RVN)` ergänzt.
- Heizkurvenkontrolle: Heizbeginn eines zweiten überlappenden Eintrags wurde unterdrückt — Status-Reset auf Bit 5 bei neuem Heizvorgang.
- Heizkurvenkontrolle: Zieltemperatur konnte ohne aktiven Heizvorgang geloggt werden — Bit-0-Guard ergänzt.
- Addon: Heizkurvenkontrolle-Seite lieferte Rega-Redirect wegen ungültigem Kommentarzeichen (`!#`) in Tcl-Datei.
- Addon: `gt_fmt` blieb bei nicht-numerischem `HK2-Grundtemperatur`-Wert ungesetzt — Fallback-Zuweisung vor `catch` ergänzt.
- Skript 3: AUS-Befehl wird bei überlappenden Terminen unterdrückt, wenn ein
  anderer aktiver Eintrag für denselben Raum existiert. Verhindert unnötige
  AUS/EIN-Zyklen (z.B. Flur mit 3 Buchungen).
- Heizkurvenkontrolle: RaumParameter-Verlust im bearbeiteteRaeume-Guard bei 3+
  überlappenden Einträgen behoben — verursachte falsches Heizbeginn alle 5 min.

### Hinzugefügt

- Heizkurvenkontrolle: Feld 3 (`ausTerminMax`) in RaumParameter — trackt das
  späteste Terminende bei überlappenden Buchungen. Terminende-Event und
  Zieltemperatur-Guard nutzen den letzten statt den ersten Termin.

## [2026-11-12]

### Hinzugefügt

- HeizkalenderInstallation: Kurvenanpassung ergänzt
- HeizkalenderInstallation: Spin-Buttons für 0.1 Werte arbeitet evtl. nicht korrekt.
- HeizkalenderInstallation: Version 5.0.6

## [2026-11-12]

### Hinzugefügt

- Addon: Vorheizzeit-Rechner: Globale Parameter `HK2-Grundtemperatur` und `HK2-A.Temp.Grenze` werden aus der CCU geladen und als Eingabefelder angezeigt.
- Addon: Vorheizzeit-Rechner: Außentemperaturgrenze erscheint als rote gestrichelte Linie im Heizkurven-Verlauf-Diagramm.
- Addon: Vorheizzeit-Rechner: Ist-Temperatur wird beim Raumwechsel automatisch aus dem Thermostat-Sensor des gewählten Raums vorbelegt (Fallback 18 °C).
- Addon: Vorheizzeit-Rechner: Grundtemperatur-Fallback für Räume ohne individuelle Abweichung verwendet `HK2-Grundtemperatur` statt fest codierter 10 °C; ändert sich der globale Wert, aktualisiert sich das Raumfeld live.

### Geändert

- Addon: Vorheizzeit-Rechner: Ergebnis-Tabelle zeigt `V_gesamt` statt `V`; `V_global`-Zeile entfernt, Legende behält beide Einträge.
- Addon: Vorheizzeit-Rechner: Zeitanteile-Balken beschriftet `V_raum+V_global` und `HK2 · f1 · f2`.
- Addon: Heizkurvenkontrolle: Log-Parser unterstützt das neue Log-Format von `HK-Heizkurvenkontrolle.hsc` (`RaumName - Ereignis: ...`); Rückwärtskompatibilität mit dem alten Format erhalten.
- Addon: Version 0.10.0.
- Heizkurvenkontrolle: Code-Review-Korrekturen: 5 ungenutzte Variablen entfernt (`OffsetAT`, `ATG`, `Flag_Hand_Temp`, `Flag_Hand_Grundtemp`, `RIDINamen`), `vrp+` auf `vrp#` vereinheitlicht, Guard-Bedingung korrigiert, Heizbeginn-Reset präzisiert.
### Behoben

- Heizkurvenkontrolle: Fix bei mehreren Terminen je Tag.
- Addon: 0.9.1
- Addon: Anpassung an neues Format der Ausgabe

## [2026-11-11]

### Behoben

- Skript2: Am Ende der Heizzeit kam es zu dem Effekt, dass ein Termin evtl. nicht mehr in die Heizliste aufgenommen wurde. Aber bei einer leeren HK2-Heizliste wird, jeder Termin aus der HK1-Schaltliste wieder übernommen. Das brachte dann auch die Heizkurvenberechnung durcheinander.

### Geändert

- Heizkurvenkontrolle: basiert jetzt auf HK2-Schaltliste
- Heizkurvenkontrolle: Konsistenz der Logs garantiert
- Heizkurvenkontrolle: Behandlung mehrere Termine an einem Tag verbessert

## [2026-11-10]

### Hinzugefügt

- Skript2: Kurvenanpassungsfaktor über optionale Systemvariable `HK2-Kurvenanpassung` konfigurierbar (0,3..1,0, Vorgabe 0,8). Fehlt die Variable, bleibt das Verhalten unverändert. Empfohlener Wert 0,6 für Brennwertkessel mit schwerer Bausubstanz.

### Geändert

- HeizkalenderInstallation: merkt sich die Verbindungen in einer MRU liste. Vorteilhaft wenn man mehrere CCUs pflegt.
- Skript2: Wenn die minimale Vorheizzeit greift wird auch die Berechnung angepasst und nicht nur [mindest] angezeigt.
- Heizkurvenkontrolle: Korrektur bei mehreren Terminen je Tag.

### Behoben

- Heizkurvenkontrolle: Doppeltermin-Guard auf `bearbeiteteRaeume` umgestellt (war `RaumListe`). Der alte Guard übersprang Räume fälschlich in Folgeläufen, weil `RaumListe` Bit 0 aus dem letzten Lauf noch gesetzt hatte. Folge: nach Heizbeginn wurden keine Log-Einträge mehr geschrieben. Fix: Guard prüft jetzt nur innerhalb des aktuellen Skriptlaufs.
- Addon: Vorheizzeit-Rechner: Raum-Dropdown zeigte keine Räume mit HomeMatic-IP-Geräten und bei Gruppeneinträgen fehlten einzelne Räume. Filter korrigiert auf Modus (H/HS/S), Gruppen-Einträge mit `+`-Trennzeichen werden korrekt aufgelöst.

### Hinzugefügt

- Addon: Neuer Vorheizzeit-Rechner (`hkrechner.cgi`) — simuliert die Vorheizzeitberechnung
  für einen frei konfigurierbaren Raum; clientseitig in `hkrechner.js` / `hkrechner.css`.

## [2026-11-09]

### Geändert

- Heizkurvenkontrolle: Zieltemperatur wurde evtl. nicht angezeigt
- Skript2: minimale Vorheizzeit eingebaut
- HeizkalenderInstallation: Raum Daten um minimale Vorheizzeit erweitert.
- Anpassung der Doku
- HeizkalenderInstallation: Version 5.0.4

## [2026-11-08]

### Hinzugefügt

- Skript2: Konfigurierbare Mindest-Vorlaufzeit pro Raum als dritter Wert im `Vorheizzeit*Faktor`-Feld der Raumvariablen (`Vorheizzeit*Faktor*MindestMinuten`, Default 15 min). Verhindert, dass Räume, deren Isttemperatur nahe an der Zieltemperatur liegt, nur wenige Minuten Vorlaufzeit erhalten. Greift die Untergrenze, erscheint `[Mindest]` im HK-Log.
- Addon: Neue Spalte "Mindest-Vorlauf (min)" in sysvars.cgi und hkconfig.cgi; Default 15 wird kursiv angezeigt.

### Geändert

- Skript2: `faktor1`/`faktor2` in `faktor1HK2Kurve`/`faktor2HeizBedarf` umbenannt.
- Addon: Version 0.9.0

## [2026-11-07]

### Geändert

- HeizkalenderInstallation: Maximum und Minimum für Vor- und Nachlauf auf 16h erweitert.
- HeizkalenderInstallation: Version 5.0.3
- Systemprotokoll sichern: Verwendung von Single Quotes um eine Ersetzung durch die Shell zu vermeiden.
- Skript1: Alle Nachlaufzeiten werden nun automatisch berechnet berechnet und das Einlesen (verleiben der Termine) werden automatisch berücksichtigt.
- Skript2: Fallback auf den vorherigen Berechnungswert oder warten auf korrekte Neuberechnung, wenn keine Isttemperatur ermittelt werden kann.


## [2026-11-06]

### Geändert

- Skript2: Anpassung der Kürzung der Vorheiztemperatur Aufgrund der erreichten Isttemperatur. Wir schaffen hier eine Näherung an eine logarithmische Sättigungskurve. Der Kurvenbauch kann angepasst werden.
- Skript3: Nachtschaltung berücksichtigt Dauer-Ein/Aus falsch.
- Skripte: Code Hardening
- Skripte: Diverse Fixes Aufgrund einer statischen Code-Analyse
- Heizkurvenkontrolle: Terminende-Doppellog verhindert.
- Skript2: SDFlag-Parsing in der Freeze-Wiederherstellung korrigiert.

## [2026-11-05]

### Geändert

- Skript3: Starke Optimierung der Sonderbefehle (nur noch ein Schaltblock).
- Skript2+3: Außentemperaturgrenze wird nun in Skript2 behandelt und nicht mehr im Schaltteil.
- Skript2+3: Logging verbessert und vereinfacht.
- Doku: Anpassungen

## [2026-11-03]

### Geändert

- Skripte: Aufteilung Skript 2 (Berechnen-Schalten) in neu Skript 2 (Berechnen) und Skript 3 (Schalten)
- Skripte: Neue Systemvariable HK3-Log, HK3-Logging, HK2-Schaltliste
- Init-Skripte: Anpassung für neue Variablen
- Doku: Anpassung der Doku an neues Skript 3
- HeizkalenderInstallation: Anpassung an neue Systemvariablen und Skript3

## [2026-11-02]

### Hinzugefügt

- Doku: RRD4J-Diagrammexport dokumentiert, DumpRRD.java nach Tools verschoben
- Doku: Eigenständiges Dokument `heizkalender/messdaten-auswertung.md` für Messdaten-Auswertung, Verlinkung aus Anwenderhandbuch und Entwickler-Doku

### Geändert

- HK-Heizkurvenkontrolle: Außentemperatur (AT) wird bei allen 5 Events mitgeloggt (für Regressionstest Sättigungsmodell)
- HK-Heizkurvenkontrolle: Zieltemperatur-Event wird am Terminende nachgeholt, falls im 5-min-Zyklus verpasst
- Addon: Logo von hk-logo-300.png auf hk-logo-200.png gewechselt und Darstellungsgröße auf 50px reduziert, alte Datei entfernt
- Addon: H1 Überschriften entfernt, da doppelt zu Menüeinträgen
- Addon: sysvars.cgi: Execute-Bit entfernt (644 statt 755)
- Addon 0.7.7: Mobile-Responsive CSS
- Addon: Einheitliches Layout für alle Seiten (Mobile + Desktop)
- Addon: hkkurve.cgi: Max-Temperatur und Außentemperatur als getrennte Spalten anzeigen (rückwärtskompatibel mit alten Log-Einträgen, die nur Max oder nur AT enthalten)
- Doku: Thermostat-Regelung bei Übertemperatur präzisiert (#73)

### Behoben

- Addon: index.cgi: Spalte „Vorlauf" zeigte bei Räumen mit mehreren Einträgen in `HK2-Schaltzeiten` den falschen Wert (Gruppenräume können mehrere Einträge in beliebiger Reihenfolge haben); es wird jetzt der Eintrag mit dem frühesten Einschaltzeitpunkt gewählt
- Addon: index.cgi: Hinweistext unter der Tabelle zu „Vorlauf" und „Heizen ab" korrigiert
- Addon: index.cgi: Spalte „Modus" ans Ende der Tabelle verschoben
- Addon: heizkalender.css: `vertical-align: top` für Tabellenzellen ergänzt
- Addon: sysvars.cgi: Klasse `hk-nowrap` zur Systemvariablen-Tabelle ergänzt
- Addon: sysvars.cgi: implizite Defaults für Faktor und Grundtemperatur anzeigen, wenn keine individuellen Werte gesetzt sind
- Addon: CSS: Navigationsleiste bricht auf schmalen Displays um

## [2026-10-29]

### Hinzugefügt

- Addon: Zieltemperatur-Ereignisse in der Heizkurvenkontrolle werden nach Vorlaufzeit eingefärbt: grün (perfekt), gelb (akzeptabel), rot (kritisch) (#67)
- Addon: Optionale Systemvariable `HK2-HKK-Zieltemperatur` zur Anpassung der Farbschwellen (Format: `Kritisch-vor;Perfekt-von;Perfekt-bis;Kritisch-nach`, Default: `-45;-20;5;15`)
- Tool-Skript `Tools/HK2-HKK-Zieltemperatur-anlegen.hsc` zum Anlegen der Variable auf der CCU
- Doku: Zentrale Modus-Beschreibungen (H/HS/S/V) und Checkliste „Neuen Modus einführen" in der Entwickler-Dokumentation
- `HeikalenderInstallation.exe`: legt nun auch die neuen Variable `HK2-HKK-Zieltemperatur`

### Geändert

- `HK2-HKK-Zieltemperatur`: Version 4.3.0
- `HeikalenderInstallation.exe`: Logdateien wurden evtl. nicht vollständig geschrieben.
- Addon: Version 0.7.6
- Addon: Heizkurvenkontrolle verwendet statt individueller Ereignisfarben einen alternierenden Zeilenhintergrund. Nur Zieltemperatur-Ereignisse werden farblich hervorgehoben (#67)
- Addon: Navigation springt nicht mehr bei aktivem Menüpunkt (Border-Kompensation über Padding)
- Addon: Ungenutzte CSS-Klasse `.hk-info` entfernt

### Behoben

- Addon: Raumfilter in der Heizkurvenkontrolle filtert jetzt exakt statt per Substring-Match. Behebt falsches Filterverhalten wenn Ressourcenname und Raumname identisch sind (#66)
- Addon: `index.cgi` — Sensor-Temperaturabfrage nur für Heizmodi H/HS (Whitelist). Im Modus V erzeugte `DPByHssDP` auf Systemvariablen einen ScriptRuntimeError (#69)
- Addon: `hkkurve.cgi` — Hinweise und Legende werden jetzt auch ohne Log-Daten angezeigt
- `HK-Skript 2`: AT-Guard: Klammern um `!isHeizModus` ergänzt — HM-Script wertet Ausdrücke ohne Operatorrangfolge von rechts nach links aus
- `HK-Skript 2`: AT-Guard verwendet Whitelist (`isHeizModus`) statt Blacklist (`HSFlag=="S"`). Modus V wurde bei Außentemperatur über Schwellwert nie geschaltet (#69)

## [2026-10-27] Release

### Hinzugefügt

- `HeikalenderInstallation.exe` Version 4.2.0
- Zugang auch über CloudMatic und HTTPS erlauben
- Release vorbereiten
- Erweiterung der Doku für CloudMatic Fernzugriff
- Ergänzen weiterer Hinweise zur Einrichtung der CloudMatic
- Anmerkung: Dieser Schalter wechselt nur den Port auf 44381 und erstellt eine sichere https Verbindung.
- Die Verbindung kann auch auf eine CloudMatic ohne https ausgeführt werden. Dann ist die Kommunikation aber unverschlüsselt über Port 8181.
- Addon: TLS-Prüfung, Newline-Validierung, XSS-Fix
- Doku: CONTRIBUTING.md um Addon-Build und Testskripte ergänzt
- Doku: Variablenname, Log-Limit, Breaking-Change-Hinweis, fehlende
Tool-Doku, Tippfehler
- Doku: Tote Links in CONTRIBUTING.md auf neue docs/-Pfade korrigiert
- Bugfix: DTEND-Parsing ohne iPos-Prüfung in ChurchDeskiCal
- Bugfix: Variable Shadowing bei strTemp in iCal und ChurchDeskiCal
- Bugfix: Fehlerbehandlung bei HTTP-Fehlern in Skript-1-Varianten

### Geändert

- Anwendungsbilder korrigiert

## [2026-10-26]

### Geändert

- `HeikalenderInstallation.exe` Version 4.1.0
- Bug: Für den Modus `ChurchDeskiCal` wurde der falsche Skriptname ermittelt.
- Timeouts für externe HTTP Abfragen fehlten.
- In der Simulation wurde bei sehr großen Datenmengen verhindert, dass die Daten nicht korrekt wieder eingelesen werden können.
- Diverse Kleinigkeiten

## [2026-10-25]

### Geändert

- Addon Version 0.7.2
- **Breaking Change:** `HK2-Schaltzeiten` verwendet jetzt den Raumvariablennamen (z.B. `HKG-Raum-GrSaal`) statt der RessourcenID als Schlüssel. Behebt falsche Vorlaufzeit-Anzeige bei Multi-Raum-Zuordnungen.
- `HK-Skript 2`: `AktSR` durch `RVN` in HK2VLZListe ersetzt
- Addon `index.cgi`: Parsing und Lookup auf Raumvariablenname umgestellt
- Addon `sysvars.cgi`: Spaltenüberschrift "ID" auf "Raum" geändert

### Behoben

- Addon `sysvars.cgi`, `index.cgi`: CCU-Initialwert `???` in HK2-Schaltzeiten wird als leer behandelt

## [2026-10-24]

### Geändert

- Addon `sysvars.cgi`: Doku-Links auf GitHub Pages umgestellt, Linkziele für HK2-Globalvariablen und HK2-Kurve korrigiert, Tooltip-Link im Räume-Fieldset ergänzt
- Addon `heizkalender.css`: `white-space: nowrap` für Variablennamen und Räume-Tabellen
- Addon `hkconfig.cgi`: Klasse `hk-table-rooms` an Räume-Tabelle ergänzt

## [2026-10-23] Release

### Hinzugefügt

- Neue Systemvariablen HK1-Vorlaufzeit und HK2-Schaltzeiten im Installationsprogramm
- Skripte vom Typ 1: HK1-Vorlaufzeit (alle Skript-1-Varianten)
    Steuert, wie weit in die Zukunft die Skripte bei der Terminabfrage schauen. Default 720 (= 12 Stunden)
    Verhalten ohne die Variable ist identisch zum bisherigen Stand. Wird die Variable nicht angelegt, bleibt der Default aktiv
- HK2-Schaltzeiten (HK-Skript 2)
    Wird am Ende jedes Skript-2-Laufs beschrieben, sofern die Variable auf der CCU vorhanden ist.
    Enthält die berechneten Vorlauf- und Schaltzeiten aller Ressourcen des letzten Laufs. Wird die Variable nicht angelegt, schreibt das Skript nichts (kein Fehler). Dienst dazu die Schaltzeiten im Addon anzuzeigen.
- Erweiterung des Addons, so das in der Raumliste die berechneten Vorheizzeiten angezeigt werden.
- Doku angepasst

### Geändert

- Addon Version 0.7.0
- Addon versteht nun auch den Modus "V"
- Update HK-Skript 2.hsc. Nun wird aich die Isttemperatur mit in das Systemprotokoll geschrieben.

## [2026-10-22] Release

### Geändert

- Anwenderhandbuch angepasst und erweitert
- HeikalenderInstallation Handbuch angepasst an Modus "V"
  - Bilder angepasst
- Entwicklerhandbuch angepasst an Modus "V" und korrigiert
- Neue Readme in verkürzter und verbesserter Fassung
- Korrektur der Doku zu Open-Meteo Skript Durchschnitt läuft über 18/6h

### Hinzugefügt

- Neue Readme für historische alte Dateien (Auszug aus alter Readme)
- Zieltemperatur für Raum in die Logausgabe. Jetzt ist AT, GT, IST und ZIEL sichtbar im Log.

## [2026-10-20]

### Hinzugefügt

- Schaltmodus "V" im Installationsprogramm hinzugefügt.
- Raumdialog im Installationsprogramm angepasst
- Schaltmodus "V" für "Variable setzen" eingeführt, dazu wurden alle Haupt-Skripte  angepasst

### Geändert

- Vereinheitlichung der String Operationen auf #-Operator in `Skript 2`

## [2026-10-19]

### Hinzugefügt

- Installationsprogramm: Fehlende Spalten im Raum Dialog

### Geändert

- Installationsprogramm: Eigenschaftsseite vergrößert, damit mehr Informationen sichtbar
werden.
- Installationsprogramm: Logo im Connect Dialog vergrößert.

## [2026-10-17]

### Hinzugefügt

- Übernahme der Doku für das Einrichten der CCU
- Einfügen neuer Links im Readme zu den neuen Docs.
- Ergänzung der Version 04 der alten Doku

### Geändert

- Readme umgebaut.
- Reihenfolge und Index für die Anleitung eingebaut
- Grafik für die Vorheizzeit
- Diverse Korrekturen
- Umstrukturierung der Dokus.

## [2026-10-14]

### Hinzugefügt

- Tools: `Tool-HMIPServer Neustart.hsc` zum manuellen oder zeitgesteuerten Neustart des HMIPServer-Prozesses. Nötig nach dem Anlegen, Umbenennen oder Löschen von Diagrammen, um den internen Fehler `RRD already closed` zu vermeiden.

### Geändert

- Addon `index.cgi`: Mapping von HKG-Raum-Variablen auf ResIDs von namensbasiert auf positionsbasiert umgestellt (wie in Skript 1). `HK2-HKG-Liste` wird jetzt mitgeladen; Gruppenräume (`+`-Teil) erhalten die ResID des Hauptraums als Fallback, sofern sie nicht selbst als Hauptraum eingetragen sind.
- Addon `sysvars.cgi`: Erste Spalte der Räume-Tabelle zeigt jetzt den vollständigen Systemvariablennamen (z.B. `HKG-Raum-EG-Saal`) statt des abgeschnittenen Suffixes.
- Addon `hkkurve.cgi`: Raum-Dropdown wird jetzt aus `HKG-Raum-*`-Systemvariablen befüllt statt aus `HK1-R-Liste`. Dadurch stimmen die Einträge mit den tatsächlich konfigurierten Räumen überein.
- Versionsnummer auf 0.6.0 angehoben.
- Entwickler-Dokumentation: Positionsbasiertes Mapping zwischen `HK1-R-Liste` und `HK2-HKG-Liste` mit Erläuterung und Mermaid-Diagramm dokumentiert.
- Dokumentation Vorheizzeit: Abschnitt zu festem/raum-individuellem Offset präzisiert (Raumtemperatur-Korrekturfaktor wirkt auch auf diesen Anteil).

## [2026-10-14] Release

- **HeizkalenderInstaller.exe Version 3.7.0**
- **Addon Version 0.5.0**

## [2026-10-13] Release

### Hinzugefügt

Fehlende Beschreibung ergänzt

- Gerätetyp
- Gerätetest
- Modus
- Test

### Geändert

- Index aktualisiert
- Buildprozess weiter automatisiert

## [2026-10-13]

### Hinzugefügt

- Addon: Versionsanzeige im Browser-Tab-Titel aller CGI-Seiten (`Heizkalender 0.5.0: Raumübersicht` usw.). Version wird zur Laufzeit aus der installierten `VERSION`-Datei gelesen.
- Addon `sysvars.cgi`: Variablengruppen in `<fieldset>`-Elementen dargestellt (übersichtlichere Gliederung).

### Geändert

- Addon: Verzeichnisstruktur umgebaut. Quellen liegen jetzt unter `Addon/src/`, Dokumentation unter `Addon/docs/` (inkl. Bilder unter `Addon/docs/images/`), Build-Ausgabe unter `Addon/build/`.
- Addon: Build-Skript von `build_addon.sh` (Projektroot) nach `Addon/build.sh` verschoben und umbenannt. Aufruf jetzt `./Addon/build.sh` vom Projektverzeichnis aus. Das tar.gz landet in `Addon/build/` (per `.gitignore` ausgeschlossen); die Paketierung für das Release übernimmt Martin mit 7-zip.
- Addon `update_check.cgi`: GitHub-Raw-URL auf neuen Pfad `Addon/src/VERSION` korrigiert (war: `Addon/VERSION`).
- Addon `hkkurve.cgi`: Überarbeitung der Auswertungslogik und Darstellung.
- Dokumentation: Bilder von `Dokumentation/Bilder/` nach `Addon/docs/images/` verschoben; alle Bild-Links im Anwenderhandbuch angepasst.
- Versionsnummer auf 0.5.0 angehoben.

## [2026-10-12] Release

### Behoben

- Addon `kurve.cgi`: Räume mit Umlauten im Namen (z.B. „UG-Büro") wurden im
  Raumfilter-Dropdown nicht gefunden. Der Dropdown-Wert (`value`) enthält jetzt
  einen ASCII-bereinigten Schlüssel; der Filtervergleich läuft ebenfalls auf ASCII-Ebene.
- Addon `kurve.cgi`: Filter „Heute" zeigte auch Einträge vom Vortag, weil die
  Untergrenze als „jetzt minus 24 Stunden" berechnet wurde. Jetzt wird der aktuelle
  Kalendertag ab Mitternacht verwendet.

## [2026-10-11]

### Behoben

- Addon `kurve.cgi`: Raumgruppen wurden in der Raum-Spalte ohne den Gruppenanteil
  angezeigt (z.B. `EG-Eltern-Kind-Raum` statt `EG-Eltern-Kind-Raum-UG-Büro`).
- Addon `kurve.cgi`: Roter Pfeil bei Ist-Temperatur >= Zieltemperatur durch
  nachgestelltes Komma im Log-Format verhindert (Parsing-Fehler).

### Hinzugefügt

- Addon `kurve.cgi`: Zeitraum-Filter „Heute" ergänzt (neuer Standard).
- Addon `kurve.cgi`: Gruppenräume erscheinen im Raum-Filter-Dropdown und werden
  beim Filtern nach dem Hauptraum mitangezeigt.
- Addon `index.cgi`: Raumstatus direkt aus Feld 0 der `HKG-Raum-*`-Systemvariablen
  gelesen statt aus der Schaltliste berechnet. Vorheizphase wird damit korrekt
  angezeigt.

### Geändert

- Addon `index.cgi`: Gelber Zeilenhintergrund für heizende Räume entfernt
  (fette Schrift bleibt).

## [2026-10-10]

### Behoben

- Unter Umständen wurde bei einem Abbruch des `HeizkalenderInstallation.exe` nicht gewarnt, dass Daten geändert wurden.
- Beim Speichern kam unter Umständen eine falsche Meldung über eine geänderte Raumliste

### Hinzugefügt

- Logo im Haupt-Readme eingefügt
- Erweiterung der Dokumentation für den `HeizkalenderInstallation.exe`
- Doku um neue Bilder und texte angereichert.
- In einigen Dialogen der `HeizkalenderInstallation.exe` werden Felder jetzt fett hervorgehoben.
- In der `HeizkalenderInstallation.exe` können nun in den Raumdialogen auch negative Vorheiz- und Abschaltzeiten eingegeben werden.
- `HeizkalenderInstallation.exe` *About Dialog* zeigt jetzt auch einen Link auf das GitHub Projekt

### Geändert

- Doku erweitert
- Bilder angepasst
- Kommentare in Skript 2 an Programmierung angepasst.
- Tauschen des Begriffs Installer in `HeizkalenderInstallation.exe`
- Hinweis in Readme mit Link auf GitHub wegen Markup Formatierung

## [2026-10-06]

### Geändert

- Aufteilung der Skripte im Tools Ordner in Programme und Debug+Test Code
- `Best practice` ergänzt in einigen Skripten
- Sicherheits Code quit in gefährlichen Skripten eingebaut um versehentliche Nutzung zu
  verhindern.
- Anpassung der Dokumentation

## [2026-10-05] Release

### Behoben

- `HK-Skript 2`: Luftfeuchte-Auslesen unterstützt jetzt auch klassische Thermostate
  mit Datenpunkt `ACTUAL_HUMIDITY` (z.B. HM-TC-IT-WM-W-EU). Bisher wurde nur
  `HUMIDITY` (HmIP-Geräte) geprüft; Geräte ohne Feuchtigkeitssensor bleiben
  unverändert.

### Hinzugefügt

- `Dokumentation/Anwenderhandbuch.md`: Neuer Unterabschnitt „Räume mit mehreren
  Heizkörperthermostaten (Homematic-Heizgruppe)" unter den unterstützten Geräten:
  Einrichtung einer CCU-Heizgruppe (`HmIP-HEATING`), manueller Modus via
  `Tool-Heizgruppen Modus zurücksetzen`, Konfiguration im Heizkalender (Heiztyp IP,
  Kanal 1 der Gruppenadresse), Empfehlung zum separaten Schaltaktor-CCU-Programm.
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Wie der Heizkalender
  funktioniert" mit detailliertem Mermaid-Architekturdiagramm (alle Systemvariablen
  als Boxen) und Einsparpotential-Erklärung.
- `Dokumentation/Anwenderhandbuch.md`: Einleitung um Zielgruppe und Kurzbeschreibung
  des Projekts erweitert (sporadisch genutzte Gebäude: Gemeindegebäude, Hotels,
  Ferienwohnungen).
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Voraussetzungen" mit
  Kalender-Zugangsarten (API vs. iCal), Homematic-Hardware, CCU-Optionen und
  optionalen Apps.
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Unterstützte
  Homematic-Geräte" mit Tabelle der Kennungen (IP/RT/TC/IT/SW), Kanäle und
  Datenpunkte.
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Format der
  Übergabevariablen HK1-Schaltliste" mit Feldbeschreibung und Beispielen.
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Warum Homematic?" mit
  den 7 Argumenten für das System.
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Namenskonvention" (Verbot
  doppelter Namen in der CCU, eindeutige Raumbezeichnung je Kalenderquelle).
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Rückstellung am Terminende"
  mit Erklärung von `HK2-Hand-Temp` und `HK2-Hand-Grundtemp`.
- `Dokumentation/Anwenderhandbuch.md`: Hinweis zum gleitenden 36h-Mittelwert der
  Außentemperatur im Abschnitt Vorheizzeit.
- Link auf die Projekt-Homepage <https://heizkalender.de/> in `Readme.md`
  (Abschnitt „Allgemeines") und `Dokumentation/Anwenderhandbuch.md` (Einleitung).

### Geändert

- `Dokumentation/Anwenderhandbuch.md`: Schritt 3 im Heizgruppen-Abschnitt korrigiert:
  Das Tool setzt den Modus auf der Gruppenadresse; die Heizgruppe überträgt ihn
  automatisch auf alle Thermostate. Sonderfall nach Firmware-Update mit Verweis auf
  `Tool-Heizgruppen eTRV Modus setzen.hsc` ergänzt (Feedback Martin).
- `Dokumentation/Anwenderhandbuch.md`: Hinweis ergänzt, dass die Kanalnummer nur
  in der CCU3 relevant ist und der Datenpunkt-Name entscheidend ist (Feedback Martin).
- `Skripte/HK-Skript 2.hsc`: Kommentare für TC (HM-CC-TC) und IT (HM-TC-IT-WM-W-EU)
  von Kanal 4 auf Kanal 2 korrigiert (laut alter Doku und Bestätigung durch Martin).
- `Dokumentation/Anwenderhandbuch.md`: Systemarchitektur-Diagramm durch die
  verallgemeinerte Fassung aus `Readme.md` ersetzt (Kalenderquelle generisch statt
  nur ChurchTools).
- `Dokumentation/Anwenderhandbuch.md`: Gültige Grenzen des Raumvariablen-`*Faktor`
  von „0.25 bis 3" auf die tatsächlichen Code-Werte „0.20 bis 5.0" korrigiert.
- `Dokumentation/Anwenderhandbuch.md`: Gerätetabelle mit Hinweis ergänzt, dass der
  Admin die Aktor-Zuordnung inklusive Kanal selbst festlegt (Kanäle RT=4, TC=2, IT=2
  gemäß Olafs Handbuch und den PDF-Vorlagen).
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Die richtige Grundtemperatur:
  Heizversuch" (aus Olafs Handbuch v0.4 übernommen).
- `Dokumentation/Anwenderhandbuch.md`: Neuer Abschnitt „Globale Einstellungen
  (Systemvariablen für Skript 2)" mit Empfehlwerten (aus Olafs Handbuch v0.4).
- `Dokumentation/Planung.md` (neu): Planung der Struktur und Nomenklatur
  (Aktorengruppen/Heizgruppen mit Beispieltabelle), aus Olafs Handbuch v0.4.
- `Dokumentation/Kalender-einrichten.md` (neu): Ermittlung der Kalender-Zugangsdaten
  (ChurchTools, ChurchDesk; Google/iCal als Platzhalter), aus Olafs Handbuch v0.4.
  Beide neuen Dokumente in `Readme.md` und `Anwenderhandbuch.md` referenziert.

## [2026-10-04] Release

### Hinzugefügt

- `Tools/Tool-Test Thermostatgruppe schalten.hsc` (neu): schreibt eine Solltemperatur
  direkt auf eine Homematic-Heizgruppe (`HmIP-HEATING`) und liest den Datenpunkt
  `SET_POINT_TEMPERATURE` vorher und nachher aus.
- `Tools/Tool-Test Thermostatgruppe auslesen.hsc` (neu): liest alle relevanten
  Datenpunkte einer Heizgruppe aus (`SET_POINT_TEMPERATURE`, `ACTUAL_TEMPERATURE`,
  `CONTROL_MODE`, `LEVEL`, `SET_POINT_MODE`).

### Geändert

- `Tools/Tool-Test Thermostatgruppe auslesen.hsc`: Einzelthermostate (HmIP-eTRV-2)
  werden jetzt zusätzlich zur Heizgruppe ausgelesen. Zugriff per Seriennummer
  (CCU-interne Suche), Ausgabe von `CONTROL_MODE`, `SET_POINT_MODE`, `LOW_BAT`
  und `RSSI_DEVICE` je Thermostat.
- `Tools/Tool-Heizgruppen Modus zurücksetzen.hsc`: Einzelthermostate in Heizgruppen
  werden jetzt ebenfalls auf den gewünschten Modus gesetzt. Bisher wurden nur die
  Heizgruppen-Datenpunkte geschrieben; die Mitglied-Thermostate fielen nach dem
  nächsten CCU-Neustart oder Zyklus auf Auto zurück.
- `Tools/Tool-Heizgruppen Modus zurücksetzen.hsc`: Tippfehler und englische
  Debug-Ausgaben korrigiert. Log-Einträge kennzeichnen jetzt, dass ein Befehl
  gesendet wurde (SET_POINT_MODE wird erst nach dem nächsten Funk-Zyklus aktualisiert).
- `Tools/Readme.md`: Beschreibung von `Tool-Heizgruppen Modus zurücksetzen` aktualisiert;
  `Tool-Test Thermostatgruppe auslesen` und `Tool-Test Thermostatgruppe schalten` ergänzt.
- `Tools/Tool-Gestörte Kommunikation beheben.hsc`: Neuer Block für ausstehende
  Konfigurationsdaten (CONFIG_PENDING): Geräte mit gesetztem Flag werden ebenfalls
  angestoßen. Log-Eintrag und Debug-Ausgabe ergänzt. Beschreibung in `Tools/Readme.md`
  aktualisiert.
- `Skripte/HK-Außentemperatur-Open-Meteo.hsc`: Log-Eintrag erweitert: zeigt jetzt
  aktuellen Messwert, gleitenden Durchschnitt mit °C und das verwendete Zeitfenster
  (z.B. `Akt. Außentemperatur= 18.2°C / Durchsch. Außentemperatur= 14.6°C (Zeitfenster: -18h/+6h)`).
  Tippfehler in Kommentaren korrigiert; `+` durch `#` in DEBUG-Ausgaben ersetzt.
- `Skripte/HK-Init-Skript 2.hsc`: Beschreibung von `HK2-Aussentemperatur` präzisiert
  (war: „Zu verwendende Außentemperatur"; jetzt: „Außentemperatur für Vorheizzeit-Berechnung
  (gleitender Durchschnitt)").
- `Skripte/Dokumentation/Readme.md`: Abschnitt `HK-Außentemperatur-Open-Meteo` überarbeitet:
  veraltete 36h-Angabe korrigiert, Zeitfenster-Parameter tabellarisch dokumentiert,
  Log-Format als Beispiel ergänzt.

### Behoben

- `Skripte/HK-Test-Skript.hsc`: Modus `HS` (Heizen+Schalten) wurde als
  `UNBEKANNT!!! FEHLER!!!` ausgegeben. Fix: `HS` wird jetzt korrekt als
  `Heizen+Schalten` angezeigt.

## [2026-10-03]

### Geändert

- `HK-Skript 2`: Nachtschaltungs-Log um „bereits korrekt"-Meldung pro Aktor ergänzt
  (Schalttyp: Zustand bereits korrekt). Da die Nachtschaltung nur einmal pro Nacht
  läuft, ist der Zustand der Aktoren jetzt vollständig im Log nachvollziehbar.
- `HK-Skript 2`: Nachtschaltungs-Log vollständig überarbeitet: Raumnamen-Präfix ergänzt
  (konsistent zur Hauptschleife); eine Log-Meldung pro Gruppe statt pro Einzelraum;
  bei Multi-Raum-Gruppen `(inkl. Raum2, Raum3)`

### Dokumentation

- `Skripte/Dokumentation/Readme.md`, `Dokumentation/Anwenderhandbuch.md`: Nachtschaltung
  und Schaltlistenprüfung dokumentiert (Aktivierung, Zeitfenster, Verhalten für
  Heizräume und Schaltaktoren, Zweck als Absicherung gegen dauerhaft eingeschaltete Aktoren).

## [2026-10-02]

### Geändert

- `HK-Skript 2`: Log-Text bei fehlendem Temperatursensor verständlicher formuliert.
  Statt der internen HomeMatic-Syntax `GT.Max(AT)` steht jetzt
  `Raumtemp.-Schaetzwert=X°C (Max aus Grundtemp./Aussentemp.)`.
- `Dokumentation/Anwenderhandbuch.md`: Heizkurven-Abschnitt um eine
  Vergleichstabelle mit drei Beispielkurven (konservativ / mittel / großzügig)
  und einem Hinweis zum Raumvariablen-`*Faktor` erweitert.
- `Skripte/Dokumentation/Heizsteuerung-Vorheizzeit.md`: Fußnote benennt die
  Beispieltabelle jetzt explizit als großzügige Kurve
  (`451;370;297;196;174;154;125;103`).
- `Skripte/Dokumentation/Readme.md`: Beschreibung von `HK2-Kurve` nennt jetzt
  alle drei Kurventypen statt nur Default und ein Produktivbeispiel.

### Entfernt

- `HeizkalenderInstallation/res/SYSVAR-Init.txt`: veraltete, unreferenzierte
  erste Vorlage der Systemvariablen-Initialisierung entfernt.
- `TODO.md`: Offene-Punkte-Datei entfernt. Der HK2-Kurve-Punkt ist durch die
  Doku-Erweiterung adressiert; der Installer-Doku-Punkt bleibt vorerst offen.

## [2026-10-01] Release

### Hinzugefügt

- Werkzeuge zum Reproduzieren und Diagnostizieren des Duplikat-Bugs
  (`Tests/Test-Duplikatcheck-Bug.hsc`, `Tools/Tool-Diagnose Raumzuordnung
  ChurchTools.hsc`, `Tests/churchtools.http`).

### Geändert

- Alle fünf Skript-1-Varianten nutzen jetzt einheitlich 12h Vorlauf (`zeitVorlauf`);
  die vier 8h-Varianten (ChurchDeskAPI, ChurchDeskiCal, Google, iCal) wurden auf
  12h angehoben. Die bisherige Divergenz (ChurchTools 12h, Rest 8h) ist aufgelöst.
- `HK-Skript 2`: Fallback-Raumtemperatur bei fehlendem Sensor von `GT` auf
  `GT.Max(AT)` geändert. Bei milder Außentemperatur wird die Vorheizzeit dadurch
  kürzer als die volle Kurvenzeit, statt immer 100% zu verwenden.
- `HK-Skript 2`: Log-Text bei fehlendem Temperatursensor korrigiert: zeigt jetzt
  den tatsächlich verwendeten Wert `GT.Max(AT)` statt fest „Grundtemperatur GT".
  Betrifft beide Fälle (kein Aktor zugeordnet, Aktor ohne Temperatur-Datenpunkt).
- `HK-Skript 2`: Stand-Datum im Header von `30.10.2026` (Tippfehler) auf
  `01.10.2026` korrigiert.
- Vergangenheits-Check in `HK-Skript 1_ChurchTools` von `<=` auf `<`
  vereinheitlicht (1-Sekunden-Divergenz am Nachlaufende entfernt, jetzt alle
  Skript-1-Varianten gleich).
- Log-Format der Raumnamen bereinigt: Normalfall `Name(ID)` statt
  `Name (ID)-Name`, Multiraum-Zusatz nur bei Bedarf; betrifft `HK-Skript 2`,
  `HK-Heizkurvenkontrolle` und alle Skript-1-Varianten.
- Kommentarblock zum Zeitfenster in allen fünf Skript-1-Varianten vereinheitlicht
  (Haltezeit-Semantik, kein Heiz-Nachlauf erklärt).
- Dokumentation (`Skripte/Dokumentation/Readme.md`) um eine ausführlichere
  `HK2-Kurve`-Erklärung erweitert.

### Behoben

- False-Positive im Duplikat-Check: Eine einstellige Ressource-ID (z.B. `1`)
  wurde fälschlich als Teil einer mehrstelligen ID (z.B. `11`) erkannt und der
  Termin übersprungen — kein Heizen, kein Log. Fix: Semikolon-Präfix verankert
  die Suche an Eintraggrenzen. Betrifft alle fünf Skript-1-Varianten.

## [2026-09-22] Release

### Hinzugefügt

- Konsistenzprüfung in `HK-Skript 1_ChurchTools`: warnt im Log, wenn benötigte
  Systemvariablen fehlen (nur Warnung, kein Abbruch).
- Test-Tools für Raumvariablen (`Tools/`): auslesen, einzelnes Feld setzen, alle
  `HKG-Raum-*` als Markdown-Tabelle ausgeben.
- `DUP:`- und `DIVERGENZ:`-Marker an bekannten Code-Dubletten bzw. Unterschieden
  der Skript-1-Varianten (reine Dokumentation).

### Geändert

- Logging in `HK-Skript 2`: Meldungen im Ausschalt-Block erhalten den
  Raumname-Präfix, konsistent zu den übrigen Schaltmeldungen.

### Behoben

- Header-Versionskorrektur `HK-Skript 2`: `HKP-S2-3.2.1` → `3.3.1`.
- Tippfehler- und Label-Korrekturen im `HK-Test-Skript` (u.a. `Chruchtools` →
  `Churchtools`).

## [2026-09-21]

### Hinzugefügt

- Räume ohne Temperatursensor werden in der `HK-Heizkurvenkontrolle` nicht mehr
  stumm übersprungen: Log-Eintrag im Systemprotokoll, auf einmal pro Heizphase
  begrenzt.
- Neues Tool „Log des Heizkalenders ausgeben": durchsucht die USB-Logdateien
  nach konfigurierbarem Suchbegriff und gibt die letzten Einträge aus.

### Geändert

- Logging in `HK-Skript 2` um Raumnamen erweitert; AT/GT/IST-Zeile mit
  Bezeichnung, °C und einheitlichen Nachkommastellen.
- Robustheit in `HK-Außentemperatur-Open-Meteo`: `pos<0`-Prüfungen nach den
  `Find()`-Aufrufen, redundante Konversionen entfernt.

### Behoben

- Nachtschaltung in `HK-Skript 2`: `objDP.State(0)` schrieb versehentlich den
  Wert AUS und lieferte zugleich `true` zurück. Fix: `State(0)` → `State()` (nur
  lesen). CCU-verifiziert.
- Drei RRULE-Bugs in `HK-Skript 1_iCal`: Tippfehler `DAYLY` → `DAILY`;
  `iMaxCount=0`-Default brach ohne `COUNT=` sofort ab (Fix: Sentinel 9999);
  `UNTIL` wurde nicht gelesen (Datum nun korrekt aus RRULE geparst).
- `HK-Heizkurvenkontrolle`: `HSFlag` von `boolean` auf `string` (korrekte
  `H`/`S`/`HS`-Vergleiche); `strTemp`-Shadowing im DEBUG-Block behoben.
- Init-Skripte: `iPos>=0`-Guard vor `Substr` (ChurchTools); `color`-Guard
  `iPos>=0` statt `iPos&&` (ChurchDesk — verfehlte sonst Position 0 und -1).
- Nullpointer-Zugriff im Installer (`ScriptEngine`): Verbindungskontext wird vor
  dem Nullsetzen gesichert.
- Fehlerprüfung beim Parsen der Raumnamen (`HK-Init-Skript 1_ChurchDesk`/
  `_ChurchTools`): geprüft wurde `iPos` statt `iPosEnd`, wodurch die
  Fehlerbehandlung nie griff.
- Kaputte Umlaute (`U+FFFD`) in `ScriptEngine.cpp`/`.h` repariert; Debug-Ausgabe
  in `HK-Heizkurvenkontrolle` deaktiviert (`DEBUG=1` → `0`).
- Rechtschreib- und Grammatikkorrekturen in Skript-Kommentaren und `Readme.md`.

## [Ältere Stände — 2025-01 bis 2026-08]

Zusammenfassung der früheren Entwicklung; Details in den Datei-Header-Changelogs
und den Git-Tags (`git tag -l`, von `v2025-01-16` bis `v2026-08-10`):

- Erststruktur des Heizkalenders mit getrennten Skript-1-Varianten (ChurchTools,
  ChurchDesk API/iCal, Google, iCal) und zentralem Schaltskript `HK-Skript 2`.
- Multi-Raum-Variante: einer Ressource lassen sich mehrere Räume zuordnen.
- „Heizen mit Schalten": Schaltliste um den Heiz-/Schalt-Parameter erweitert.
- Sonderbefehle in Termintexten (`#EIN#`, `#AUS#`, `#GT#`, `#NS#`, `#NH#`,
  `#RESET#`, `#<Zahl><Text>#`).
- RRULE-Unterstützung (Terminwiederholungen) in der iCal-Variante.
- Logging über Systemvariablen (`HK1-Log`/`HK1-Logging`, `HK2-Log`/`HK2-Logging`)
  und die Heizkurvenkontrolle im Systemprotokoll.
- Automatisches Anlegen zusätzlicher Räume und Übernahme der Ressourcen-
  Klartextnamen in die `HK1-R-Liste`.
