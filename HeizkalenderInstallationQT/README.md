# HeizkalenderInstallationQT mit Visual Studio bauen

## Voraussetzungen

Im **Visual Studio Installer** bei **Visual Studio 2026 → Ändern** die Arbeitsauslastung **Desktopentwicklung mit C++** (`Microsoft.VisualStudio.Workload.NativeDesktop`) auswählen. Unter **Einzelne Komponenten** die folgenden Einträge prüfen und die Änderungen installieren. Die IDs entsprechen der hier verwendeten Installation.

| Komponente | ID im Visual Studio Installer |
| --- | --- |
| MSVC-Buildtools für x64/x86 (v145, neueste Version) | `Microsoft.VisualStudio.Component.VC.Tools.x86.x64` |
| Windows 11 SDK (10.0.26100.0) | `Microsoft.VisualStudio.Component.Windows11SDK.26100` |
| C++-CMake-Tools für Windows | `Microsoft.VisualStudio.Component.VC.CMake.Project` |
| vcpkg-Paket-Manager (für ReleaseStatic) | `Microsoft.VisualStudio.Component.Vcpkg` |

Für **ReleaseStatic** baut vcpkg Qt aus den Quellen. Für **Release** und **Debug** zusätzlich über den Qt-Installer ein Qt-SDK ab 6.5 für **MSVC 64-Bit** mit Qt Widgets, Qt Network und `windeployqt.exe` installieren. `QTDIR` vor dem Öffnen von Visual Studio setzen. MFC und die Erweiterung Qt VS Tools sind für dieses Projekt entbehrlich.

## Projekt direkt öffnen

[HeizkalenderInstallationQT.slnx](HeizkalenderInstallationQT.slnx) und [HeizkalenderInstallationQT.vcxproj](HeizkalenderInstallationQT.vcxproj) liegen direkt in diesem Verzeichnis. Die Projektmappe in Visual Studio 2026 öffnen, **x64** auswählen und mit **Strg+Umschalt+B** bauen. **F5** startet die Anwendung. Für den Test ohne CCU unter **Projekteigenschaften → Debuggen → Befehlsargumente** den Parameter `-simulation` eintragen.

| Konfiguration | Voraussetzung | Ausgabe |
| --- | --- | --- |
| Release | Qt für MSVC x64 mit `QTDIR` wie unten beschrieben | `out\windows-qt\Release` |
| Debug | Dasselbe SDK einschließlich Debug-Bibliotheken | `out\windows-qt\Debug` |
| ReleaseStatic | vcpkg und CMake-Tools, Qt wird gebaut | `out\vs-static\Release` |

Die Projektdatei ruft [VisualStudio.cmd](VisualStudio.cmd) und CMake auf. Die folgenden Befehle in der Developer PowerShell bauen jeweils eine Variante.

```powershell
msbuild .\HeizkalenderInstallationQT.slnx /p:Configuration=Release /p:Platform=x64
msbuild .\HeizkalenderInstallationQT.slnx /p:Configuration=ReleaseStatic /p:Platform=x64
```

Die [Entwicklerdokumentation](../docs/heizkalender-installation/entwickler.md) erläutert die gemeinsamen Ressourcen und die Versionspflege. Die folgenden Abschnitte zeigen zusätzlich, wie sich die von CMake erzeugten Projektmappen öffnen lassen.

## Einzelne EXE mit statischem Qt

Visual Studio 2026 mit **Desktopentwicklung mit C++**, Windows SDK, CMake-Tools und vcpkg installieren. Bei einer separaten vcpkg-Installation die Umgebungsvariable `VCPKG_ROOT` auf deren Stammverzeichnis setzen.

Im Projektordner in PowerShell ausführen

```powershell
.\VisualStudio.cmd --static
```

In der geöffneten Projektmappe **Release | x64** mit **F7** bauen. Beim ersten Build lädt vcpkg die Abhängigkeiten aus `vcpkg.json` und baut Qt für `x64-windows-static`. Das kann mehrere Stunden dauern. Der Fortschritt erscheint im Ausgabefenster von Visual Studio. Weitere Builds verwenden die bereits gebauten Bibliotheken. Die Projektmappe lässt sich später direkt unter `out\vs-static\HeizkalenderInstallationQT.slnx` öffnen.

Die Anwendung liegt unter `out\vs-static\Release\HeizkalenderInstallationQT.exe`. Die statische Variante bindet die Skripte aus `..\Skripte` als Qt-Ressourcen ein. Unter **Verbinden** steht dafür `:/scripts`. Mit `-skripte:<Pfad>` oder über **Ordner wählen** lässt sich ein externer Ordner verwenden. Änderungen an eingebetteten Skripten erfordern einen erneuten Build.

Für den Build ohne Öffnen der IDE in der Developer PowerShell

```powershell
.\VisualStudio.cmd --static --configure-only
cmake --build out/vs-static --config Release --target HeizkalenderInstallationQT
```

## Variante mit Qt-DLLs

