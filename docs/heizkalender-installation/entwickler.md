# Heizkalender-Installation für Entwickler

Im Repository liegen zwei Windows-Installer. Das Original verwendet MFC, die zweite Implementierung Qt 6. Beide lesen die Heizkalender-Skripte aus demselben Bestand. Das [Anwenderhandbuch](readme.md) beschreibt die Einrichtung der CCU.

## Projekt auswählen

In Visual Studio 2026 die gewünschte Projektmappe direkt im Quellverzeichnis öffnen. Neben jeder Projektmappe liegen die gleichnamige C++-Projektdatei mit der Endung `.vcxproj` und eine `README.md` mit Build-Anleitung.

| Variante | Projektmappe | Konfiguration |
| --- | --- | --- |
| MFC | `HeizkalenderInstallation\HeizkalenderInstallation.slnx` | Release, x64 |
| Qt mit DLLs | `HeizkalenderInstallationQT\HeizkalenderInstallationQT.slnx` | Release, x64 |
| Qt mit statischen Bibliotheken | dieselbe Qt-Projektmappe | ReleaseStatic, x64 |
| Qt mit statischen Debug-Bibliotheken | dieselbe Qt-Projektmappe | DebugStatic, x64 |

Für alle Varianten die Arbeitsauslastung **Desktopentwicklung mit C++** mit MSVC v145 und Windows SDK installieren. Die Konfiguration in der Symbolleiste auswählen und mit **Strg+Umschalt+B** bauen. Mit **F5** startet der Debugger. Für einen Test ohne CCU vorher unter **Projekteigenschaften → Debuggen → Befehlsargumente** den Parameter `-simulation` setzen.

Die folgenden Befehle sind für die **Developer PowerShell für Visual Studio 2026** im Stammverzeichnis des Repositorys bestimmt.

## MFC bauen

Die MFC-Komponente für MSVC v145 in Visual Studio installieren. Das Projekt bindet MFC statisch. Nach dem Build kopiert MSBuild die HSC-Dateien aus `Skripte` zur EXE.

```powershell
msbuild .\HeizkalenderInstallation\HeizkalenderInstallation.slnx /p:Configuration=Release /p:Platform=x64
.\HeizkalenderInstallation\Bin\x64\Release\HeizkalenderInstallation.exe -simulation
```

Für die Weitergabe die EXE und die HSC-Dateien aus `Bin\x64\Release` zusammen verpacken. Eigene Skripte in einem separaten Verzeichnis pflegen, da der Build gleichnamige Dateien im Ausgabeordner aktualisiert.

## Qt bauen

Die **C++-CMake-Tools für Windows** installieren. Das Visual-Studio-Projekt startet über `VisualStudio.cmd` die CMake-Konfiguration und den Build. Die Quelldateien und Ressourcen für den Compiler stehen in `CMakeLists.txt`. Neue Dateien dort und für die Anzeige im Projektmappen-Explorer in der festen `.vcxproj` ergänzen. CMake erzeugt die Dateien unter `out` bei Bedarf neu.

### Mit Qt-DLLs

Qt ab 6.5 für MSVC x64 mit Widgets, Network und `windeployqt.exe` installieren. `QTDIR` muss auf das Verzeichnis mit `bin`, `include` und `lib` zeigen. Den Beispielpfad an die eigene Installation anpassen. Eine bereits geöffnete IDE übernimmt nachträglich gesetzte Umgebungsvariablen erst beim Neustart aus der entsprechenden Umgebung.

```powershell
$env:QTDIR = 'C:\Qt\6.10.0\msvc2022_64'
msbuild .\HeizkalenderInstallationQT\HeizkalenderInstallationQT.slnx /p:Configuration=Release /p:Platform=x64
.\HeizkalenderInstallationQT\out\windows-qt\Release\HeizkalenderInstallationQT.exe -simulation
```

Beim Linken kopiert CMake die HSC-Dateien neben die EXE. `windeployqt` ergänzt die Qt-Bibliotheken und Plug-ins. Zur Weitergabe die Verzeichnisstruktur einschließlich `platforms` und `tls` beibehalten. Nach reinen Skriptänderungen die Projektmappe neu erstellen oder das Skriptverzeichnis auf der Seite **Verbinden** wählen.

### Mit statischem Qt

Die Visual-Studio-Komponente **vcpkg** installieren. Bei einer eigenständigen Installation `VCPKG_ROOT` auf das Verzeichnis mit `scripts\buildsystems\vcpkg.cmake` setzen. Einmalig die Abhängigkeiten für `x64-windows-static` vorbereiten. Ohne Transferpaket und Binärcache benötigt dieser Schritt Internetzugang und kann mehrere Stunden dauern.

```powershell
.\HeizkalenderInstallationQT\SetupQt.cmd
```

Auf einem zweiten Windows-x64-Rechner lassen sich die kompilierten Pakete übernehmen. Dazu auf dem ersten Rechner einen neuen Ordner auf einem Datenträger angeben. Auf dem zweiten Rechner dieselben Visual-Studio-Komponenten installieren und denselben Stand der `vcpkg.json` verwenden. Den Import vor dem ersten lokalen Setup ausführen.

```powershell
# Erster Rechner
.\HeizkalenderInstallationQT\SetupQt.cmd --export "E:\QtTransfer"
# Zweiter Rechner
.\HeizkalenderInstallationQT\SetupQt.cmd --from "E:\QtTransfer"
```

Nach der Einrichtung die Anwendung über die Projektmappe oder per MSBuild bauen.

```powershell
msbuild .\HeizkalenderInstallationQT\HeizkalenderInstallationQT.slnx /p:Configuration=ReleaseStatic /p:Platform=x64
.\HeizkalenderInstallationQT\out\vs-static\Release\HeizkalenderInstallationQT.exe -simulation
```

