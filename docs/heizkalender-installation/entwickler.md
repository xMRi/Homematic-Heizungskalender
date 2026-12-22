# Heizkalender-Installation für Entwickler

Die MFC-Version läuft unter Windows, die Qt-Version unter Windows und Linux. Beide lesen dieselben Heizkalender-Skripte. Das [Anwenderhandbuch](readme.md) beschreibt die Einrichtung der CCU.

[Build und Release](../build-release.md) erklärt die Voraussetzungen, Projektmappen, Build-Skripte und GitHub Actions.

## Quellcode und Ressourcen

| Aufgabe | MFC | Qt |
| --- | --- | --- |
| Start, Argumente und Verbindung | `HeizkalenderInstallation.cpp`, `PropertySheet.cpp` | `main.cpp`, `ConnectionProfiles.cpp` |
| Seiten und Dialoge | `PropertySheet.cpp`, `RaumDlg.cpp`, `SysVarDlg.cpp` | `InstallationDialog.cpp`, `RoomDialog.cpp` |
| Daten und geplante Änderungen | `Data.cpp`, `HeizkalenderInstallation.cpp` | `Data.cpp`, `InstallationPlan.cpp` |
| Kommunikation mit CCU und Kalenderdiensten | `ScriptEngine.cpp`, `WGetEngine.cpp` | `ScriptEngine.cpp`, `WGetEngine.cpp` |

Jedes Projekt besitzt einen eigenen Ordner `res` mit Symbol, Logo, Programmvorlagen und der Datei `SYSVARS-InitValues.txt`. Die Qt-internen ReGa-Abfragen liegen als HSC-Dateien im Qt-Projekt. Die auf der CCU zu installierenden Programme liegen unter `Skripte`. Zum Bauen der Qt-Anwendung reichen das Qt-Projekt, die Skripte und die vorbereiteten Buildwerkzeuge und Bibliotheken.

### Vom Einlesen bis zum Speichern

Im Qt-Projekt lässt sich der Ablauf am besten in dieser Reihenfolge nachvollziehen.

1. In `main.cpp` startet `ConnectToCCU` die Abfragen. Nach jeder Antwort ruft `readPage` das passende `LoadFromString` aus `Data.cpp` auf. Die Abfragen folgen asynchron aufeinander. `ConnectToSimulation` lädt stattdessen die gespeicherten Listen.
2. Wie bei MFC stehen die Datenklassen in `Data.h`. `CListSystemVariables` und `CListPrograms` verwenden den vollständigen Namen als Schlüssel. `CListDevices` enthält für einen Kanal gegebenenfalls mehrere Datenpunkte. `SRaumDaten` zerlegt den Inhalt einer Raumvariablen. Die Grundtemperatur wird explizit übergeben.
3. `openInstallation` ruft `AnalyseLoadedData` in `InstallationPlan.cpp` auf. Die Funktion erkennt den Kalendermodus und merkt alte Variablennamen zur Umbenennung vor. `UpdateSystemVariables` gleicht den Bestand mit den Vorgaben ab. Die Seiten bearbeiten gemeinsam den Entwurf `desired`. `AnalyseRoomData` ermittelt fehlende Räume und Namenskorrekturen für die Vorschau.
4. `LoadRoomMapFromSysVars` verbindet die Ressourcen aus `HK1-R-Liste` mit den zugehörigen Gruppen aus `HK2-HKG-Liste`. `SaveRoomMapToSysVars` schreibt beide Listen in derselben Reihenfolge in den Entwurf. Eine leere Gruppe zwischen zwei belegten Gruppen muss erhalten bleiben.
5. `UpdatePrograms` ermittelt die Programmaktionen einschließlich des Moduswechsels bei Skript 1. `buildInstallationPlan` erstellt die Änderungsliste und das ReGa-Skript. Erst nach der Bestätigung in `review` ruft das Fenster `UpdateCCU` oder `UpdateSimulation` auf.

### Unterschiede zur MFC-Version

