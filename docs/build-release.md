# Build und Release

Für einen lokalen Test genügt der Build des gewünschten Installers. GitHub Actions baut alle Varianten und prüft die Release-Pakete. Die [Entwicklerhinweise der Installer](heizkalender-installation/entwickler.md) beschreiben den Quellcode und die Tests mit und ohne CCU.

## Was startet welchen Build?

| Ereignis | Installer bauen und Pakete prüfen | Release-Entwurf |
| --- | --- | --- |
| Push oder Pull Request mit Änderungen am Installer, Add-on, Workflow oder an HSC-Dateien | Vollständiger Build | Nein |
| Nur Release-Skript oder dessen Test geändert, gegebenenfalls zusammen mit Dokumentation | Paketierung und Release-Text mit Testdateien prüfen | Nein |
| Manueller Start über **Actions → Heizkalender-Installer → Run workflow** | Ja, auch ohne Dateiänderung | Nein |
| Push eines Datums-Tags wie `v2026-12-14` | Ja, unabhängig von den geänderten Dateien | Nach erfolgreicher Prüfung |

Der [Installer-Workflow](https://github.com/xMRi/HomeMatic-Heizungskalender/actions/workflows/installer.yml) berücksichtigt bei Branches und Pull Requests diese Pfade.

- `HeizkalenderInstallation/**` und `HeizkalenderInstallationQT/**` einschließlich der jeweiligen README
- `Skripte/*.hsc` direkt im Skriptverzeichnis
- `Addon/build.sh` und `Addon/src/**`
- `.github/workflows/installer.yml`
- `.github/scripts/release.py` und `.github/scripts/test_release.py`

Für den kurzen Test baut GitHub das echte Add-on und verwendet Platzhalter für die Windows-Programme und das Linux-AppImage. Die Testpakete werden weder hochgeladen noch veröffentlicht. Bei einem aktualisierten Pull Request genügt der Vergleich mit dem vorherigen Stand, wenn dessen Prüfung erfolgreich war. Andernfalls zählt der gesamte Pull Request. Bei einem neuen Branch ohne Vergleichsstand läuft der vollständige Build.

Änderungen allein an `docs/`, `mkdocs.yml` oder `CHANGELOG.md` lösen auf einem Branch keinen Installer-Build aus. Der separate Workflow **GitHub Pages** erstellt und veröffentlicht die Dokumentation bei jedem Push auf `main`.

Ein neuer Lauf für denselben Git-Verweis bricht einen noch laufenden Installer-Build ab. Der manuelle Start steht zur Verfügung, sobald der Workflow im Standardbranch liegt.

## Windows-Projekt auswählen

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

Qt-Werkzeuge und Installer verwenden gemeinsam `x64-windows-static`. Der Ordner `QtStaticTools` ist unabhängig von der bisherigen Installation in `QtDependencies`. Ältere Transferpakete mit getrennten Werkzeugen sind dafür ungeeignet.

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

Beide Konfigurationen verwenden die Bibliotheken aus `%LOCALAPPDATA%\Heizkalender\QtStaticTools`. Ein normaler VS-Build installiert keine Pakete. Bei geänderter `vcpkg.json` fordert CMake zu `.\HeizkalenderInstallationQT\SetupQt.cmd --update` auf. Dieser explizite Schritt kann Pakete neu kompilieren.

Auch bei statischem Qt bleiben die CCU-Skripte extern. Nach dem Linken kopiert CMake vorhandene HSC-Dateien aus `Skripte` neben die EXE. Für ein Skriptupdate reicht es, die Dateien im verwendeten Skriptverzeichnis auszutauschen. Die eingebetteten `Create_*.hsc`-Vorlagen enthalten die Logik zur Programmerstellung und Platzhalter für die externen Skripte.

## Build-Skripte

Für den täglichen Build reicht **F7** in der festen Projektmappe. Die folgenden PowerShell-Beispiele starten im Stammverzeichnis des Repositorys.

| Skript | Wann verwenden? |
| --- | --- |
| `HeizkalenderInstallationQT\SetupQt.cmd` | Statische Qt-Bibliotheken einmalig einrichten oder mit `--export` und `--from` auf einen anderen Rechner übertragen. `--cache-only` bricht bei fehlenden Binärpaketen ab. `--update` kann Bibliotheken neu bauen. |
| `HeizkalenderInstallationQT\VisualStudio.cmd` | Die Qt-Projektdatei ruft dieses Skript automatisch auf. Es steuert CMake und kann auch direkt eine Konfiguration bauen. |
| `HeizkalenderInstallationQT\SyncResources.ps1` | Bei Bedarf Ressourcen von MFC nach Qt übernehmen. Vorab mit `-WhatIf` prüfen, welche lokalen Kopien ersetzt würden. |
| `.\Build-Heizkalender.bat` | Qt bauen, das vollständige Tagespaket erstellen oder vorhandene Dateien verpacken. Die Batchdatei liegt im Stammverzeichnis des Repositorys. |

### Qt direkt bauen

```powershell
.\HeizkalenderInstallationQT\VisualStudio.cmd DebugStatic
.\HeizkalenderInstallationQT\VisualStudio.cmd ReleaseStatic
```

Jede Zeile baut eine Variante ohne Öffnen der IDE. Für Qt mit DLLs stattdessen `Debug` oder `Release` angeben. Mit angehängtem `--clean` nur die Build-Ausgaben der Konfiguration bereinigen, mit `--rebuild` bereinigen und neu bauen. Die eingerichteten Qt-Bibliotheken bleiben erhalten.

Ohne Konfigurationsnamen erzeugt und öffnet das Skript die Projektmappe für Qt mit DLLs. `--static` wählt die rein statische Projektmappe. In beiden Fällen unterdrückt `--configure-only` das Öffnen der IDE.

### Lokales Tagespaket

Für den Build erwartet die Batchdatei Visual Studio 2026 Community unter dem Standardpfad und für Qt die bereits eingerichteten statischen Bibliotheken. Für das vollständige Paket müssen außerdem Git Bash und 7-Zip installiert sein. Zum reinen Verpacken genügt 7-Zip. Einen der folgenden Aufrufe wählen.

```powershell
# Nur Qt ReleaseStatic x64 bauen und Skripte\HeizkalenderInstallationQT.exe ersetzen
.\Build-Heizkalender.bat --qt-only

# Vorhandene Dateien aus Skripte ohne Build verpacken
.\Build-Heizkalender.bat --package-only

# Add-on, MFC, Qt und ZIP erstellen
.\Build-Heizkalender.bat
```

Mit `--package-only` landen alle sichtbaren Dateien direkt aus `Skripte` im Tages-ZIP, einschließlich vorhandener EXE-Dateien und Add-on-Archive. Unterordner und Systemdateien bleiben außen vor. Die Batchdatei baut und kopiert nichts und prüft weder Vollständigkeit noch Versionsstände. Vor dem Packen den Ordnerinhalt prüfen.

Der vollständige Lauf ruft `Addon\build.sh` über Git Bash auf und verschiebt das erzeugte tar.gz-Archiv nach `Skripte`. Anschließend baut er MFC in Debug und Release sowie Qt in ReleaseStatic, jeweils für x64. Er kopiert beide Release-EXE-Dateien nach `Skripte` und packt die sichtbaren Dateien direkt in diesem Ordner ohne Unterverzeichnisse. Auf Branches ohne Qt-Projekt überspringt er Qt und schließt eine eventuell vorhandene Qt-EXE aus.

**Achtung:** Auch mit `--package-only` gilt diese Regel. Eine vorhandene `Heizkalender-MRi-JJJJ-MM-TT.zip` im übergeordneten Verzeichnis wird vor dem Packen gelöscht. Der Aufruf mit `--qt-only` lässt das ZIP unverändert.


## Linux bauen

Auf Ubuntu 24.04 x86_64 im Verzeichnis `HeizkalenderInstallationQT` die Build-Werkzeuge und Qt installieren. Unter Linux genügt Qt 6.4 mit dem passenden QtKeychain für Qt 6.

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-base-dev-tools \
    qt6-qpa-plugins qt6-wayland qt6-translations-l10n qtkeychain-qt6-dev \
    libsecret-1-0 libgl-dev libxkbcommon-dev libxcb-cursor0
./Build-Linux.sh Debug
./Build-Linux.sh Release
./out/linux/Release/HeizkalenderInstallationQT -simulation
```

Das Skript baut Anwendung und Tests und führt CTest ohne CCU aus. Die HSC-Dateien liegen neben dem Programm. Der Dateiname `HK-SystemProtokoll sichern.hsc` entspricht dem Ordner `Skripte`. Der bestehende CCU-Programmname bleibt `HK-Systemprotokoll sichern`. Für den optionalen Skriptvergleich kann man Meld installieren.

Für ein AppImage zusätzlich folgende Befehle ausführen.

```bash
sudo apt install curl file patchelf desktop-file-utils squashfs-tools perl
./Build-Linux.sh Release --appimage
```

Beim ersten Paketbau lädt das Skript linuxdeploy und das Qt-Plugin nach `out/linux/tools` und verifiziert beide SHA-256-Prüfsummen. Das Archiv `out/linux/Release/HeizkalenderInstallationQT-Linux-x86_64.tar.gz` vollständig entpacken. Das AppImage und die externen HSC-Dateien im selben Verzeichnis belassen oder beim Start `"-skripte:/Pfad/zu/Skripte"` angeben. Ohne FUSE lässt sich das AppImage mit `--appimage-extract-and-run` starten.

Qt speichert die letzten zehn Profile und die Fensterposition pro Benutzer. Unter Linux legt QtKeychain das CCU-Passwort im Schlüsselbund der Desktop-Sitzung ab, etwa GNOME Keyring oder KWallet. Im Profil steht nur der zugehörige Schlüssel. Ohne verfügbaren Schlüsselbund muss man das Passwort erneut eingeben. Die Hinweise zu Kalenderzugangsdaten in den Diagnoseprotokollen gelten auch hier.

## Add-on einzeln bauen

Im Stammverzeichnis des Repositorys unter Linux oder in Git Bash `./Addon/build.sh` ausführen. Das Archiv `Addon/build/heizkalender-addon-<Version>.tar.gz` verwendet die Version aus `Addon/src/VERSION`. Weitere Hinweise enthält die [Entwicklerseite des Add-ons](addon/entwickler.md).

## Ergebnisse in GitHub Actions

Unter **Actions → Heizkalender-Installer** den Lauf für den gewünschten Commit öffnen. Die Downloads stehen am Ende der Übersicht unter **Artifacts** bereit. Dafür ist kein Release erforderlich.

| Artefakt | Inhalt |
| --- | --- |
| `Heizkalender-MFC-Windows-x64` | MFC Release |
| `Heizkalender-Qt-Windows-ReleaseStatic-x64` | Statischer Qt-Installer für Windows |
| `Heizkalender-Qt-Windows-DebugStatic-x64` | Statischer Qt-Installer zum Debuggen |
| `Heizkalender-Qt-Linux-x86_64` | Release-Archiv mit AppImage und externen HSC-Dateien |
| `Release-Entwurf` | Nur beim Datums-Tag, mit den drei Release-Dateien, `title.txt` und `release.md` |

Linux Debug dient ausschließlich den Tests. Die Windows-Qt-Builds teilen sich die statischen Bibliotheken. Beim ersten Lauf oder nach Änderungen an `vcpkg.json` oder `SetupQt.cmake` kann der Aufbau des Caches deutlich länger dauern.

Linux testet die Profilverwaltung in einer eigenen D-Bus-Sitzung mit einem temporären GNOME-Schlüsselbund. Alle Qt-Jobs arbeiten ohne echte CCU und ohne persönliche Zugangsdaten.

## Release vorbereiten und veröffentlichen

Vor der Freigabe die [Versionsangaben und den Skriptstand](heizkalender-installation/entwickler.md#version-und-skriptstand-pflegen) prüfen und den [Test vor der Weitergabe](heizkalender-installation/entwickler.md#test-vor-der-weitergabe) durchführen.

Die Änderungen in `CHANGELOG.md` unter neuen Datumsüberschriften eintragen. Hinter dem neuesten Datum den gewünschten Release-Titel ergänzen und direkt darunter einen Absatz als Zusammenfassung schreiben. Ein Beispiel steht beim Eintrag vom 14. Dezember 2026. Das Release verwendet alle neuen Abschnitte bis zur ersten Datumsüberschrift, die schon beim vorherigen Datums-Tag enthalten war. Die Position der Überschrift `[Veröffentlicht]` spielt dabei keine Rolle.

Optional kann für einen einzelnen Stand eine Datei wie `.github/releases/v2026-12-14.md` den Titel und den Beschreibungstext vorgeben. Die erste Zeile enthält die Markdown-Überschrift, der erste Absatz die Zusammenfassung und der Rest die Hinweise für Anwender. Der Changelog bleibt verlinkt. Beginnt der Titel mit `Pre-Release:`, markiert GitHub den Entwurf als Vorabversion. Die Veröffentlichung erfolgt immer manuell.

**Nur der Push eines Tags im Format `vJJJJ-MM-TT` löst den Entwurf aus.** Das Datum muss gültig sein. Das Löschen eines Tags und ein manueller Lauf auf einem Tag erzeugen keinen Entwurf.

GitHub baut und testet den markierten Stand erneut. Nach erfolgreicher Prüfung legt der Workflow unter **Releases** einen Entwurf mit Zusammenfassung, Changelog, Update-Hinweisen und drei Anhängen an.

- `Heizkalender-MRi-2026-12-14.zip` enthält MFC Release und Qt ReleaseStatic für Windows x64.
- `Heizkalender-MRi-Linux-2026-12-14.tar.gz` enthält das ausführbare AppImage für Linux x86_64.
- `heizkalender-addon-<Version>.tar.gz` lässt sich einzeln herunterladen. Die Version stammt aus `Addon/src/VERSION`. Der Paketbau prüft Dateien, SHA-256-Prüfsummen und Ausführungsrechte sowie die Übereinstimmung mit den beiden eingebetteten Kopien.

Beide Pakete enthalten die HSC-Dateien, die Liesmich-Datei, die Lizenz und das frisch gebaute Add-on. Die mitgelieferten EXE-Dateien und alten Add-on-Archive aus `Skripte` werden nicht verwendet. Ein vorhandener Entwurf oder Release zum selben Tag bleibt unverändert. Bei einem leeren Changelog bricht der Tag-Lauf ab.

Den Entwurf prüfen und erst dann **Publish release** wählen. Branch-Builds, Pull Requests und manuell gestartete Builds prüfen die Pakete ohne einen Entwurf zu erzeugen.
