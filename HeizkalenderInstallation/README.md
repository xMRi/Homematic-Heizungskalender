# Heizkalender-Installer mit MFC bauen

Für die Nutzung des fertigen Windows-Installers benötigen Sie kein Visual Studio. Das [Anwenderhandbuch](../docs/heizkalender-installation/readme.md#systemvoraussetzungen) beschreibt die Systemvoraussetzungen und die Qt-Alternative für Windows und Linux.

Im **Visual Studio Installer** bei **Visual Studio 2026 → Ändern** die Arbeitsauslastung **Desktopentwicklung mit C++** (`Microsoft.VisualStudio.Workload.NativeDesktop`) auswählen. Unter **Einzelne Komponenten** die folgenden Einträge prüfen und die Änderungen installieren. Die IDs entsprechen der hier verwendeten Installation.

| Komponente | ID im Visual Studio Installer |
| --- | --- |
| MSVC-Buildtools für x64/x86 (v145, neueste Version) | `Microsoft.VisualStudio.Component.VC.Tools.x86.x64` |
| Windows 11 SDK (10.0.26100.0) | `Microsoft.VisualStudio.Component.Windows11SDK.26100` |
| C++-MFC für die neuesten v145-Buildtools (x86 und x64) | `Microsoft.VisualStudio.Component.VC.ATLMFC` |

Für das MFC-Projekt reichen diese Komponenten mit den automatisch ausgewählten Abhängigkeiten aus.

1. [HeizkalenderInstallation.slnx](HeizkalenderInstallation.slnx) öffnen. Die Projektdatei ist [HeizkalenderInstallation.vcxproj](HeizkalenderInstallation.vcxproj).
2. **Release | x64** auswählen und mit **Strg+Umschalt+B** bauen.
3. Mit **F5** starten. Für einen Test ohne CCU unter **Projekteigenschaften → Debuggen → Befehlsargumente** den Parameter `-simulation` eintragen.

Alternativ in der Developer PowerShell in diesem Verzeichnis ausführen

```powershell
msbuild .\HeizkalenderInstallation.slnx /p:Configuration=Release /p:Platform=x64
.\Bin\x64\Release\HeizkalenderInstallation.exe -simulation
```

Das Projekt bindet MFC statisch und kopiert die HSC-Dateien aus `..\Skripte` nach `Bin\x64\Release`. Bei der Weitergabe gehören diese Dateien zur EXE. Ein anderes Verzeichnis lässt sich mit `"-skripte:C:\Mein Ordner\Skripte"` angeben.

## Gemeinsames Paket erstellen

Für den MFC-Build allein genügt die Projektmappe. Für das Tagespaket aus diesem Verzeichnis `..\Build-Heizkalender.bat` aufrufen. Die Batchdatei liegt im Stammverzeichnis des Repositorys. Sie baut Add-on, MFC und Qt, aktualisiert `Skripte` und ersetzt das ZIP des aktuellen Tages.

Die [Übersicht der Build-Skripte](../docs/build-release.md#build-skripte) erklärt die Voraussetzungen und den manuellen Ressourcenabgleich von MFC nach Qt.