| Bereich | Verhalten der Qt-Version |
| --- | --- |
| Datenhaltung | Die Qt-Listen für Variablen und Programme verwenden eine nach Namen geordnete Map. MFC durchsucht eine Liste. Für den Vergleich der Update-Skripte kann dadurch die Reihenfolge der Objekte abweichen. |
| Kalendermodus | Qt wertet zuerst die Überschrift von Skript 1 aus. MFC prüft zuerst die vorhandenen Kalender-Variablen. Bei widersprüchlichen Daten den erkannten Modus vor dem Speichern kontrollieren. |
| Raumkorrekturen | Nur Variablen mit dem Raumpräfix der Installation werden umbenannt. Eine Zuordnung zu einem fremden Namen führt zu einem Verweis auf eine lokale Raumvariable. |
| Programmstand | Alle eingelesenen Programme mit dem gewählten Präfix werden gegen das Paketdatum geprüft, auch ohne lokale Datei. Bei Skript 1 gelten zusätzlich die Datumsstände der installierten und der neu gewählten Variante. |
| Simulation | Qt behält das bisherige Format unter `Simulation/Snapshot` bei. Das MFC-Programm verwaltet eigene Registry-Einträge. |
| Skriptvergleich | Unter Windows öffnen **Änderungen** und der Doppelklick auf ein vergleichbares Programm WinMerge. Links steht der neue Stand mit Präfix, rechts das eingelesene Skript. Beide Dateien bleiben im temporären Verzeichnis. |

### Vorgaben für Systemvariablen und manueller Abgleich

Die Vorgaben für Qt in `HeizkalenderInstallationQT\res\SYSVARS-InitValues.txt` pflegen. Die erste Zeile beschreibt die Spalten. Tabulatoren und leere Felder beibehalten, in Latin-1 speichern und anschließend neu bauen. Der Installer verwendet die tatsächlichen IDs der CCU. Die IDs in der Datei dienen der Übersicht.

Der Abgleich ist freiwillig und läuft nur von MFC nach Qt. Er vergleicht die Dateien per SHA-256 und ersetzt abweichende Kopien von `SYSVARS-InitValues.txt`, `logo.png`, `HeizkalenderInstallation.ico` und `Create_*.hsc`. Er löscht keine Qt-Dateien. Eigenständige Änderungen vor dem Abgleich sichern.

```powershell
.\HeizkalenderInstallationQT\SyncResources.ps1 -WhatIf
.\HeizkalenderInstallationQT\SyncResources.ps1
```

## Version und Skriptstand pflegen

1. Die Version je Installer getrennt pflegen. Für MFC gilt `HeizkalenderInstallation\HeizkalenderInstallation.rc`, für Qt `HeizkalenderInstallationQT\app.rc`. In der jeweiligen Datei die numerischen Felder `FILEVERSION` und `PRODUCTVERSION` sowie die Texte `FileVersion` und `ProductVersion` gemeinsam aktualisieren. CMake liest die lokale Qt-`FILEVERSION` für die Anzeige auf der Startseite.
2. Im Kopf geänderter Heizkalender-Skripte den Eintrag `Stand: TT.MM.JJJJ` aktualisieren. Der Softwarestand auf der Startseite ist das jüngste Datum der fünf Varianten von Skript 1, der Skripte 2 und 3, des Open-Meteo-Skripts, der Heizkurvenkontrolle und der Systemprotokollsicherung. Dateizeitstempel spielen dabei keine Rolle.
3. Beide Varianten bauen. Unter **Eigenschaften → Details** der EXE die vierteilige Dateiversion prüfen. Auf **Verbinden** erscheinen die ersten drei Teile und das Skriptdatum. Bei fehlenden oder ungültigen Pflichtdateien meldet der Qt-Installer den Pfad und die betroffenen Dateien und beendet den Start. Er prüft die erste Zeile, das Datum und außer bei der Systemprotokollsicherung die Deklaration `string vrp="";`.

## Automatische Tests ohne CCU

Die Tests öffnen kurz Qt-Dialoge und bedienen sie automatisch. Das Testprogramm ersetzt die CCU-Kommunikation des Raumdialogs durch lokale Antworten. Es prüft die Grenzen und Schrittweiten der Spinbuttons, die Heizkurve, die Seitenfreigabe, manuelle Ressourcen und die getrennte Behandlung von Kanalfehlern. Der Raumdialogtest prüft die Freigabe beider Temperaturfelder in H, S und HS sowie das Speichern, erneute Öffnen und Zurücksetzen der Grundtemperatur in HS. Unter Linux läuft CTest mit der Qt-Plattform `offscreen`.