Zum Debuggen **DebugStatic | x64** auswählen oder MSBuild mit `/p:Configuration=DebugStatic` aufrufen. Das Projekt verwendet die statische Debug-Laufzeit `/MTd` und legt die EXE unter `out\vs-static\Debug` ab. Der direkte CMake-Build verwendet nach `cmake --preset vs-static` den Befehl `cmake --build --preset vs-static-debug` im Qt-Projektordner.

Beide Konfigurationen verwenden die Bibliotheken aus `%LOCALAPPDATA%\Heizkalender\QtDependencies`. Ein normaler VS-Build installiert keine Pakete. Bei geänderter `vcpkg.json` fordert CMake zu `.\HeizkalenderInstallationQT\SetupQt.cmd --update` auf. Dieser explizite Schritt kann Pakete neu kompilieren.

Auch bei statischem Qt bleiben die CCU-Skripte extern. Nach dem Linken kopiert CMake vorhandene HSC-Dateien aus `Skripte` neben die EXE. Für ein Skriptupdate reicht es, die Dateien im verwendeten Skriptverzeichnis auszutauschen. Die eingebetteten `Create_*.hsc`-Vorlagen enthalten die Logik zur Programmerstellung und Platzhalter für die externen Skripte.

## Build-Skripte

Für den täglichen Build reicht **F7** in der festen Projektmappe. Die folgenden PowerShell-Beispiele starten im Stammverzeichnis des Repositorys.

| Skript | Wann verwenden? |
| --- | --- |
| `HeizkalenderInstallationQT\SetupQt.cmd` | Statische Qt-Bibliotheken einmalig einrichten oder mit `--export` und `--from` auf einen anderen Rechner übertragen. `--cache-only` bricht bei fehlenden Binärpaketen ab. `--update` kann Bibliotheken neu bauen. |
| `HeizkalenderInstallationQT\VisualStudio.cmd` | Die Qt-Projektdatei ruft dieses Skript automatisch auf. Es steuert CMake und kann auch direkt eine Konfiguration bauen. |
| `HeizkalenderInstallationQT\SyncResources.ps1` | Bei Bedarf Ressourcen von MFC nach Qt übernehmen. Vorab mit `-WhatIf` prüfen, welche lokalen Kopien ersetzt würden. |
| `..\Build-Heizkalender.bat` | Den Qt-Installer nach `Skripte` kopieren oder das vollständige Tagespaket erstellen. Diese lokale Datei liegt außerhalb des Repositorys und fehlt nach einem reinen Git-Clone. |

### Qt direkt bauen

```powershell
.\HeizkalenderInstallationQT\VisualStudio.cmd DebugStatic
.\HeizkalenderInstallationQT\VisualStudio.cmd ReleaseStatic
```

Jede Zeile baut eine Variante ohne Öffnen der IDE. Für Qt mit DLLs stattdessen `Debug` oder `Release` angeben. Mit angehängtem `--clean` nur die Build-Ausgaben der Konfiguration bereinigen, mit `--rebuild` bereinigen und neu bauen. Die eingerichteten Qt-Bibliotheken bleiben erhalten.

Ohne Konfigurationsnamen erzeugt und öffnet das Skript die Projektmappe für Qt mit DLLs. `--static` wählt die rein statische Projektmappe. In beiden Fällen unterdrückt `--configure-only` das Öffnen der IDE.

### Lokales Tagespaket

Die Batchdatei erwartet Visual Studio 2026 Community unter dem Standardpfad und für Qt die bereits eingerichteten statischen Bibliotheken. Für das vollständige Paket müssen außerdem Git Bash und 7-Zip installiert sein. Einen der beiden Aufrufe wählen.

```powershell
# Nur Qt ReleaseStatic x64 bauen und Skripte\HeizkalenderInstallationQT.exe ersetzen
..\Build-Heizkalender.bat --qt-only

# Add-on, MFC, Qt und ZIP erstellen
..\Build-Heizkalender.bat
```

Der vollständige Lauf ruft `Addon\build.sh` über Git Bash auf und verschiebt das erzeugte tar.gz-Archiv nach `Skripte`. Anschließend baut er MFC in Debug und Release sowie Qt in ReleaseStatic, jeweils für x64. Er kopiert beide Release-EXE-Dateien nach `Skripte` und packt die sichtbaren Dateien direkt in diesem Ordner ohne Unterverzeichnisse. Auf Branches ohne Qt-Projekt überspringt er Qt und schließt eine eventuell vorhandene Qt-EXE aus.

**Achtung:** Eine vorhandene `Heizkalender-MRi-JJJJ-MM-TT.zip` im übergeordneten Verzeichnis wird vor dem Packen gelöscht. Der Aufruf mit `--qt-only` lässt das ZIP unverändert.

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

Die Tests öffnen kurz Qt-Dialoge und bedienen sie automatisch. Das Testprogramm ersetzt die CCU-Kommunikation des Raumdialogs durch lokale Antworten. Es prüft die Grenzen und Schrittweiten der Spinbuttons, die Heizkurve, die Seitenfreigabe, manuelle Ressourcen und die getrennte Behandlung von Kanalfehlern. Unter Linux läuft CTest mit der Qt-Plattform `offscreen`.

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
* Den Auslieferungsordner auf einem Rechner ohne Entwicklungsumgebung prüfen. Für die statische Qt-Variante die EXE zusammen mit den externen Skripten bereitstellen. Ohne die Pflichtskripte muss der Installer beim Start die fehlenden Dateien melden.
* Die Kommunikation und die Testfunktion des Raumdialogs anschließend an einer Test-CCU prüfen. Die Simulation führt diese Geräteabfragen nicht aus.