1. Visual Studio 2026 mit **Desktopentwicklung mit C++**, Windows SDK und CMake-Tools installieren. Qt 6.5 oder neuer für MSVC x64 mit Widgets und Network verwenden.
2. `QTDIR` auf das Qt-SDK setzen, z. B. `C:\Qt\6.10.0\msvc2022_64`. Der Ordner enthält `lib\cmake\Qt6\Qt6Config.cmake` und `bin\windeployqt.exe`. Ohne gesetztes `QTDIR` nutzt das Startskript das lokale SDK unter `%USERPROFILE%\AppData\Local\Temp\HeizkalenderQtSdk`.
3. [VisualStudio.cmd](VisualStudio.cmd) doppelklicken. CMake erzeugt die Projektmappe und die C++-Projektdatei unter `out\windows-qt` und öffnet die Projektmappe. Bei späteren Starts kann man direkt `HeizkalenderInstallationQT.slnx` öffnen. Die Projektdateien werden lokal generiert. Änderungen an den Build-Einstellungen gehören in [CMakeLists.txt](CMakeLists.txt).
4. **Release | x64** auswählen, mit **Strg+Umschalt+B** bauen und mit **F5** starten. Beim Linken werden die HSC-Dateien aus `..\Skripte` und die benötigten Qt-Bibliotheken neben die EXE in `out\windows-qt\Release` kopiert. Bei reinen Skriptänderungen die Projektmappe neu erstellen oder das Skriptverzeichnis explizit angeben.

Alternativ in der Developer PowerShell im Projektordner ausführen

```powershell
.\VisualStudio.cmd --configure-only
cmake --build out/windows-qt --config Release --target HeizkalenderInstallationQT
.\out\windows-qt\Release\HeizkalenderInstallationQT.exe -simulation "-skripte:..\Skripte"
```

## Programmargumente

Die Argumente können auch unter **Projekteigenschaften → Debuggen → Befehlsargumente** eingetragen werden. Die Schalter akzeptieren `-` und `/` sowie Groß- und Kleinschreibung.

| Argument | Funktion |
|---|---|
| `-scripts:<Pfad>`, `-skripte:<Pfad>` | Externes Skriptverzeichnis. Standard sind die eingebetteten Skripte beim statischen Build und das EXE-Verzeichnis beim dynamischen Build. |
| `-simulation` | Öffnet den lokalen Simulationsbestand. Nach einer Präfixänderung „Simulation neu laden“ wählen. |
| `-force`, `-updateerzwingen` | Erzwingt Programmupdates und hat Vorrang vor `-noupdate`. |
| `-noupdate`, `-keinupdate` | Überspringt Programmupdates. |
| `-export` | Exportiert gelesene CCU-Programmskripte als HSC-Dateien in einen eigenen Unterordner im temporären Verzeichnis. Der Pfad erscheint in der Statuszeile. |

## Verbinden und speichern

Beim Start prüft der Installer alle zehn Pflichtskripte im angegebenen Verzeichnis. Ein fehlender oder ungültiger Skriptsatz beendet den Start mit einer Dateiliste. Ein expliziter Pfad hat Vorrang vor den eingebetteten Skripten und dem EXE-Verzeichnis. Beim Verbinden und vor dem Speichern erfolgt die Prüfung erneut.

Sind installierte Programme neuer, werden Programmupdates für die gesamte Installation übersprungen. Nur **Programmupdate erzwingen** bzw. `-force` hebt diese Sperre auf. Ein erzwungener Downgrade wird vor der Übertragung ausdrücklich angezeigt. Änderungen an Systemvariablen bleiben unabhängig davon möglich. Prüfen Sie die betroffenen Seiten und erstellen Sie vor der Übertragung eine aktuelle CCU-Sicherung.

Unter **Verbinden** eine gespeicherte CCU auswählen oder Host, CloudMatic, Port, Benutzer, Passwort und Präfix eingeben. Nach dem Einlesen werden die übrigen Seiten freigegeben. Der Installer merkt sich die letzten zehn erfolgreichen Verbindungen und lädt die letzte beim Start. Unter Windows übernimmt er beim ersten Start vorhandene Profile des ursprünglichen Installers. Qt speichert Passwörter mit dem Windows-Datenschutz des angemeldeten Benutzers.

Mit dem Präfix `A-` zeigt **Programme** nur Namen an, die mit `A-HK-`, `A-Tool-` oder `Tool-` beginnen. Globale `Tool-` werden bei gesetztem Präfix nur angezeigt. Ohne Präfix sind ausschließlich `HK-` und `Tool-` sichtbar.

Das Skriptverzeichnis lässt sich unter dem Präfix auswählen. Nach erfolgreicher Verbindung bleiben Pfad und Verbindungsdaten gesperrt. Mit **Verbindung trennen** oder **Simulation schließen** lassen sich die Angaben wieder bearbeiten. Bei ausstehenden Änderungen fragt das Programm vor dem Verwerfen nach.

Unter **Räume** öffnet ein Doppelklick den Raumdialog. **Test** liest je nach Modus Temperaturen und Schaltzustände von der CCU ab. In der Simulation ist der Test deaktiviert. Unter **Kalenderzuordnung** öffnet ein Doppelklick die Raumauswahl mit Kontrollkästchen.

**Speichern** zeigt die geplanten Änderungen. Erst die Bestätigung überträgt sie an die CCU oder speichert die Simulation. Beim **Abbrechen** bleiben ausstehende Änderungen erhalten, bis Sie das Verwerfen bestätigen. Die Verbindungshistorie wird bereits nach erfolgreichem Einlesen gespeichert.