Nach dem Einrichten der statischen Bibliotheken in der Developer PowerShell aus dem Qt-Projektverzeichnis ausführen. Die Tests verwenden die externen Skripte aus dem benachbarten Ordner `Skripte`. Der normale Anwendungsbuild überspringt das Testprogramm.

```powershell
if (!$env:VCPKG_ROOT) { $env:VCPKG_ROOT = Join-Path $env:VSINSTALLDIR 'VC\vcpkg' }
cmake --preset vs-static
cmake --build out/vs-static/local-build --config Debug --target InstallerTests
ctest --test-dir out/vs-static/local-build -C Debug --output-on-failure
```

`tests/InstallerTests.cpp` prüft das Einlesen von Beispieldaten, das bisherige Qt-Simulationsformat, die Geräteauswahl und die Raumkodierung. Für jeden der fünf Kalendermodi läuft die Planung mit leerem Präfix und mit `A-`. Die Tests prüfen unter anderem eine Neuinstallation, einen unveränderten Bestand, Raumkorrekturen, Typwechsel und Downgrades. Sie führen das erzeugte ReGa-Skript nicht aus. Für den direkten Vergleich beider Installer auf einer Test-CCU die jeweiligen Ausgangsdaten sichern und vor jedem Lauf wiederherstellen.

## Update-Schutz der Qt-Version prüfen

Für diese Tests eine lokale Simulation mit einem eigenen Testpräfix verwenden. Vorhandene Simulationsdaten bleiben beim Schließen ohne Speichern unverändert.

1. Einen leeren Testordner mit `"-skripte:C:\Test\Leer"` angeben. Der Installer muss die zehn fehlenden Skripte melden, auch wenn neben der EXE ein vollständiger Satz vorhanden ist.
2. Mit dem vollständigen Paket und `-simulation` eine Testinstallation anlegen. Den Kalendermodus auswählen und direkt auf **Verbinden** den Button **Speichern** drücken. Die Bestätigung muss nur die lokale Simulation betreffen. Unter **Details** alle geplanten Aktionen und die neuen Variableninhalte prüfen. Es darf kein ReGa-Skript erscheinen. **Nein** muss den Entwurf auf derselben Seite erhalten.
3. Die Skripte in einen eigenen Testordner kopieren. In der dortigen Variante von Skript 1 das Datum hinter `Stand:` zurücksetzen. Die gespeicherte Simulation mit diesem Skriptordner neu laden. Unter **Programme** müssen alle Programmupdates gesperrt sein, auch wenn ein anderes Paket-Skript neuer ist.
4. Nur in der Simulation **Programmupdate erzwingen** aktivieren. Vor dem Speichern muss der Installer die betroffenen Programme nennen. **Nein** wählen und beim Schließen prüfen, dass das Verwerfen der Änderungen eine eigene Bestätigung erfordert.

## Test vor der Weitergabe

* Mit `-simulation` starten. Ein externes Verzeichnis lässt sich bei beiden Installern mit `"-skripte:C:\Mein Ordner\Skripte"` angeben.
* Mit identischen Testdaten den Kalendermodus, die Programmaktionen, die Raumzuordnungen und die Systemvariablen vergleichen. Im Qt-Installer zeigt **Speichern** vor der Übertragung die geplanten Änderungen.
* In beiden Installern die globale Grundtemperatur auf 16 °C setzen. Im Raumdialog müssen Wohlfühltemperatur und Grundtemperatur in H und HS bearbeitbar und in S gesperrt sein. In HS 21,5 °C und 14,5 °C eintragen, speichern und den Raum erneut öffnen. Beide Werte müssen erhalten bleiben. Feld 3 der Raumvariable muss `21.5/14.5` enthalten. Nach dem Zurücksetzen der Grundtemperatur auf 16 °C und erneutem Speichern muss dort nur noch `21.5` stehen.
* Den Auslieferungsordner auf einem Rechner ohne Entwicklungsumgebung prüfen. Für die statische Qt-Variante die EXE zusammen mit den externen Skripten bereitstellen. Ohne die Pflichtskripte muss der Installer beim Start die fehlenden Dateien melden.
* Die Kommunikation und die Testfunktion des Raumdialogs anschließend an einer Test-CCU prüfen. Die Simulation führt diese Geräteabfragen nicht aus.
