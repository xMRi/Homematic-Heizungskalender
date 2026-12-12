# Heizkalender-Installation für Entwickler

Im Repository liegen zwei Windows-Installer. Das Original verwendet MFC, die zweite Implementierung Qt 6. Beide lesen die Heizkalender-Skripte aus demselben Bestand. Das [Anwenderhandbuch](readme.md) beschreibt die Einrichtung der CCU.

## Projekt auswählen

In Visual Studio 2026 die gewünschte Projektmappe direkt im Quellverzeichnis öffnen. Neben jeder Projektmappe liegen die gleichnamige C++-Projektdatei mit der Endung `.vcxproj` und eine `README.md` mit Build-Anleitung.

| Variante | Projektmappe | Konfiguration |
| --- | --- | --- |
| MFC | `HeizkalenderInstallation\HeizkalenderInstallation.slnx` | Release, x64 |
| Qt mit DLLs | `HeizkalenderInstallationQT\HeizkalenderInstallationQT.slnx` | Release, x64 |
| Qt als einzelne EXE | dieselbe Qt-Projektmappe | ReleaseStatic, x64 |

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

Die Visual-Studio-Komponente **vcpkg** installieren. Bei einer eigenständigen Installation `VCPKG_ROOT` auf das Verzeichnis mit `scripts\buildsystems\vcpkg.cmake` setzen. Das Preset `vs-static` verwendet die in `vcpkg.json` festgelegten Abhängigkeiten für `x64-windows-static`. Der erste Build braucht Internetzugang und kann mehrere Stunden dauern.

```powershell
msbuild .\HeizkalenderInstallationQT\HeizkalenderInstallationQT.slnx /p:Configuration=ReleaseStatic /p:Platform=x64
.\HeizkalenderInstallationQT\out\vs-static\Release\HeizkalenderInstallationQT.exe -simulation
```

Die EXE enthält die Skripte als Qt-Ressourcen unter `:/scripts`. Nach Änderungen an diesen Dateien die EXE neu bauen. Die Bibliotheken liegen unter `%TEMP%\HeizkalenderQtDependencies`. Wird dieser Ordner geleert, muss vcpkg die Abhängigkeiten erneut bereitstellen.

## Quellcode und Ressourcen

| Aufgabe | MFC | Qt |
| --- | --- | --- |
| Start, Argumente und Verbindung | `HeizkalenderInstallation.cpp`, `PropertySheet.cpp` | `main.cpp`, `ConnectionProfiles.cpp` |
| Seiten und Dialoge | `PropertySheet.cpp`, `RaumDlg.cpp`, `SysVarDlg.cpp` | `InstallationDialog.cpp`, `RoomDialog.cpp` |
| Daten und geplante Änderungen | `Data.cpp`, `HeizkalenderInstallation.cpp` | `InstallationPlan.cpp` |
| Kommunikation mit CCU und Kalenderdiensten | `ScriptEngine.cpp`, `WGetEngine.cpp` | `ScriptEngine.cpp`, `WGetEngine.cpp` |

Beide Projekte verwenden das Symbol, das Logo, die Vorgaben für Systemvariablen und die Programmvorlagen aus `HeizkalenderInstallation\res`. Die Qt-internen ReGa-Abfragen liegen als HSC-Dateien im Qt-Projekt. Die auf der CCU zu installierenden Programme liegen unter `Skripte`.

## Version und Skriptstand pflegen

1. In `HeizkalenderInstallation\HeizkalenderInstallation.rc` die numerischen Felder `FILEVERSION` und `PRODUCTVERSION` sowie die Texte `FileVersion` und `ProductVersion` gemeinsam aktualisieren. CMake liest `FILEVERSION` für die Qt-Anwendung und deren Windows-Ressource `app.rc`.
2. Im Kopf geänderter Heizkalender-Skripte den Eintrag `Stand: TT.MM.JJJJ` aktualisieren. Der Softwarestand auf der Startseite ist das jüngste Datum der fünf Varianten von Skript 1, der Skripte 2 und 3, des Open-Meteo-Skripts, der Heizkurvenkontrolle und der Systemprotokollsicherung. Dateizeitstempel spielen dabei keine Rolle.
3. Beide Varianten bauen. Unter **Eigenschaften → Details** der EXE die vierteilige Dateiversion prüfen. Auf **Verbinden** erscheinen die ersten drei Teile und das Skriptdatum. Bei fehlenden oder ungültigen Pflichtdateien meldet der Qt-Installer den Pfad und die betroffenen Dateien und beendet den Start. Er prüft die erste Zeile, das Datum und außer bei der Systemprotokollsicherung die Deklaration `string vrp="";`.

## Update-Schutz der Qt-Version prüfen

Für diese Tests eine lokale Simulation mit einem eigenen Testpräfix verwenden. Vorhandene Simulationsdaten bleiben beim Schließen ohne Speichern unverändert.

1. Einen leeren Testordner mit `"-skripte:C:\Test\Leer"` angeben. Der Installer muss die zehn fehlenden Skripte melden, auch wenn neben der EXE oder in der EXE ein vollständiger Satz vorhanden ist.
2. Mit dem vollständigen Paket und `-simulation` eine Testinstallation anlegen. Den Kalendermodus auswählen und **Speichern** aufrufen. Bei ausstehenden Änderungen führt der Installer zur jeweils noch ungeprüften Seite. Am Ende muss die Bestätigung nur die lokale Simulation betreffen.
3. Die Skripte in einen eigenen Testordner kopieren. In der dortigen Variante von Skript 1 das Datum hinter `Stand:` zurücksetzen. Die gespeicherte Simulation mit diesem Skriptordner neu laden. Unter **Programme** müssen alle Programmupdates gesperrt sein, auch wenn ein anderes Paket-Skript neuer ist.
4. Nur in der Simulation **Programmupdate erzwingen** aktivieren. Vor dem Speichern muss der Installer die betroffenen Programme nennen. **Nein** wählen und beim Schließen prüfen, dass das Verwerfen der Änderungen eine eigene Bestätigung erfordert.

## Test vor der Weitergabe

* Mit `-simulation` starten. Ein externes Verzeichnis lässt sich bei beiden Installern mit `"-skripte:C:\Mein Ordner\Skripte"` angeben.
* Mit identischen Testdaten den Kalendermodus, die Programmaktionen, die Raumzuordnungen und die Systemvariablen vergleichen. Im Qt-Installer zeigt **Speichern** vor der Übertragung die geplanten Änderungen.
* Den Auslieferungsordner auf einem Rechner ohne Entwicklungsumgebung prüfen. Für die statische Qt-Variante nur die EXE in einen leeren Ordner kopieren und den eingebetteten Skriptstand kontrollieren.
* Die Kommunikation und die Testfunktion des Raumdialogs anschließend an einer Test-CCU prüfen. Die Simulation führt diese Geräteabfragen nicht aus.
