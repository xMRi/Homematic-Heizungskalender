# Heizkalender-Installer im Funktionsvergleich

## Nacharbeiten vom 13.12.2026

Auf `codex/qt-original-portierung` wurden die Befunde der Erstprüfung bearbeitet. Die folgende Übersicht beschreibt den aktuellen Stand. Das ursprüngliche Funktionsverzeichnis bleibt als Prüfprotokoll erhalten.

| Bereich | Aktueller Stand |
| --- | --- |
| Einstellungen | [Spinbuttons](InstallationDialog.cpp#L194) mit Komma- und Punkteingabe, [Prüfung](InstallationPlan.cpp#L510) beim Seitenwechsel und vor dem Schreiben. Die acht Vorlaufzeiten müssen streng abnehmen. |
| Programme | [UpdatePrograms](InstallationPlan.cpp#L370) prüft den Paketstand auch für installierte Programme ohne lokale Entsprechung. Skript 1 hat eine zusätzliche Datumsprüfung. Optionale Tools beeinflussen das Paketdatum nicht. |
| Verbinden | [Die Seitenfreigabe](InstallationDialog.cpp#L673) erfordert einen Modus und für die Raumseiten eine Ressourcenliste. Bei widersprüchlichen Kalenderzugängen erscheint eine Warnung. Die Variablenliste zeigt vorgemerkte Löschungen. |
| Google und iCal | [Die lokale Listenbearbeitung](InstallationPlan.cpp#L544) prüft IDs und optionale Namen. Die Zuordnung erfolgt nach ID. Referenzierte fehlende Räume werden angelegt. |
| ChurchTools und ChurchDesk | Automatische Räume, Übernahme bestehender Zuordnungen, Warnung bei leerem Ergebnis und Rückfrage zur Auswahl der ChurchTools-Ressourcentypen. |
| Räume | Eingabefilter, eine Nachkommastelle für Temperaturen und zwei für den Faktor in der Übersicht, Rückfall auf 16 °C und Wiederverwendung gelöschter Namen. [Jeder Kanal wird einzeln getestet](RoomDialog.cpp#L321). |
| Daten | Sechs Nachkommastellen für CCU-Zahlen, gekürzte Raumwerte, Prüfung auf doppelte Namen, [Gerätezeilen](Data.cpp#L277) und natürliche Sortierung. Beim Vergleich von Listen werden ID und Raumgruppe gemeinsam betrachtet. |
| Simulation | Auswahl zwischen Laden und Neubeginn. Der bisherige Qt-Bestand wird erst beim Speichern ersetzt. |
| Speichern | Die gemeinsame Bestätigung ersetzt die Kontrolle der einzelnen Seiten. Die Details zeigen alle Aktionen und die neuen Variableninhalte ohne ReGa-Code. |
| Diagnose | Die Variablenabfrage protokolliert alle CCU-Variablen. Der Programmexport schreibt Dateien für das gewählte Präfix ins temporäre Verzeichnis. Diese Dateien können Zugangsdaten enthalten. |
| Update | [Löschungen vor Neuanlagen](InstallationPlan.cpp#L606), danach Änderungen vorhandener Variablen. Nach Erfolg schließt das Fenster. Bei Fehler bleibt der Entwurf gesperrt einsehbar, bis die Verbindung getrennt wird. |

### Wertebereiche und Spinbuttons

| Seite und Feld | Minimum | Maximum | Schritt | Nachkommastellen |
| --- | ---: | ---: | ---: | ---: |
| Einstellungen · Grundtemperatur und Außentemperaturgrenze | 0 | 30 | 0,1 | 1 |
| Einstellungen · Kurvenanpassung | 0,3 | 1 | 0,1 | 1 |
| Einstellungen · Zeithorizont in Minuten | 0 | 1380 | 30 | 0 |
| Einstellungen · Acht Vorlaufzeiten in Minuten | 0 | 1440 | 1 | 0 |
| Raum · Wohlfühl- und Grundtemperatur | 0 | 30 | 1 | 1 |
| Raum · Heizbeginn und Heizende in Minuten | −960 | 960 | 5 | 0 |
| Raum · Minimale Vorheizzeit in Minuten | 0 | 120 | 5 | 0 |
| Raum · Heizkurvenfaktor | 0,25 | 5 | 0,1 | 2 |

Die Schrittweite gilt für die Pfeile. Beispielsweise ist ein manuell eingegebener Zeithorizont von 31 Minuten gültig.

### Bewusste Unterschiede und Testgrenzen

- Die Skriptüberschrift hat bei der Moduserkennung Vorrang. Die Anzeige bleibt auf die gewählten Namensfamilien beschränkt. Der Rohwert von HK1-R-Liste bleibt verborgen.
- Qt speichert seinen eigenen Simulationsstand und verändert die Registry des MFC-Installers nicht. Bei doppelten Namen bricht das Einlesen ab. Fremde Raumvariablen werden nicht umbenannt.
- Die statischen Debug- und Release-Builds bestanden CTest. [TestRoomDialog](tests/InstallerTests.cpp#L276) nutzt simulierte Kanalantworten. [TestSettings](tests/InstallerTests.cpp#L351) bedient die Qt-Felder. [TestComparison](tests/InstallerTests.cpp#L442) prüft weitere Grenzfälle.
- Ausstehend sind ein Vergleich mit identischen Ausgangsdaten auf der Test-CCU, der Live-Abruf bei den Kalenderdiensten und die Prüfung unter Linux. Die [Entwicklerdokumentation](../docs/heizkalender-installation/entwickler.md) beschreibt den Testablauf.

---

## Archiv der Erstprüfung vor den Nacharbeiten

Die folgenden Befunde und Zeilennummern beziehen sich auf den Arbeitsstand vor der Korrektur. Die Kennzeichnungen „Fehlt“ und „Teil“ dokumentieren die ursprünglichen Abweichungen. Die aktuellen Ergebnisse stehen oben.

Bei der Erstprüfung waren alle sechs Seiten in derselben Reihenfolge vorhanden. Die wichtigsten Unterschiede betrafen Eingabeprüfungen, Kalenderlisten und den Schutz vor einem Downgrade.

## Vor dem nächsten Schreibtest

1. **Einstellungen prüfen.** [MFC](../HeizkalenderInstallation/PropertySheet.cpp#L821) verlangt acht ganzzahlige Kurvenwerte zwischen 0 und 1440, jeder kleiner als sein Vorgänger. [Qt](InstallationDialog.cpp#L184) verbindet die Felder zu einem Text. [Der Plan](InstallationPlan.cpp#L588) behandelt ihn als Zeichenkette. Gleiche, steigende, leere oder nichtnumerische Werte können so ins Update gelangen. Die Zahlenprüfung ab Zeile 602 prüft bei Zahlen nur Konvertierung und Endlichkeit. Auch die Umwandlung eines eingegebenen Kommas in einen Punkt aus [CEditDouble](../HeizkalenderInstallation/Controls.cpp#L997) fehlt hier.
2. **Downgrade für den ganzen Bestand prüfen.** [MFC](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L498) vergleicht jedes eingelesene Programm mit dem höchsten Stand der zehn Pflichtdateien. [Qt](InstallationPlan.cpp#L367) bildet zunächst die Übersicht, prüft das Datum dann nur für die ausgewählten lokalen Dateien. Ein neueres installiertes `Tool-X` ohne lokale Datei kann bei leerem Präfix in der Übersicht erscheinen, ohne andere Updates zu sperren. Umgekehrt sperrt Qt auch beim Überschreiten einzelner Dateistände unterhalb des Paketmaximums. MFC hat dafür eine Sonderbehandlung für Skript 1. Beide berücksichtigen das Erzwingen eines Updates.
3. **Google und iCal vervollständigen.** [MFC](../HeizkalenderInstallation/PropertySheet.cpp#L251) prüft eine nichtleere Liste mit Einträgen der Form `ID=Name` oder `ID`. [Ressourcen einlesen](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1177) verarbeitet die vorhandenen Listen lokal und ergänzt fehlende referenzierte Räume. Dies ist kein Abruf bei Google. [Qt](InstallationDialog.cpp#L687) erlaubt nur einzelne IDs ohne Namen und ohne entsprechende Gesamtprüfung. Bestehende Namen können angezeigt werden. Die [Reparatur beim Öffnen](InstallationPlan.cpp#L143) ist vorhanden. Für neue IDs fehlt die gleichwertige Eingabe und Nachprüfung auf der Zuordnungsseite. Die rohe Systemvariable soll wie gewünscht verborgen bleiben.
4. **Seitenwechsel absichern.** [MFC](../HeizkalenderInstallation/PropertySheet.cpp#L409) verlangt einen Modus vor dem Verlassen von „Verbinden“. [Qt](InstallationDialog.cpp#L361) schaltet alle Seiten nach der Verbindung frei und sperrt bei fehlendem Modus nur das Speichern. MFC blockiert [Räume](../HeizkalenderInstallation/PropertySheet.cpp#L1097) und [Kalenderzuordnung](../HeizkalenderInstallation/PropertySheet.cpp#L1501) bei leerer Liste. Qt braucht für die manuelle Erstanlage Zugang zur Zuordnungsseite. Eine identische Sperre beider Seiten würde dort die Eingabe verhindern.
5. **Konflikte bei der Moduserkennung sichtbar machen.** [MFC](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L428) wertet zuerst Variablen aus. [Qt](InstallationPlan.cpp#L66) bevorzugt wie gewünscht die Skriptüberschrift. Bei widersprüchlichen Daten kann der [Plan](InstallationPlan.cpp#L557) die Zugangsdaten der anderen Quelle zur Löschung vorsehen. Diese Löschungen stehen in der Bestätigung, die [Variablenliste](InstallationDialog.cpp#L584) blendet sie aus. Eine gesonderte Konfliktmeldung fehlt. Ein erkannter Moduswechsel bei gesperrtem Programmupdate wird [abgefangen](InstallationDialog.cpp#L822).

### Grenzen auf der MFC-Einstellungsseite

| Feld | Bereich | Bedienung |
| --- | --- | --- |
| Grundtemperatur und Außentemperaturgrenze | 0 bis 30 °C | Eine Nachkommastelle, Schritt 0,1 |
| Kurvenanpassung | 0,3 bis 1,0 | Eine Nachkommastelle, Schritt 0,1 |
| Zeithorizont | 0 bis 1380 Minuten | Ganzzahl, Schritt 30 |
| Acht Kurvenpunkte | 0 bis 1440 Minuten | Ganzzahlen, streng fallend |

Die [Dialoggrenzen](../HeizkalenderInstallation/PropertySheet.cpp#L842) können enger sein als die Grenzen in den CCU-Vorgaben. Eine Schrittweite ist keine Teilbarkeitsprüfung. Der Qt-Raumdialog hat bereits eigene Zahlenfelder mit Grenzen.

## Weitere Unterschiede und Prüffälle

- **ChurchTools und ChurchDesk.** [ReadResources](InstallationPlan.cpp#L203) ergänzt inzwischen Räume und erhält vorhandene Zuordnungen anhand der ID. Qt lässt leere bereinigte Namen ohne automatische Zuordnung und beachtet vorgemerkte Umbenennungen oder Löschungen. MFC fragt für ChurchTools bei jedem Abruf nach allen Typen, Qt verwendet ein Kontrollkästchen. Qt meldet die Anzahl der Ressourcen und neuen Räume, MFC unterscheidet geänderte und unveränderte Listen. In beiden Versionen kann eine erfolgreich gelesene leere Ergebnisliste nach der anfänglichen Rückfrage alle bisherigen Zuordnungen entfernen. Die Räume bleiben erhalten.
- **Änderungserkennung.** [MFC](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1051) vergleicht umsortierte Listen getrennt ohne Rücksicht auf die Reihenfolge. Qt vergleicht den serialisierten Inhalt und verlangt bei Änderungen an einer der beiden Listen eine Seitenkontrolle. Beim Vergleich müssen ID und Raumgruppe zusammenbleiben. Auch verschiedene Schreibweisen derselben Zahl können in Qt eine Änderung auslösen.
- **Datenhaltung.** [Qt](Data.cpp#L152) speichert Variablen und Programme nach Name. Bei zwei Datensätzen gleichen Namens bleibt der letzte erhalten. MFC führt Listen und findet den ersten passenden Eintrag. Vor einem Update mit solchen Daten sollte die Mehrdeutigkeit gemeldet werden. Bei fehlerhaften Raumverweisen beschränkt Qt Umbenennungen auf das eigene Raumpräfix.
- **Simulation.** [MFC](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L345) lässt zwischen Laden und Verwerfen der Simulation wählen. [Qt](main.cpp#L349) lädt automatisch. Es fehlt ein direkter Neustart mit leerer Simulation. Qt benutzt einen eigenen Snapshot. Der Import von Verbindungsprofilen unter Windows ist davon unabhängig. Die [Passwortspeicherung](ConnectionProfiles.cpp#L34) ist auf Windows beschränkt.
- **Diagnose.** [MFC](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L769) liest alle Systemvariablen und die nach Präfix ausgewählten Programme. Die gewünschte Qt-Anzeigefilterung greift schon in [SysVars.hsc](SysVars.hsc#L7) und [Programs.hsc](Programs.hsc#L9). Damit sind auch Protokolle und Programmexport eingeschränkt. Weitere Namen für die Aktorauswahl kommen aus [Devices.hsc](Devices.hsc#L24). Qt exportiert in ein eigenes temporäres Verzeichnis mit Programm-ID im Dateinamen. Protokolle können Zugangsdaten enthalten.
- **Update.** MFC sammelt zu löschende Variablen vor der Neuanlage. Qt verarbeitet Umbenennungen, Raumänderungen und alte Kalenderzugänge separat und löscht bei Typwechsel direkt vor der Neuanlage. Beide bewahren bei Raumänderungen den aktuellen ersten Wert über `oSV.State()`. Die [Qt-Bestätigung](InstallationDialog.cpp#L857) enthält den Plan und den ReGa-Text. [Nach dem Übertragen](main.cpp#L517) wird auch bei Fehlern getrennt. Der Bearbeitungsstand geht dann verloren. Beide Installer prüfen die Antwort, lesen den tatsächlichen Endzustand aber nicht automatisch zurück.
- **Raumtest.** MFC sendet Einzelabfragen. [Qt](RoomDialog.cpp#L275) fasst sie zusammen. Eine unvollständige Antwort verhindert die Auswertung des ganzen Tests. Mehrere Schaltobjekte und eine fehlende Temperaturquelle gemeinsam prüfen.
- **Bewusste Änderungen.** Die Filter für `<Präfix>HK-`, `<Präfix>Tool-` und `Tool-`, der gesperrte Skriptpfad nach der Verbindung, der Button „Speichern“, der Dateiname mit großem „Update“ und der Verzicht auf direkte Eingabe von `HK1-R-Liste` folgen den Vorgaben.

## Prüfumfang und Nachweise

Die vorhandenen statischen Debug- und Release-Builds von `InstallerTests.exe` liefen mit `../Skripte` jeweils mit Exitcode 0. [Die Tests](tests/InstallerTests.cpp#L254) durchlaufen fünf Modi mit und ohne Präfix und prüfen die Ressourcenübernahme für die drei Church-Varianten mit vorbereiteten Daten. Die sechs Create-Vorlagen, das Icon, das Logo und SYSVARS-InitValues.txt in den beiden res-Verzeichnissen stimmen jeweils per SHA-256 überein.

Die Gegenüberstellung basiert auf Quelltext. Kein automatischer MFC-gegen-Qt-Lauf, keine Bedienprüfung der Fenster, kein Live-Abruf und kein Schreiben auf eine CCU. Für einen direkten Vergleich sollten beide Installer identische Eingabedaten erhalten. Zu vergleichen sind Programmname und Aktion, Variablenname und Wert, Löschungen, Umbenennungen sowie beide zusammengehörenden Raumlisten.

## Funktionsverzeichnis

Die 318 Einträge umfassen die benannten Funktionsdefinitionen der MFC-CPP-Dateien und die in Headern definierten Methoden einschließlich Überladungen, Konstruktoren und Destruktoren. Deklarationen, Makros, Lambdas und eingebettete ReGa-Blöcke zählen nicht separat. Die Qt-Spalte verlinkt den Einstieg oder die betroffene Stelle. Mehrere MFC-Methoden können in einem Qt-Widget aufgehen.

**Ja** bezeichnet eine im Code vorhandene Kernfunktion. **Teil** kennzeichnet Unterschiede im Verhalten. **Fehlt** bezeichnet eine fehlende Prüfung oder Funktion. **Qt** steht für eine technische Umsetzung mit Qt-Mitteln. **Vorgabe** kennzeichnet eine ausdrücklich gewünschte Änderung. Keine der Kennzeichnungen bescheinigt vollständige Laufzeitgleichheit.

### HeizkalenderInstallation.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CInstallerCommandLineInfo · 36](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L36) | Qt | [main.cpp L91](main.cpp#L91) | Pfad und Schalter auch in main.cpp ab 146, zusätzlich scripte. |
| [CInstallerCommandLineInfo::ParseParam · 54](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L54) | Qt | [main.cpp L91](main.cpp#L91) | Pfad und Schalter auch in main.cpp ab 146, zusätzlich scripte. |
| [CInstallerCommandLineInfo::ParseParam · 60](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L60) | Qt | [main.cpp L91](main.cpp#L91) | Pfad und Schalter auch in main.cpp ab 146, zusätzlich scripte. |
| [CHeizkalenderInstallationApp::CHeizkalenderInstallationApp · 110](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L110) | Qt | [main.cpp L587](main.cpp#L587) | Versionsmakro, Anwendungsverzeichnis und Programmliste verteilt. |
| [CHeizkalenderInstallationApp::InitInstance · 156](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L156) | Teil | [InstallationPlan.cpp L296](InstallationPlan.cpp#L296) | Gleiche zehn Pflichtdateien. Tools in MFC beim Start, in Qt bei der Planung. Andere Reihenfolge der Startwarnung. |
| [CHeizkalenderInstallationApp::ConnectToSimulation · 341](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L341) | Teil | [main.cpp L349](main.cpp#L349) | Keine Rückfrage zum Laden, eigenes Snapshotformat. |
| [CHeizkalenderInstallationApp::ConnectToCCU · 408](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L408) | Ja | [main.cpp L374](main.cpp#L374) | Verbindungsaufbau und sequenzielles Einlesen. |
| [CHeizkalenderInstallationApp::AnalyseLoadedData · 414](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L414) | Teil | [InstallationPlan.cpp L85](InstallationPlan.cpp#L85) | Modus, Migration, Vorgaben, Raumkorrektur und Downgrade auf mehrere Schritte verteilt. Siehe Befunde. |
| [CHeizkalenderInstallationApp::ClearAll · 687](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L687) | Qt | [main.cpp L304](main.cpp#L304) | Listen und Oberflächenzustand zurücksetzen. |
| [CHeizkalenderInstallationApp::IsModeScript1Modified · 695](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L695) | Qt | [InstallationDialog.cpp L263](InstallationDialog.cpp#L263) | Moduswechsel über Auswahl, installierte Variante aus Skript. |
| [CHeizkalenderInstallationApp::IsRaumListeModified · 700](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L700) | Qt | [InstallationDialog.cpp L846](InstallationDialog.cpp#L846) | Beide Listen lösen die Kontrolle aus. |
| [CHeizkalenderInstallationApp::IsDataModified · 706](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L706) | Qt | [InstallationDialog.cpp L772](InstallationDialog.cpp#L772) | Vorschau statt globaler Änderungsflags. |
| [CHeizkalenderInstallationApp::IsProgramsModified · 719](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L719) | Qt | [InstallationPlan.cpp L479](InstallationPlan.cpp#L479) | Programmänderungen aus dem Plan. |
| [CHeizkalenderInstallationApp::IsSysVarsModified · 729](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L729) | Qt | [InstallationDialog.cpp L855](InstallationDialog.cpp#L855) | Vergleich der Variablenbestände. |
| [CHeizkalenderInstallationApp::IsSysVarCompatibeWithModeScript1 · 739](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L739) | Ja | [InstallationPlan.cpp L45](InstallationPlan.cpp#L45) | Gleiche Zugangsfelder, beide ChurchDesk-Modi zusammengefasst. |
| [CHeizkalenderInstallationApp::LoadSystemVariablesFromCCU · 763](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L763) | Teil | [main.cpp L418](main.cpp#L418) | SysVars.hsc filtert vor dem Protokollieren. Weitere Aktornamen kommen über Devices.hsc. |
| [CHeizkalenderInstallationApp::LoadProgramsFromCCU · 817](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L817) | Teil | [main.cpp L454](main.cpp#L454) | Gewünschte Programmauswahl wirkt zusätzlich auf Export und Protokoll. |
| [CHeizkalenderInstallationApp::LoadDevicesFromCCU · 950](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L950) | Ja | [main.cpp L420](main.cpp#L420) | Devices.hsc liefert zusätzlich Variablennamen für den Raumdialog. |
| [CHeizkalenderInstallationApp::GetGrundTemperatur · 1014](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1014) | Teil | [RoomDialog.cpp L444](RoomDialog.cpp#L444) | Ersatzwert 16 bei fehlender Variable fehlt hier. Normalerweise greifen die Vorgaben. |
| [CHeizkalenderInstallationApp::SaveRoomMapToSysVars · 1022](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1022) | Teil | [Data.cpp L194](Data.cpp#L194) | Qt schreibt beide Listen in sortierter Reihenfolge. MFC vergleicht auch unabhängig von der Reihenfolge. |
| [CHeizkalenderInstallationApp::GenerateNewRoomName · 1070](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1070) | Ja | [RoomDialog.cpp L437](RoomDialog.cpp#L437) | Kollisionsfreie Nummerierung auch bei der Reparatur in InstallationPlan.cpp ab 172. |
| [CHeizkalenderInstallationApp::LoadRoomMapFromSysVars · 1079](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1079) | Ja | [Data.cpp L176](Data.cpp#L176) | Paarung nach Position, mehrere Räume über Pluszeichen. |
| [CHeizkalenderInstallationApp::RemovePrefix · 1104](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1104) | Qt | [InstallationPlan.cpp L375](InstallationPlan.cpp#L375) | Direkte Zeichenkettenoperationen. |
| [CHeizkalenderInstallationApp::AddPrefix · 1112](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1112) | Qt | [InstallationPlan.cpp L375](InstallationPlan.cpp#L375) | Direkte Zeichenkettenoperationen. |
| [CHeizkalenderInstallationApp::IsMatchingSysVar · 1117](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1117) | Vorgabe | [main.cpp L333](main.cpp#L333) | Auswahl nach Präfix und HK bzw. Programmfamilie. |
| [CHeizkalenderInstallationApp::IsMatchingPrefix · 1122](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1122) | Vorgabe | [main.cpp L333](main.cpp#L333) | Auswahl nach Präfix und HK bzw. Programmfamilie. |
| [CHeizkalenderInstallationApp::AddRoomPrefix · 1127](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1127) | Qt | [InstallationPlan.cpp L145](InstallationPlan.cpp#L145) | Raumpräfix zusammensetzen, prüfen und entfernen. |
| [CHeizkalenderInstallationApp::RemoveRoomPrefix · 1132](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1132) | Qt | [InstallationPlan.cpp L145](InstallationPlan.cpp#L145) | Raumpräfix zusammensetzen, prüfen und entfernen. |
| [CHeizkalenderInstallationApp::IsMatchingRoomPrefix · 1142](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1142) | Qt | [InstallationPlan.cpp L145](InstallationPlan.cpp#L145) | Raumpräfix zusammensetzen, prüfen und entfernen. |
| [CHeizkalenderInstallationApp::ReadResources · 1151](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1151) | Teil | [InstallationPlan.cpp L203](InstallationPlan.cpp#L203) | Automatische Räume für Church-Dienste vorhanden. Manueller Fall siehe Befunde. |
| [CHeizkalenderInstallationApp::ReadResourcesChurchTool · 1233](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1233) | Ja | [WGetEngine.cpp L53](WGetEngine.cpp#L53) | JSON-Auswertung mit Raumtypfilter und Option für alle Typen. |
| [CHeizkalenderInstallationApp::ReadResourcesChurchDesk · 1380](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1380) | Ja | [WGetEngine.cpp L93](WGetEngine.cpp#L93) | Organisations-ID, Token und Farbfilter. Qt erwartet numerische JSON-Werte. |
| [CreateUpdateScriptForProgram · 1441](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1441) | Ja | [InstallationPlan.cpp L466](InstallationPlan.cpp#L466) | UpdateProgram.hsc ersetzt die eingebettete ReGa-Vorlage. |
| [CHeizkalenderInstallationApp::GetNameFromScrip1Mode · 1480](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1480) | Qt | [InstallationPlan.cpp L365](InstallationPlan.cpp#L365) | Dateiname aus Modustext. |
| [CHeizkalenderInstallationApp::UpdatePrograms · 1510](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1510) | Teil | [InstallationPlan.cpp L350](InstallationPlan.cpp#L350) | Pflichtskripte und bereits installierte passende Tools. Andere Datumsprüfung. |
| [CHeizkalenderInstallationApp::FixScript1AfterModeChange · 1630](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1630) | Ja | [InstallationPlan.cpp L407](InstallationPlan.cpp#L407) | Moduswechsel erzwingt Austausch auch bei gleichem Datum. Sperre in review. |
| [CHeizkalenderInstallationApp::UpdateSimulation · 1666](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1666) | Teil | [main.cpp L538](main.cpp#L538) | Eigener Qt-Snapshot, keine MFC-Registry-Struktur. |
| [CHeizkalenderInstallationApp::UpdateCCU · 1709](../HeizkalenderInstallation/HeizkalenderInstallation.cpp#L1709) | Teil | [InstallationPlan.cpp L496](InstallationPlan.cpp#L496) | Plan und Übertragung getrennt. Löschreihenfolge und Rückmeldung siehe Befunde. |

### PropertySheet.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CPageBase::OnQueryCancel · 30](../HeizkalenderInstallation/PropertySheet.cpp#L30) | Ja | [InstallationDialog.cpp L772](InstallationDialog.cpp#L772) | Rückfrage beim Verwerfen, auch beim Trennen. |
| [CPageBase::OnApply · 44](../HeizkalenderInstallation/PropertySheet.cpp#L44) | Teil | [InstallationDialog.cpp L804](InstallationDialog.cpp#L804) | Seitenkontrolle und Bestätigung vorhanden. Fenster bleibt offen, nach CCU-Versuch getrennt. |
| [CPageBase::OnSetActive · 103](../HeizkalenderInstallation/PropertySheet.cpp#L103) | Qt | [InstallationDialog.cpp L302](InstallationDialog.cpp#L302) | Seitenbesuch merken. |
| [CInstallationsWizard::CInstallationsWizard · 115](../HeizkalenderInstallation/PropertySheet.cpp#L115) | Qt | [InstallationDialog.cpp L59](InstallationDialog.cpp#L59) | Navigation links und Seitenstapel, Lebensdauer über Qt. |
| [CInstallationsWizard::~CInstallationsWizard · 134](../HeizkalenderInstallation/PropertySheet.cpp#L134) | Qt | [InstallationDialog.cpp L59](InstallationDialog.cpp#L59) | Navigation links und Seitenstapel, Lebensdauer über Qt. |
| [CInstallationsWizard::OnInitDialog · 143](../HeizkalenderInstallation/PropertySheet.cpp#L143) | Qt | [InstallationDialog.cpp L59](InstallationDialog.cpp#L59) | Navigation links und Seitenstapel, Lebensdauer über Qt. |
| [CPageConnect::CPageConnect · 152](../HeizkalenderInstallation/PropertySheet.cpp#L152) | Qt | [main.cpp L237](main.cpp#L237) | Profilverlauf über ConnectionProfiles.cpp, Windows-Import ab dortiger Zeile 88. |
| [CPageConnect::DoDataExchange · 198](../HeizkalenderInstallation/PropertySheet.cpp#L198) | Teil | [InstallationDialog.cpp L391](InstallationDialog.cpp#L391) | Modusfelder vorhanden. Listenprüfung fehlt, Qt übernimmt Kalendertexte ungekürzt. |
| [CPageConnect::OnInitDialog · 326](../HeizkalenderInstallation/PropertySheet.cpp#L326) | Teil | [main.cpp L209](main.cpp#L209) | Eigener Simulationsablauf, keine entsprechende Startmeldung. |
| [CPageConnect::OnKillActive · 409](../HeizkalenderInstallation/PropertySheet.cpp#L409) | Fehlt | [InstallationDialog.cpp L361](InstallationDialog.cpp#L361) | Ohne Modus sind nach Verbindung alle Seiten erreichbar. |
| [CPageConnect::OnBnClickedAbout · 431](../HeizkalenderInstallation/PropertySheet.cpp#L431) | Ja | [main.cpp L169](main.cpp#L169) | Versionsinformation öffnen. |
| [SwitchToMode · 437](../HeizkalenderInstallation/PropertySheet.cpp#L437) | Ja | [InstallationDialog.cpp L391](InstallationDialog.cpp#L391) | Sichtbarkeit der Eingabefelder je Modus. |
| [CPageConnect::OnCbnSelchangeCbHost · 450](../HeizkalenderInstallation/PropertySheet.cpp#L450) | Ja | [main.cpp L263](main.cpp#L263) | Profil übernehmen. |
| [CPageConnect::OnCbnEditchangeCbHost · 466](../HeizkalenderInstallation/PropertySheet.cpp#L466) | Qt | [main.cpp L196](main.cpp#L196) | Bei manueller Hoständerung Passwort leeren und Zustand zurücksetzen. |
| [CPageConnect::OnCbnSelchangeCbMode · 475](../HeizkalenderInstallation/PropertySheet.cpp#L475) | Teil | [InstallationDialog.cpp L263](InstallationDialog.cpp#L263) | Warnungen zu Zugangsdaten und Listen zusammengefasst. |
| [CPageConnect::OnBnClickedBtConnect · 581](../HeizkalenderInstallation/PropertySheet.cpp#L581) | Teil | [main.cpp L374](main.cpp#L374) | Profilverlauf vorhanden. Bei unbekanntem Modus Hinweis in der Seite statt Meldungsfenster. |
| [CPageConnect::OnBnClickedBtReadres · 675](../HeizkalenderInstallation/PropertySheet.cpp#L675) | Teil | [InstallationDialog.cpp L623](InstallationDialog.cpp#L623) | Nur Church-Dienste. Kein entsprechender Listenlauf für Google und iCal. |
| [CPageSettings::CPageSettings · 701](../HeizkalenderInstallation/PropertySheet.cpp#L701) | Qt | [InstallationDialog.cpp L139](InstallationDialog.cpp#L139) | Aufbau der Einstellungsseite. |
| [CPageSettings::DoDataExchange · 709](../HeizkalenderInstallation/PropertySheet.cpp#L709) | Teil | [InstallationDialog.cpp L161](InstallationDialog.cpp#L161) | Schalter und Zahlenfelder vorhanden. Kurvenprüfung fehlt. |
| [CPageSettings::OnInitDialog · 842](../HeizkalenderInstallation/PropertySheet.cpp#L842) | Fehlt | [InstallationDialog.cpp L177](InstallationDialog.cpp#L177) | Keine Spinbuttons, Wertebereiche und Schrittweiten auf der Einstellungsseite. |
| [CPagePrograms::CPagePrograms · 874](../HeizkalenderInstallation/PropertySheet.cpp#L874) | Qt | [InstallationDialog.cpp L119](InstallationDialog.cpp#L119) | Programmseite. |
| [GetWinMergePath · 885](../HeizkalenderInstallation/PropertySheet.cpp#L885) | Ja | [InstallationDialog.cpp L475](InstallationDialog.cpp#L475) | WinMerge-Suche unter Windows. |
| [CPagePrograms::EnableControls · 905](../HeizkalenderInstallation/PropertySheet.cpp#L905) | Ja | [InstallationDialog.cpp L129](InstallationDialog.cpp#L129) | Freigabe des Vergleichs bei passender Auswahl. |
| [CPagePrograms::DoDataExchange · 910](../HeizkalenderInstallation/PropertySheet.cpp#L910) | Ja | [InstallationDialog.cpp L425](InstallationDialog.cpp#L425) | Programm, zwei Datumsstände und Aktion. |
| [CPagePrograms::OnInitDialog · 954](../HeizkalenderInstallation/PropertySheet.cpp#L954) | Qt | [InstallationDialog.cpp L119](InstallationDialog.cpp#L119) | Tabelle und Schaltflächen. |
| [CPagePrograms::OnLvnItemchangedLcData · 982](../HeizkalenderInstallation/PropertySheet.cpp#L982) | Ja | [InstallationDialog.cpp L129](InstallationDialog.cpp#L129) | Freigabe des Vergleichs bei passender Auswahl. |
| [CPagePrograms::OnBnClickedBtWinmerge · 989](../HeizkalenderInstallation/PropertySheet.cpp#L989) | Ja | [InstallationDialog.cpp L475](InstallationDialog.cpp#L475) | Temporäre Skriptdateien und externer Vergleich. |
| [CPagePrograms::OnNMDblclkLcData · 1067](../HeizkalenderInstallation/PropertySheet.cpp#L1067) | Ja | [InstallationDialog.cpp L136](InstallationDialog.cpp#L136) | Doppelklick startet Vergleich. |
| [CPageRooms::CPageRooms · 1076](../HeizkalenderInstallation/PropertySheet.cpp#L1076) | Qt | [InstallationDialog.cpp L232](InstallationDialog.cpp#L232) | Raumseite. |
| [CPageRooms::EnableControls · 1090](../HeizkalenderInstallation/PropertySheet.cpp#L1090) | Ja | [InstallationDialog.cpp L218](InstallationDialog.cpp#L218) | Auswahl steuert Bearbeiten und Löschen. |
| [CPageRooms::OnSetActive · 1097](../HeizkalenderInstallation/PropertySheet.cpp#L1097) | Fehlt | [InstallationDialog.cpp L361](InstallationDialog.cpp#L361) | Keine Sperre der Raumseite bei leerer Ressourcenliste. |
| [CPageRooms::DoDataExchange · 1110](../HeizkalenderInstallation/PropertySheet.cpp#L1110) | Teil | [RoomDialog.cpp L359](RoomDialog.cpp#L359) | Aufgeschlüsselte Raumdaten, abweichende Zahlendarstellung. |
| [CPageRooms::OnInitDialog · 1165](../HeizkalenderInstallation/PropertySheet.cpp#L1165) | Qt | [InstallationDialog.cpp L232](InstallationDialog.cpp#L232) | Raumtabelle und Aktionen. |
| [CPageRooms::OnNMDblclkLcRooms · 1202](../HeizkalenderInstallation/PropertySheet.cpp#L1202) | Ja | [InstallationDialog.cpp L226](InstallationDialog.cpp#L226) | Doppelklick bearbeitet Raum. |
| [CPageRooms::OnLvnItemchangedLcData · 1209](../HeizkalenderInstallation/PropertySheet.cpp#L1209) | Ja | [InstallationDialog.cpp L218](InstallationDialog.cpp#L218) | Auswahl steuert Bearbeiten und Löschen. |
| [CPageRooms::OnBnClickedBtNew · 1216](../HeizkalenderInstallation/PropertySheet.cpp#L1216) | Ja | [RoomDialog.cpp L430](RoomDialog.cpp#L430) | Neuer Raum mit Vorgaben und Namensprüfung. |
| [CPageRooms::OnBnClickedBtModify · 1250](../HeizkalenderInstallation/PropertySheet.cpp#L1250) | Teil | [RoomDialog.cpp L387](RoomDialog.cpp#L387) | Umbenennen aktualisiert Verweise an gleicher Position. Alte Namen bleiben teilweise reserviert. |
| [CPageRooms::OnBnClickedBtDelete · 1316](../HeizkalenderInstallation/PropertySheet.cpp#L1316) | Ja | [RoomDialog.cpp L416](RoomDialog.cpp#L416) | Raum und Referenzen zur Entfernung vormerken. |
| [CPageRooms::OnKeydownLcData · 1352](../HeizkalenderInstallation/PropertySheet.cpp#L1352) | Ja | [InstallationDialog.cpp L229](InstallationDialog.cpp#L229) | Entf-Taste. |
| [CPageSysvar::CPageSysvar · 1362](../HeizkalenderInstallation/PropertySheet.cpp#L1362) | Qt | [InstallationDialog.cpp L249](InstallationDialog.cpp#L249) | Variablenseite. |
| [CPageSysvar::EnableControls · 1373](../HeizkalenderInstallation/PropertySheet.cpp#L1373) | Ja | [InstallationDialog.cpp L254](InstallationDialog.cpp#L254) | Auswahl schaltet Details frei. |
| [CPageSysvar::DoDataExchange · 1378](../HeizkalenderInstallation/PropertySheet.cpp#L1378) | Ja | [InstallationDialog.cpp L574](InstallationDialog.cpp#L574) | Modusfilter, Name, Wert, differenzierter Status. |
| [CPageSysvar::OnInitDialog · 1418](../HeizkalenderInstallation/PropertySheet.cpp#L1418) | Qt | [InstallationDialog.cpp L249](InstallationDialog.cpp#L249) | Schreibgeschützte Tabelle. |
| [CPageSysvar::OnBnClickedBtInfo · 1449](../HeizkalenderInstallation/PropertySheet.cpp#L1449) | Ja | [InstallationDialog.cpp L527](InstallationDialog.cpp#L527) | Detaildialog. |
| [CPageSysvar::OnLvnItemchangedLcData · 1464](../HeizkalenderInstallation/PropertySheet.cpp#L1464) | Ja | [InstallationDialog.cpp L254](InstallationDialog.cpp#L254) | Auswahl schaltet Details frei. |
| [CPageSysvar::OnNMDblclkLcData · 1471](../HeizkalenderInstallation/PropertySheet.cpp#L1471) | Ja | [InstallationDialog.cpp L257](InstallationDialog.cpp#L257) | Doppelklick öffnet Details. |
| [CPageResources::CPageResources · 1480](../HeizkalenderInstallation/PropertySheet.cpp#L1480) | Qt | [InstallationDialog.cpp L197](InstallationDialog.cpp#L197) | Kalenderzuordnung. |
| [CPageResources::EnableControls · 1495](../HeizkalenderInstallation/PropertySheet.cpp#L1495) | Ja | [InstallationDialog.cpp L218](InstallationDialog.cpp#L218) | Auswahl steuert Schaltflächen. |
| [CPageResources::OnSetActive · 1501](../HeizkalenderInstallation/PropertySheet.cpp#L1501) | Teil | [InstallationDialog.cpp L361](InstallationDialog.cpp#L361) | Leere Seite zugänglich, in Qt auch zur Erstanlage von IDs nötig. |
| [SortFunc · 1514](../HeizkalenderInstallation/PropertySheet.cpp#L1514) | Teil | [InstallationDialog.cpp L28](InstallationDialog.cpp#L28) | Numerische Qt-Sortierung der angezeigten Texte statt Windows-Vergleich der Originaldaten. |
| [CPageResources::DoDataExchange · 1527](../HeizkalenderInstallation/PropertySheet.cpp#L1527) | Ja | [InstallationDialog.cpp L604](InstallationDialog.cpp#L604) | ID, Ressourcenname und verknüpfte Räume. |
| [CPageResources::OnInitDialog · 1559](../HeizkalenderInstallation/PropertySheet.cpp#L1559) | Qt | [InstallationDialog.cpp L197](InstallationDialog.cpp#L197) | Tabelle und Aktionen. |
| [CPageResources::OnNMDblclkLcRooms · 1590](../HeizkalenderInstallation/PropertySheet.cpp#L1590) | Ja | [InstallationDialog.cpp L226](InstallationDialog.cpp#L226) | Doppelklick öffnet Zuordnung. |
| [CPageResources::OnLvnItemchangedLcRooms · 1597](../HeizkalenderInstallation/PropertySheet.cpp#L1597) | Ja | [InstallationDialog.cpp L218](InstallationDialog.cpp#L218) | Auswahl steuert Schaltflächen. |
| [CPageResources::OnBnClickedBtDelete · 1604](../HeizkalenderInstallation/PropertySheet.cpp#L1604) | Ja | [InstallationDialog.cpp L711](InstallationDialog.cpp#L711) | Zuordnung entfernen. |
| [CPageResources::OnBnClickedBtModify · 1630](../HeizkalenderInstallation/PropertySheet.cpp#L1630) | Ja | [InstallationDialog.cpp L725](InstallationDialog.cpp#L725) | Auswahl mit Häkchen, Übernahme über saveAssignments. |
| [CPageResources::OnKeydownLcData · 1684](../HeizkalenderInstallation/PropertySheet.cpp#L1684) | Ja | [InstallationDialog.cpp L229](InstallationDialog.cpp#L229) | Entf-Taste. |
| [CPageResources::OnItemclickLcData · 1694](../HeizkalenderInstallation/PropertySheet.cpp#L1694) | Qt | [InstallationDialog.cpp L200](InstallationDialog.cpp#L200) | Sortierung per Spaltenkopf. |

### RaumDlg.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CRaumDlg::CRaumDlg · 30](../HeizkalenderInstallation/RaumDlg.cpp#L30) | Qt | [RoomDialog.cpp L42](RoomDialog.cpp#L42) | Dialog und Lebensdauer. |
| [CRaumDlg::~CRaumDlg · 38](../HeizkalenderInstallation/RaumDlg.cpp#L38) | Qt | [RoomDialog.cpp L42](RoomDialog.cpp#L42) | Dialog und Lebensdauer. |
| [CRaumDlg::SetDevType · 42](../HeizkalenderInstallation/RaumDlg.cpp#L42) | Ja | [RoomDialog.cpp L156](RoomDialog.cpp#L156) | Gespeicherten Gerätetyp auswählen. |
| [CRaumDlg::GetDevType · 56](../HeizkalenderInstallation/RaumDlg.cpp#L56) | Ja | [RoomDialog.cpp L174](RoomDialog.cpp#L174) | Gerätetyp und Betriebsart aus den Auswahlfeldern. |
| [CRaumDlg::GetDevMode · 70](../HeizkalenderInstallation/RaumDlg.cpp#L70) | Ja | [RoomDialog.cpp L174](RoomDialog.cpp#L174) | Gerätetyp und Betriebsart aus den Auswahlfeldern. |
| [SelectCBEntry · 80](../HeizkalenderInstallation/RaumDlg.cpp#L80) | Qt | [RoomDialog.cpp L205](RoomDialog.cpp#L205) | Kanalliste befüllen und Auswahl übernehmen. |
| [HatUngueltigeTemperaturquelle · 88](../HeizkalenderInstallation/RaumDlg.cpp#L88) | Ja | [RoomDialog.cpp L257](RoomDialog.cpp#L257) | HS-Temperaturquelle mit der Auswahlliste abgleichen und Doppelbelegung mit einem Schaltobjekt prüfen. |
| [CRaumDlg::DoDataExchange · 110](../HeizkalenderInstallation/RaumDlg.cpp#L110) | Teil | [RoomDialog.cpp L108](RoomDialog.cpp#L108) | Feldbelegung und Rückgabe über edited, abweichende Eingabefilter. |
| [CRaumDlg::OnInitDialog · 212](../HeizkalenderInstallation/RaumDlg.cpp#L212) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Grenzen vorhanden, Spinboxen mit Qt-Schrittverhalten. |
| [CRaumDlg::OnBnClickedBtTest · 290](../HeizkalenderInstallation/RaumDlg.cpp#L290) | Teil | [RoomDialog.cpp L275](RoomDialog.cpp#L275) | TestHeating.hsc und TestSwitch.hsc gemeinsam gesendet. Fehler bei unvollständiger Antwort betrifft gesamten Test. |
| [CRaumDlg::OnCbnSelchangeCbMode · 533](../HeizkalenderInstallation/RaumDlg.cpp#L533) | Ja | [RoomDialog.cpp L233](RoomDialog.cpp#L233) | Wohlfühl- und Grundtemperatur in H und HS freigegeben, in S gesperrt. Kanalauswahl je Betriebsart. |
| [CRaumDlg::OnOK · 605](../HeizkalenderInstallation/RaumDlg.cpp#L605) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Namen und Kollisionen prüfen. Qt sperrt weitere Zeichen und reservierte Altnamen. |
| [CRaumDlg::OnCbnSelchangeCbChannel1 · 634](../HeizkalenderInstallation/RaumDlg.cpp#L634) | Ja | [RoomDialog.cpp L216](RoomDialog.cpp#L216) | Typzuordnung über Datenpunkte, befüllt ab Zeile 126. |

### AboutDlg.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CAboutDlg::CAboutDlg · 30](../HeizkalenderInstallation/AboutDlg.cpp#L30) | Qt | [main.cpp L169](main.cpp#L169) | Info als Qt-Standarddialog. |
| [CAboutDlg::~CAboutDlg · 36](../HeizkalenderInstallation/AboutDlg.cpp#L36) | Qt | [main.cpp L169](main.cpp#L169) | Info als Qt-Standarddialog. |
| [CAboutDlg::DoDataExchange · 40](../HeizkalenderInstallation/AboutDlg.cpp#L40) | Qt | [main.cpp L169](main.cpp#L169) | Info als Qt-Standarddialog. |
| [CAboutDlg::OnInitDialog · 51](../HeizkalenderInstallation/AboutDlg.cpp#L51) | Qt | [main.cpp L169](main.cpp#L169) | Info als Qt-Standarddialog. |

### Controls.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [IsShiftKeyDown · 38](../HeizkalenderInstallation/Controls.cpp#L38) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Tastaturmodifikatoren durch Qt-Standardwidgets. |
| [IsCtrlKeyDown · 43](../HeizkalenderInstallation/Controls.cpp#L43) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Tastaturmodifikatoren durch Qt-Standardwidgets. |
| [IsMenuKeyDown · 48](../HeizkalenderInstallation/Controls.cpp#L48) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Tastaturmodifikatoren durch Qt-Standardwidgets. |
| [CEditSpinButtonCtrl::CEditSpinButtonCtrl · 80](../HeizkalenderInstallation/Controls.cpp#L80) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Spinbox-Ereignisse und Lebensdauer in Qt. |
| [CEditSpinButtonCtrl::~CEditSpinButtonCtrl · 85](../HeizkalenderInstallation/Controls.cpp#L85) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Spinbox-Ereignisse und Lebensdauer in Qt. |
| [CEditSpinButtonCtrl::PostNcDestroy · 89](../HeizkalenderInstallation/Controls.cpp#L89) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Spinbox-Ereignisse und Lebensdauer in Qt. |
| [CEditSpinButtonCtrl::OnDeltapos · 102](../HeizkalenderInstallation/Controls.cpp#L102) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Spinbox-Ereignisse und Lebensdauer in Qt. |
| [CEditSpinButtonCtrl::VScroll · 127](../HeizkalenderInstallation/Controls.cpp#L127) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Spinbox-Ereignisse und Lebensdauer in Qt. |
| [CEditSpinButtonCtrl::HScroll · 132](../HeizkalenderInstallation/Controls.cpp#L132) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Spinbox-Ereignisse und Lebensdauer in Qt. |
| [CEditBase::CEditBase · 141](../HeizkalenderInstallation/Controls.cpp#L141) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::~CEditBase · 150](../HeizkalenderInstallation/Controls.cpp#L150) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::Create · 171](../HeizkalenderInstallation/Controls.cpp#L171) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::PreSubclassWindow · 192](../HeizkalenderInstallation/Controls.cpp#L192) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::PreTranslateMessage · 208](../HeizkalenderInstallation/Controls.cpp#L208) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::ReformatControl · 242](../HeizkalenderInstallation/Controls.cpp#L242) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::EnableEmptyCtrl · 248](../HeizkalenderInstallation/Controls.cpp#L248) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::SmartSetWindowText · 256](../HeizkalenderInstallation/Controls.cpp#L256) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::GetAssocControl · 291](../HeizkalenderInstallation/Controls.cpp#L291) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::EnableAssocControl · 296](../HeizkalenderInstallation/Controls.cpp#L296) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::GetRectForAssocControl · 312](../HeizkalenderInstallation/Controls.cpp#L312) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::CreateSpinBtnCtrl · 331](../HeizkalenderInstallation/Controls.cpp#L331) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::DestroyAssocControl · 397](../HeizkalenderInstallation/Controls.cpp#L397) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnSize · 404](../HeizkalenderInstallation/Controls.cpp#L404) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::IsDirty · 422](../HeizkalenderInstallation/Controls.cpp#L422) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::EnableSelectOnSetFocus · 428](../HeizkalenderInstallation/Controls.cpp#L428) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::PrepareEditText · 435](../HeizkalenderInstallation/Controls.cpp#L435) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::InitControl · 439](../HeizkalenderInstallation/Controls.cpp#L439) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::FormatControl · 443](../HeizkalenderInstallation/Controls.cpp#L443) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::PostNcDestroy · 450](../HeizkalenderInstallation/Controls.cpp#L450) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnDestroy · 455](../HeizkalenderInstallation/Controls.cpp#L455) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnShowWindow · 467](../HeizkalenderInstallation/Controls.cpp#L467) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnEnable · 481](../HeizkalenderInstallation/Controls.cpp#L481) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnSetReadOnly · 489](../HeizkalenderInstallation/Controls.cpp#L489) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnSetText · 499](../HeizkalenderInstallation/Controls.cpp#L499) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnKillFocus · 507](../HeizkalenderInstallation/Controls.cpp#L507) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnSetFocus · 534](../HeizkalenderInstallation/Controls.cpp#L534) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnChar · 546](../HeizkalenderInstallation/Controls.cpp#L546) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnSysKeyDown · 553](../HeizkalenderInstallation/Controls.cpp#L553) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::OnGetDlgCode · 569](../HeizkalenderInstallation/Controls.cpp#L569) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditBase::SetCueBanner · 585](../HeizkalenderInstallation/Controls.cpp#L585) | Qt | [InstallationDialog.cpp L94](InstallationDialog.cpp#L94) | Qt übernimmt Erstellung, Layout, Fokus und Ereignisse. Eigene MFC-Fokuslogik nicht nachgebildet. |
| [CEditInt::CEditInt · 595](../HeizkalenderInstallation/Controls.cpp#L595) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditInt::~CEditInt · 605](../HeizkalenderInstallation/Controls.cpp#L605) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditInt::SubclassDlgItem · 617](../HeizkalenderInstallation/Controls.cpp#L617) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditInt::SetValue · 625](../HeizkalenderInstallation/Controls.cpp#L625) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditInt::SetStepValue · 635](../HeizkalenderInstallation/Controls.cpp#L635) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::GetValue · 642](../HeizkalenderInstallation/Controls.cpp#L642) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::SetMinMax · 653](../HeizkalenderInstallation/Controls.cpp#L653) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::GetMinMax · 660](../HeizkalenderInstallation/Controls.cpp#L660) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::EnableEmptyOnZero · 666](../HeizkalenderInstallation/Controls.cpp#L666) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::InitControl · 674](../HeizkalenderInstallation/Controls.cpp#L674) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditInt::IsValid · 679](../HeizkalenderInstallation/Controls.cpp#L679) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::ValidateControl · 696](../HeizkalenderInstallation/Controls.cpp#L696) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::FormatControl · 714](../HeizkalenderInstallation/Controls.cpp#L714) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::OnChar · 734](../HeizkalenderInstallation/Controls.cpp#L734) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::OnVScroll · 747](../HeizkalenderInstallation/Controls.cpp#L747) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditInt::OnHScroll · 796](../HeizkalenderInstallation/Controls.cpp#L796) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [DDX_EditInt · 801](../HeizkalenderInstallation/Controls.cpp#L801) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [DDX_EditInt · 816](../HeizkalenderInstallation/Controls.cpp#L816) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::CEditDouble · 827](../HeizkalenderInstallation/Controls.cpp#L827) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditDouble::~CEditDouble · 835](../HeizkalenderInstallation/Controls.cpp#L835) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditDouble::SubclassDlgItem · 847](../HeizkalenderInstallation/Controls.cpp#L847) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditDouble::SetValue · 854](../HeizkalenderInstallation/Controls.cpp#L854) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditDouble::SetStepValue · 863](../HeizkalenderInstallation/Controls.cpp#L863) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::GetValue · 870](../HeizkalenderInstallation/Controls.cpp#L870) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::SetPrecision · 881](../HeizkalenderInstallation/Controls.cpp#L881) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::SetMinMaxDefault · 892](../HeizkalenderInstallation/Controls.cpp#L892) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::SetMinMax · 917](../HeizkalenderInstallation/Controls.cpp#L917) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::GetMinMax · 924](../HeizkalenderInstallation/Controls.cpp#L924) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::InitControl · 930](../HeizkalenderInstallation/Controls.cpp#L930) | Qt | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Numerische Raumfelder als Qt-Spinboxen. |
| [CEditDouble::IsValid · 935](../HeizkalenderInstallation/Controls.cpp#L935) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::ValidateControl · 951](../HeizkalenderInstallation/Controls.cpp#L951) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::PrepareEditText · 967](../HeizkalenderInstallation/Controls.cpp#L967) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::FormatControl · 978](../HeizkalenderInstallation/Controls.cpp#L978) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::OnChar · 997](../HeizkalenderInstallation/Controls.cpp#L997) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::OnVScroll · 1029](../HeizkalenderInstallation/Controls.cpp#L1029) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditDouble::OnHScroll · 1078](../HeizkalenderInstallation/Controls.cpp#L1078) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [DDX_EditDouble · 1083](../HeizkalenderInstallation/Controls.cpp#L1083) | Teil | [RoomDialog.cpp L55](RoomDialog.cpp#L55) | Raumdialog mit Zahlenfeldern. Entsprechende Bedienung und Prüfung in den Einstellungen fehlt. |
| [CEditText::CEditText · 1100](../HeizkalenderInstallation/Controls.cpp#L1100) | Qt | [RoomDialog.cpp L42](RoomDialog.cpp#L42) | Textfeld und Lebensdauer in Qt. |
| [CEditText::~CEditText · 1106](../HeizkalenderInstallation/Controls.cpp#L1106) | Qt | [RoomDialog.cpp L42](RoomDialog.cpp#L42) | Textfeld und Lebensdauer in Qt. |
| [CEditText::SubclassDlgItem · 1120](../HeizkalenderInstallation/Controls.cpp#L1120) | Qt | [RoomDialog.cpp L42](RoomDialog.cpp#L42) | Textfeld und Lebensdauer in Qt. |
| [CEditText::OnLimitText · 1128](../HeizkalenderInstallation/Controls.cpp#L1128) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::OnChar · 1134](../HeizkalenderInstallation/Controls.cpp#L1134) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::OnPaste · 1149](../HeizkalenderInstallation/Controls.cpp#L1149) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::Filter · 1189](../HeizkalenderInstallation/Controls.cpp#L1189) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::Filter · 1251](../HeizkalenderInstallation/Controls.cpp#L1251) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::SetValue · 1277](../HeizkalenderInstallation/Controls.cpp#L1277) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::GetValue · 1285](../HeizkalenderInstallation/Controls.cpp#L1285) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::SetAllowedCharList · 1297](../HeizkalenderInstallation/Controls.cpp#L1297) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::GetAllowedCharList · 1302](../HeizkalenderInstallation/Controls.cpp#L1302) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::SetDisallowedCharList · 1307](../HeizkalenderInstallation/Controls.cpp#L1307) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::GetDisallowedCharList · 1312](../HeizkalenderInstallation/Controls.cpp#L1312) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::InitControl · 1317](../HeizkalenderInstallation/Controls.cpp#L1317) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::IsValid · 1324](../HeizkalenderInstallation/Controls.cpp#L1324) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |
| [CEditText::ValidateControl · 1334](../HeizkalenderInstallation/Controls.cpp#L1334) | Teil | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Länge und Prüfung beim Bestätigen, kein identischer Eingabe- und Einfügefilter. |

### Controls.h

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [SetEditType · 230](../HeizkalenderInstallation/Controls.h#L230) | Qt | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Feldspezifische Prüfung ohne allgemeinen Editierstil. |
| [GetEditType · 236](../HeizkalenderInstallation/Controls.h#L236) | Qt | [RoomDialog.cpp L164](RoomDialog.cpp#L164) | Feldspezifische Prüfung ohne allgemeinen Editierstil. |

### Data.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CListDevices::LoadFromString · 26](../HeizkalenderInstallation/Data.cpp#L26) | Ja | [Data.cpp L235](Data.cpp#L235) | Gerätezeilen plus zwei Zusatzformate für Systemvariablen. |
| [CListSystemVariables::LoadFromString · 44](../HeizkalenderInstallation/Data.cpp#L44) | Teil | [Data.cpp L152](Data.cpp#L152) | Prüfung und Dekodierung vor Übernahme. Gleiche Namen überschreiben sich. |
| [CListPrograms::LoadFromString · 69](../HeizkalenderInstallation/Data.cpp#L69) | Teil | [Data.cpp L152](Data.cpp#L152) | Prüfung und Dekodierung vor Übernahme. Gleiche Namen überschreiben sich. |
| [CDataSystemVariable::CDataSystemVariable · 87](../HeizkalenderInstallation/Data.cpp#L87) | Qt | [Data.cpp L54](Data.cpp#L54) | Aufbau aus Feldliste, auch für Vorgaben. |
| [CDataSystemVariable::CDataSystemVariable · 111](../HeizkalenderInstallation/Data.cpp#L111) | Qt | [Data.cpp L54](Data.cpp#L54) | Aufbau aus Feldliste, auch für Vorgaben. |
| [CDataSystemVariable::SetContent · 127](../HeizkalenderInstallation/Data.cpp#L127) | Teil | [Data.cpp L63](Data.cpp#L63) | Fließkommazahlen bleiben als Text. Boolesche Werte werden nur für 0 und 1 umgeformt. |
| [CDataSystemVariable::GetDataAsLine · 146](../HeizkalenderInstallation/Data.cpp#L146) | Qt | [Data.cpp L91](Data.cpp#L91) | Feldliste mit Untertyp, eigenes Simulationsformat. |
| [CDataSystemVariable::GetAttributesAsMap · 160](../HeizkalenderInstallation/Data.cpp#L160) | Ja | [Data.cpp L83](Data.cpp#L83) | Attribute in Schlüssel und Werte zerlegen. |
| [CDataSystemVariable::InitNeuerRaum · 173](../HeizkalenderInstallation/Data.cpp#L173) | Ja | [Data.cpp L71](Data.cpp#L71) | Neuer Heizraum mit IP, 20 Grad und Heizgruppe. |
| [CDataProgram::CDataProgram · 189](../HeizkalenderInstallation/Data.cpp#L189) | Ja | [Data.cpp L129](Data.cpp#L129) | Skripttext, erste Zeile, Datum und Originalkopie. |
| [CDataProgram::GetDataAsLine · 228](../HeizkalenderInstallation/Data.cpp#L228) | Qt | [Data.cpp L145](Data.cpp#L145) | Felder für die Qt-Simulation. |
| [SRaumDaten::LoadFromString · 241](../HeizkalenderInstallation/Data.cpp#L241) | Ja | [Data.cpp L259](Data.cpp#L259) | Modus V als S, Temperaturen, Zeiten und Aktoren. |
| [SRaumDaten::GetAsString · 288](../HeizkalenderInstallation/Data.cpp#L288) | Teil | [Data.cpp L281](Data.cpp#L281) | Status bleibt erhalten, andere Formatierung von Fließkommazahlen. |
| [CDataDevice::CDataDevice · 338](../HeizkalenderInstallation/Data.cpp#L338) | Ja | [Data.cpp L215](Data.cpp#L215) | Gerät und Datenpunkt aufteilen. |
| [CDataDevice::GetDataAsLine · 350](../HeizkalenderInstallation/Data.cpp#L350) | Fehlt | – | Keine eigene Geräte-Serialisierung. Geräteprotokoll nutzt die Rohantwort. |
| [StringToDataType · 359](../HeizkalenderInstallation/Data.cpp#L359) | Ja | [Data.cpp L24](Data.cpp#L24) | Typnummer umsetzen. |
| [StringToDataSubType · 380](../HeizkalenderInstallation/Data.cpp#L380) | Ja | [Data.cpp L31](Data.cpp#L31) | Untertyp umsetzen. |

### Data.h

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [Find · 35](../HeizkalenderInstallation/Data.h#L35) | Teil | [Data.h L106](Data.h#L106) | Namenssuche ohne gelöschte Einträge, eindeutige Schlüssel. |
| [CDataEntry · 49](../HeizkalenderInstallation/Data.h#L49) | Qt | [Data.h L57](Data.h#L57) | Standardinitialisierung. |
| [CDataSystemVariable · 80](../HeizkalenderInstallation/Data.h#L80) | Qt | [Data.h L57](Data.h#L57) | Standardinitialisierung. |
| [ClearContent · 100](../HeizkalenderInstallation/Data.h#L100) | Ja | [Data.h L68](Data.h#L68) | Inhalt über SetContent leeren. |
| [SRaumDaten · 127](../HeizkalenderInstallation/Data.h#L127) | Qt | [Data.h L241](Data.h#L241) | Initialwerte und gesonderter Aufruf von LoadFromString. |
| [SRaumDaten · 129](../HeizkalenderInstallation/Data.h#L129) | Qt | [Data.h L241](Data.h#L241) | Initialwerte und gesonderter Aufruf von LoadFromString. |
| [CDataProgram · 152](../HeizkalenderInstallation/Data.h#L152) | Qt | [Data.h L89](Data.h#L89) | Standardkonstruktor und Feldliste. |
| [ChannelTypeHeizung · 207](../HeizkalenderInstallation/Data.h#L207) | Ja | [Data.h L199](Data.h#L199) | Heizkanal. |
| [ChannelTypeWeatherStation · 208](../HeizkalenderInstallation/Data.h#L208) | Ja | [Data.h L194](Data.h#L194) | Wetterstation. |
| [ChannelTypeSchalten · 209](../HeizkalenderInstallation/Data.h#L209) | Ja | [Data.h L204](Data.h#L204) | Schaltkanal. |
| [GetDataPointName · 211](../HeizkalenderInstallation/Data.h#L211) | Ja | [Data.h L209](Data.h#L209) | Letztes Segment des Datenpunkts. |
| [IsActualTemperature · 219](../HeizkalenderInstallation/Data.h#L219) | Ja | [Data.cpp L222](Data.cpp#L222) | Isttemperatur. |
| [IsState · 224](../HeizkalenderInstallation/Data.h#L224) | Ja | [Data.h L217](Data.h#L217) | STATE erkennen. |
| [IsSetPointTemperature · 228](../HeizkalenderInstallation/Data.h#L228) | Ja | [Data.cpp L228](Data.cpp#L228) | Solltemperatur. |
| [CanWrite · 233](../HeizkalenderInstallation/Data.h#L233) | Ja | [Data.h L222](Data.h#L222) | Schreibbit. |
| [CanRead · 237](../HeizkalenderInstallation/Data.h#L237) | Ja | [Data.h L227](Data.h#L227) | Lesebit. |

### FileVersionInfo.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CFileVersionInfo::CFileVersionInfo · 29](../HeizkalenderInstallation/FileVersionInfo.cpp#L29) | Qt | [main.cpp L590](main.cpp#L590) | Installer-Version beim Build festgelegt. Kein allgemeiner Windows-Versionsleser nötig. |
| [CFileVersionInfo::~CFileVersionInfo · 35](../HeizkalenderInstallation/FileVersionInfo.cpp#L35) | Qt | [main.cpp L590](main.cpp#L590) | Installer-Version beim Build festgelegt. Kein allgemeiner Windows-Versionsleser nötig. |
| [CFileVersionInfo::Clear · 41](../HeizkalenderInstallation/FileVersionInfo.cpp#L41) | Qt | [main.cpp L590](main.cpp#L590) | Installer-Version beim Build festgelegt. Kein allgemeiner Windows-Versionsleser nötig. |
| [CFileVersionInfo::GetFileVersionInfo · 53](../HeizkalenderInstallation/FileVersionInfo.cpp#L53) | Qt | [main.cpp L590](main.cpp#L590) | Installer-Version beim Build festgelegt. Kein allgemeiner Windows-Versionsleser nötig. |
| [CFileVersionInfo::GetFileVersionInfo · 62](../HeizkalenderInstallation/FileVersionInfo.cpp#L62) | Qt | [main.cpp L590](main.cpp#L590) | Installer-Version beim Build festgelegt. Kein allgemeiner Windows-Versionsleser nötig. |
| [CFileVersionInfo::GetValue · 100](../HeizkalenderInstallation/FileVersionInfo.cpp#L100) | Qt | [main.cpp L590](main.cpp#L590) | Installer-Version beim Build festgelegt. Kein allgemeiner Windows-Versionsleser nötig. |
| [CFileVersionInfo::DllGetVersion · 124](../HeizkalenderInstallation/FileVersionInfo.cpp#L124) | Qt | [main.cpp L590](main.cpp#L590) | Installer-Version beim Build festgelegt. Kein allgemeiner Windows-Versionsleser nötig. |

### FileVersionInfo.h

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [IsValid · 36](../HeizkalenderInstallation/FileVersionInfo.h#L36) | Qt | [main.cpp L169](main.cpp#L169) | Eigene Versionsinformation im Infofenster. |
| [GetFileVersion · 40](../HeizkalenderInstallation/FileVersionInfo.h#L40) | Qt | [main.cpp L169](main.cpp#L169) | Eigene Versionsinformation im Infofenster. |
| [GetProductName · 44](../HeizkalenderInstallation/FileVersionInfo.h#L44) | Qt | [main.cpp L169](main.cpp#L169) | Eigene Versionsinformation im Infofenster. |
| [GetProductVersion · 48](../HeizkalenderInstallation/FileVersionInfo.h#L48) | Qt | [main.cpp L169](main.cpp#L169) | Eigene Versionsinformation im Infofenster. |
| [GetLegalCopyright · 52](../HeizkalenderInstallation/FileVersionInfo.h#L52) | Qt | [main.cpp L169](main.cpp#L169) | Eigene Versionsinformation im Infofenster. |

### HeizkalenderInstallation.h

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [GetScript1Name · 141](../HeizkalenderInstallation/HeizkalenderInstallation.h#L141) | Qt | [InstallationPlan.cpp L365](InstallationPlan.cpp#L365) | Qt bildet die Dateivariante für alle fünf Modi. Der MFC-Helfer kennt nur die drei Church-Varianten. |

### Helper.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [StrValueByIndex · 23](../HeizkalenderInstallation/Helper.cpp#L23) | Qt | [Data.cpp L259](Data.cpp#L259) | QString-Abschnitte und Feldlisten. |
| [NumberOfStrValues · 48](../HeizkalenderInstallation/Helper.cpp#L48) | Qt | [Data.cpp L259](Data.cpp#L259) | QString-Abschnitte und Feldlisten. |
| [UTF8toUnicode · 63](../HeizkalenderInstallation/Helper.cpp#L63) | Qt | [InstallationPlan.cpp L24](InstallationPlan.cpp#L24) | Zeichensätze über Qt-Konvertierung, CCU-Ausgabe zusätzlich auf Latin-1 geprüft. |
| [ISO8859_1_toUnicode · 134](../HeizkalenderInstallation/Helper.cpp#L134) | Qt | [InstallationPlan.cpp L24](InstallationPlan.cpp#L24) | Zeichensätze über Qt-Konvertierung, CCU-Ausgabe zusätzlich auf Latin-1 geprüft. |
| [UnicodeToUTF8 · 197](../HeizkalenderInstallation/Helper.cpp#L197) | Qt | [InstallationPlan.cpp L24](InstallationPlan.cpp#L24) | Zeichensätze über Qt-Konvertierung, CCU-Ausgabe zusätzlich auf Latin-1 geprüft. |
| [LoadStringFromResource · 252](../HeizkalenderInstallation/Helper.cpp#L252) | Qt | [InstallationPlan.cpp L466](InstallationPlan.cpp#L466) | Eingebettete Dateien über Qt-Ressourcen. |
| [LoadStringFromResource · 344](../HeizkalenderInstallation/Helper.cpp#L344) | Qt | [InstallationPlan.cpp L466](InstallationPlan.cpp#L466) | Eingebettete Dateien über Qt-Ressourcen. |
| [StringToDouble · 353](../HeizkalenderInstallation/Helper.cpp#L353) | Teil | [Data.cpp L281](Data.cpp#L281) | Qt-Zahlenkonvertierung, keine durchgängige MFC-Rundung. |
| [DoubleToString · 359](../HeizkalenderInstallation/Helper.cpp#L359) | Teil | [Data.cpp L281](Data.cpp#L281) | Qt-Zahlenkonvertierung, keine durchgängige MFC-Rundung. |
| [RoundDouble · 378](../HeizkalenderInstallation/Helper.cpp#L378) | Teil | [Data.cpp L281](Data.cpp#L281) | Qt-Zahlenkonvertierung, keine durchgängige MFC-Rundung. |
| [StringToBool · 399](../HeizkalenderInstallation/Helper.cpp#L399) | Ja | [Data.cpp L43](Data.cpp#L43) | Booleschen Wert einlesen. |
| [BoolToString · 409](../HeizkalenderInstallation/Helper.cpp#L409) | Ja | [Data.cpp L48](Data.cpp#L48) | Booleschen Text erzeugen. |
| [IsBool · 414](../HeizkalenderInstallation/Helper.cpp#L414) | Teil | [InstallationPlan.cpp L590](InstallationPlan.cpp#L590) | Prüfung beim Erzeugen des Updates, eingeschränkte Schreibweisen. |
| [DATEToSystemTime · 423](../HeizkalenderInstallation/Helper.cpp#L423) | Qt | [InstallationDialog.cpp L466](InstallationDialog.cpp#L466) | Darstellung über QDate. Keine allgemeine OLE-Zeitkonvertierung erforderlich. |
| [DateToString · 429](../HeizkalenderInstallation/Helper.cpp#L429) | Qt | [InstallationDialog.cpp L466](InstallationDialog.cpp#L466) | Darstellung über QDate. Keine allgemeine OLE-Zeitkonvertierung erforderlich. |
| [DateToString · 445](../HeizkalenderInstallation/Helper.cpp#L445) | Qt | [InstallationDialog.cpp L466](InstallationDialog.cpp#L466) | Darstellung über QDate. Keine allgemeine OLE-Zeitkonvertierung erforderlich. |
| [DateToString · 461](../HeizkalenderInstallation/Helper.cpp#L461) | Qt | [InstallationDialog.cpp L466](InstallationDialog.cpp#L466) | Darstellung über QDate. Keine allgemeine OLE-Zeitkonvertierung erforderlich. |
| [DateToString · 469](../HeizkalenderInstallation/Helper.cpp#L469) | Qt | [InstallationDialog.cpp L466](InstallationDialog.cpp#L466) | Darstellung über QDate. Keine allgemeine OLE-Zeitkonvertierung erforderlich. |
| [GetFileContent · 474](../HeizkalenderInstallation/Helper.cpp#L474) | Qt | [InstallationPlan.cpp L312](InstallationPlan.cpp#L312) | Skripte per QFile laden. |
| [DateToString · 495](../HeizkalenderInstallation/Helper.cpp#L495) | Qt | [InstallationDialog.cpp L466](InstallationDialog.cpp#L466) | Darstellung über QDate. Keine allgemeine OLE-Zeitkonvertierung erforderlich. |
| [ParseDate · 503](../HeizkalenderInstallation/Helper.cpp#L503) | Qt | [Data.cpp L121](Data.cpp#L121) | Stand-Datum per Muster und QDate. |
| [ParseDate · 516](../HeizkalenderInstallation/Helper.cpp#L516) | Qt | [Data.cpp L121](Data.cpp#L121) | Stand-Datum per Muster und QDate. |
| [IsUnicodeSpace · 529](../HeizkalenderInstallation/Helper.cpp#L529) | Qt | [InstallationDialog.cpp L689](InstallationDialog.cpp#L689) | Qt-Whitespace-Behandlung. |
| [CleanupNameForRoom · 554](../HeizkalenderInstallation/Helper.cpp#L554) | Ja | [Data.cpp L208](Data.cpp#L208) | Unzulässige Zeichen entfernen. |
| [QuoteString · 564](../HeizkalenderInstallation/Helper.cpp#L564) | Qt | [InstallationPlan.cpp L32](InstallationPlan.cpp#L32) | Maskierung für ReGa. |
| [AppendDelimiter · 577](../HeizkalenderInstallation/Helper.cpp#L577) | Qt | [Data.cpp L176](Data.cpp#L176) | QString und QStringList mit split und join. |
| [AppendDelimiter · 583](../HeizkalenderInstallation/Helper.cpp#L583) | Qt | [Data.cpp L176](Data.cpp#L176) | QString und QStringList mit split und join. |
| [AppendTextWithDelimiter · 589](../HeizkalenderInstallation/Helper.cpp#L589) | Qt | [Data.cpp L176](Data.cpp#L176) | QString und QStringList mit split und join. |
| [AppendTextWithDelimiter · 595](../HeizkalenderInstallation/Helper.cpp#L595) | Qt | [Data.cpp L176](Data.cpp#L176) | QString und QStringList mit split und join. |
| [ContainerToString · 601](../HeizkalenderInstallation/Helper.cpp#L601) | Qt | [Data.cpp L176](Data.cpp#L176) | QString und QStringList mit split und join. |
| [SetToString · 616](../HeizkalenderInstallation/Helper.cpp#L616) | Qt | [Data.cpp L176](Data.cpp#L176) | QString und QStringList mit split und join. |
| [ListToString · 622](../HeizkalenderInstallation/Helper.cpp#L622) | Qt | [Data.cpp L176](Data.cpp#L176) | QString und QStringList mit split und join. |
| [SplitString · 627](../HeizkalenderInstallation/Helper.cpp#L627) | Qt | [Data.cpp L176](Data.cpp#L176) | QString und QStringList mit split und join. |
| [DDX_Check · 661](../HeizkalenderInstallation/Helper.cpp#L661) | Qt | [InstallationDialog.cpp L161](InstallationDialog.cpp#L161) | Kontrollkästchen über Signale. |
| [GetHTTPStatusText · 721](../HeizkalenderInstallation/Helper.cpp#L721) | Qt | [ScriptEngine.cpp L61](ScriptEngine.cpp#L61) | HTTP-Status und Netzwerkfehler über Qt. |

### Helper.h

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CStringRes · 32](../HeizkalenderInstallation/Helper.h#L32) | Qt | [main.cpp L64](main.cpp#L64) | Qt-Texte und Übersetzung der Standardschaltflächen. |
| [IntToString · 47](../HeizkalenderInstallation/Helper.h#L47) | Qt | [Data.cpp L259](Data.cpp#L259) | QString-Zahlenkonvertierung. |
| [StringToInt · 54](../HeizkalenderInstallation/Helper.h#L54) | Qt | [Data.cpp L259](Data.cpp#L259) | QString-Zahlenkonvertierung. |
| [IsSystemTimeNull · 86](../HeizkalenderInstallation/Helper.h#L86) | Qt | [Data.cpp L121](Data.cpp#L121) | Qt-Datumsprüfung ohne OLE-Nullwert. |
| [IsDateValid · 92](../HeizkalenderInstallation/Helper.h#L92) | Qt | [Data.cpp L121](Data.cpp#L121) | Qt-Datumsprüfung ohne OLE-Nullwert. |
| [IsDateValid · 97](../HeizkalenderInstallation/Helper.h#L97) | Qt | [Data.cpp L121](Data.cpp#L121) | Qt-Datumsprüfung ohne OLE-Nullwert. |
| [operator() · 106](../HeizkalenderInstallation/Helper.h#L106) | Qt | [InstallationPlan.cpp L309](InstallationPlan.cpp#L309) | Vergleich ohne Berücksichtigung der Großschreibung beim Sortieren der Dateinamen. |
| [operator() · 114](../HeizkalenderInstallation/Helper.h#L114) | Teil | [Data.h L152](Data.h#L152) | QCollator mit numerischer Sortierung statt StrCmpLogicalW. |

### RessourceDlg.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CRessourceDlg::CRessourceDlg · 33](../HeizkalenderInstallation/RessourceDlg.cpp#L33) | Qt | [InstallationDialog.cpp L733](InstallationDialog.cpp#L733) | Modal erzeugter Dialog. |
| [CRessourceDlg::~CRessourceDlg · 39](../HeizkalenderInstallation/RessourceDlg.cpp#L39) | Qt | [InstallationDialog.cpp L733](InstallationDialog.cpp#L733) | Modal erzeugter Dialog. |
| [CRessourceDlg::DoDataExchange · 43](../HeizkalenderInstallation/RessourceDlg.cpp#L43) | Ja | [InstallationDialog.cpp L738](InstallationDialog.cpp#L738) | Raumnamen ohne Präfix, Auswahl intern mit vollem Schlüssel. |
| [CRessourceDlg::OnInitDialog · 79](../HeizkalenderInstallation/RessourceDlg.cpp#L79) | Qt | [InstallationDialog.cpp L734](InstallationDialog.cpp#L734) | Titel mit Ressourcendaten, Qt-Listenlayout. |

### ScriptEngine.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CScriptEngine::CScriptEngine · 25](../HeizkalenderInstallation/ScriptEngine.cpp#L25) | Qt | [ScriptEngine.cpp L26](ScriptEngine.cpp#L26) | Endpunkt und Zugangsdaten. |
| [CScriptEngine::ExecuteScript · 38](../HeizkalenderInstallation/ScriptEngine.cpp#L38) | Ja | [ScriptEngine.cpp L41](ScriptEngine.cpp#L41) | HTTP-POST mit Anfangs- und Endmarke, XML-Abtrennung und Fehlerprüfung. |
| [CScriptEngine::GetLastErrorText · 162](../HeizkalenderInstallation/ScriptEngine.cpp#L162) | Qt | [ScriptEngine.cpp L56](ScriptEngine.cpp#L56) | Fehlertext direkt an den Aufrufer. |

### ScriptEngine.h

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [ExecuteScript · 28](../HeizkalenderInstallation/ScriptEngine.h#L28) | Qt | [ScriptEngine.cpp L41](ScriptEngine.cpp#L41) | Gemeinsamer asynchroner Aufruf mit Fehlerübergabe. |
| [GetLastError · 35](../HeizkalenderInstallation/ScriptEngine.h#L35) | Qt | [ScriptEngine.cpp L41](ScriptEngine.cpp#L41) | Gemeinsamer asynchroner Aufruf mit Fehlerübergabe. |

### SysVarDlg.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CSysVarDlg::CSysVarDlg · 33](../HeizkalenderInstallation/SysVarDlg.cpp#L33) | Qt | [InstallationDialog.cpp L547](InstallationDialog.cpp#L547) | Modaler Qt-Dialog. |
| [CSysVarDlg::~CSysVarDlg · 39](../HeizkalenderInstallation/SysVarDlg.cpp#L39) | Qt | [InstallationDialog.cpp L547](InstallationDialog.cpp#L547) | Modaler Qt-Dialog. |
| [CSysVarDlg::DoDataExchange · 43](../HeizkalenderInstallation/SysVarDlg.cpp#L43) | Vorgabe | [InstallationDialog.cpp L527](InstallationDialog.cpp#L527) | Alter und neuer Inhalt, Beschreibung, Typ Float statt Integer. |
| [CSysVarDlg::OnInitDialog · 106](../HeizkalenderInstallation/SysVarDlg.cpp#L106) | Vorgabe | [InstallationDialog.cpp L527](InstallationDialog.cpp#L527) | Alter und neuer Inhalt, Beschreibung, Typ Float statt Integer. |

### WarningDlg.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CWarningDlg::CWarningDlg · 30](../HeizkalenderInstallation/WarningDlg.cpp#L30) | Qt | [main.cpp L604](main.cpp#L604) | Startwarnung mit dauerhaftem Ausblenden. |
| [CWarningDlg::~CWarningDlg · 37](../HeizkalenderInstallation/WarningDlg.cpp#L37) | Qt | [main.cpp L604](main.cpp#L604) | Startwarnung mit dauerhaftem Ausblenden. |
| [CWarningDlg::DoDataExchange · 41](../HeizkalenderInstallation/WarningDlg.cpp#L41) | Qt | [main.cpp L604](main.cpp#L604) | Startwarnung mit dauerhaftem Ausblenden. |

### WGetEngine.cpp

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [CWGetEngine::CWGetEngine · 25](../HeizkalenderInstallation/WGetEngine.cpp#L25) | Qt | [WGetEngine.cpp L28](WGetEngine.cpp#L28) | Asynchrones GET, HTTP-Fehler und JSON-Prüfung. |
| [CWGetEngine::Get · 30](../HeizkalenderInstallation/WGetEngine.cpp#L30) | Qt | [WGetEngine.cpp L28](WGetEngine.cpp#L28) | Asynchrones GET, HTTP-Fehler und JSON-Prüfung. |
| [CWGetEngine::GetLastErrorText · 104](../HeizkalenderInstallation/WGetEngine.cpp#L104) | Qt | [WGetEngine.cpp L28](WGetEngine.cpp#L28) | Asynchrones GET, HTTP-Fehler und JSON-Prüfung. |

### WGetEngine.h

| MFC | Befund | Qt | Abgleich |
| --- | --- | --- | --- |
| [GetLastError · 29](../HeizkalenderInstallation/WGetEngine.h#L29) | Qt | [WGetEngine.cpp L38](WGetEngine.cpp#L38) | Fehler im Callback. |
