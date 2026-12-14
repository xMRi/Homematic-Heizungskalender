# HeizkalenderInstallationQT mit Visual Studio bauen

## Voraussetzungen

Im **Visual Studio Installer** bei **Visual Studio 2026 → Ändern** die Arbeitsauslastung **Desktopentwicklung mit C++** (`Microsoft.VisualStudio.Workload.NativeDesktop`) auswählen. Unter **Einzelne Komponenten** die folgenden Einträge prüfen und die Änderungen installieren. Die IDs entsprechen der hier verwendeten Installation.

| Komponente | ID im Visual Studio Installer |
| --- | --- |
| MSVC-Buildtools für x64/x86 (v145, neueste Version) | `Microsoft.VisualStudio.Component.VC.Tools.x86.x64` |
| Windows 11 SDK (10.0.26100.0) | `Microsoft.VisualStudio.Component.Windows11SDK.26100` |
| C++-CMake-Tools für Windows | `Microsoft.VisualStudio.Component.VC.CMake.Project` |
| vcpkg-Paket-Manager (für DebugStatic und ReleaseStatic) | `Microsoft.VisualStudio.Component.Vcpkg` |

Für **DebugStatic** und **ReleaseStatic** einmalig das folgende Setup ausführen. Für **Release** und **Debug** zusätzlich über den Qt-Installer ein Qt-SDK ab 6.5 für **MSVC 64-Bit** mit Qt Widgets, Qt Network und `windeployqt.exe` installieren. `QTDIR` vor dem Öffnen von Visual Studio setzen. MFC und die Erweiterung Qt VS Tools sind für dieses Projekt entbehrlich.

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

## GitHub Actions

Der Workflow [Heizkalender-Installer](../.github/workflows/installer.yml) reagiert auf Änderungen an Installerquellen, Build-Dateien und HSC-Skripten bei Push und Pull Request. Sobald der Workflow im Standardbranch liegt, lässt er sich auch über **Actions → Heizkalender-Installer → Run workflow** für einen ausgewählten Branch starten.

Unter **Artifacts** stehen nach erfolgreichen Jobs die Windows-Pakete für MFC Release x64, Qt ReleaseStatic und Qt DebugStatic sowie das Linux-Release-Archiv mit AppImage bereit. Linux Debug dient den Tests. Die Windows-Qt-Builds verwenden gemeinsam die von `SetupQt.cmd` vorbereiteten Bibliotheken. GitHub speichert sie abhängig von Manifest und Setup-Skript im Cache. Ein erster Lauf ohne Cache dauert länger.

Linux testet die Profilverwaltung in einer eigenen D-Bus-Sitzung mit einem temporären GNOME-Schlüsselbund. Alle Qt-Jobs arbeiten ohne echte CCU und ohne persönliche Zugangsdaten.

### Release als Entwurf vorbereiten

1. Die Änderungen in `CHANGELOG.md` unter neuen Datumsüberschriften eintragen. Hinter dem neuesten Datum den gewünschten Release-Titel ergänzen und direkt darunter einen Absatz als Zusammenfassung schreiben. Ein Beispiel steht beim Eintrag vom 14. Dezember 2026. Das Release verwendet alle neuen Abschnitte bis zur ersten Datumsüberschrift, die schon beim vorherigen Datums-Tag enthalten war. Die Position der Überschrift `[Veröffentlicht]` spielt dabei keine Rolle.
2. Den gewünschten Stand mit diesem Workflow committen und auf GitHub übertragen. Zum Beispiel nach dem Merge auf `main` den erfolgreichen Build prüfen.
3. Auf dem geprüften Commit einen Tag nach dem Muster `vJJJJ-MM-TT` anlegen und einzeln pushen. Für den 14. Dezember 2026 wären das folgende Befehle.

```bash
git tag -a v2026-12-14 -m "Heizkalender 2026-12-14"
git push origin v2026-12-14
```

GitHub baut und testet den markierten Stand erneut. Nach erfolgreicher Prüfung legt der Workflow unter **Releases** einen Entwurf mit Zusammenfassung, Changelog, Update-Hinweisen und drei Anhängen an.

- `Heizkalender-MRi-2026-12-14.zip` enthält MFC Release und Qt ReleaseStatic für Windows x64.
- `Heizkalender-MRi-Linux-2026-12-14.tar.gz` enthält das ausführbare AppImage für Linux x86_64.
- `heizkalender-addon-<Version>.tar.gz` lässt sich einzeln herunterladen. Die Version stammt aus `Addon/src/VERSION`. Der Paketbau prüft Dateien, SHA-256-Prüfsummen und Ausführungsrechte sowie die Übereinstimmung mit den beiden eingebetteten Kopien.

Beide Pakete enthalten die HSC-Dateien, die Liesmich-Datei, die Lizenz und das frisch gebaute Add-on. Die mitgelieferten EXE-Dateien und alten Add-on-Archive aus `Skripte` werden nicht verwendet. Ein vorhandener Entwurf oder Release zum selben Tag bleibt unverändert. Bei einem leeren Changelog bricht der Tag-Lauf ab.

Den Entwurf prüfen und erst dann **Publish release** wählen. Branch-Builds, Pull Requests und manuell gestartete Builds prüfen die Pakete ohne einen Entwurf zu erzeugen.

## Statische Qt-Bibliotheken einmalig einrichten

Im Projektordner `HeizkalenderInstallationQT` in PowerShell eine der folgenden Varianten wählen. Das [Setup-Skript](SetupQt.cmd) verwendet die CMake-Tools und vcpkg aus Visual Studio 2026. Alternativ lässt sich `VCPKG_ROOT` auf eine separate vcpkg-Installation setzen.

### Vorhandene Bibliotheken auf einen zweiten Rechner übertragen

1. Auf dem ersten Rechner einen neuen Ordner auf einem Datenträger angeben. Der Export enthält beide Qt-Konfigurationen, die Hostwerkzeuge und den vcpkg-Paketstatus. Die Build-Verzeichnisse und Quellarchive bleiben zurück.

   ```powershell
   .\SetupQt.cmd --export "E:\QtTransfer"
   ```

2. Auf dem zweiten Windows-x64-Rechner die oben genannten VS-Komponenten installieren und das Repository mit derselben `vcpkg.json` auschecken. Nur Pakete aus vertrauenswürdiger Quelle verwenden. Das Ziel `%LOCALAPPDATA%\Heizkalender\QtDependencies` darf noch nicht existieren.

   ```powershell
   .\SetupQt.cmd --from "E:\QtTransfer"
   ```

3. Die Projektmappe öffnen, **DebugStatic** oder **ReleaseStatic** wählen und mit **F7** bauen. Der Import benötigt keine Neukompilierung von Qt.

### Ersteinrichtung ohne Transferpaket

```powershell
.\SetupQt.cmd
```

vcpkg nutzt verfügbare Binärpakete und baut fehlende Abhängigkeiten aus den Quellen. Der erste Lauf kann mehrere Stunden dauern. Bei erneutem Aufruf mit unverändertem Manifest prüft das Skript nur die vorbereitete Installation.

### Wartung

- Die Installation liegt unter `%LOCALAPPDATA%\Heizkalender\QtDependencies`. Beide statischen Konfigurationen nutzen sie gemeinsam. Ein Branchwechsel oder das Bereinigen der Anwendung entfernt sie nicht.
- F7 startet keine Installation von vcpkg-Paketen. Bei geändertem Manifest stoppt die Konfiguration mit einem Hinweis auf `.\SetupQt.cmd --update`. Dieses Kommando kann Pakete neu kompilieren. Vor einem Update alle laufenden Builds beenden.
- Für eine Ersteinrichtung nur aus dem lokalen vcpkg-Binärspeicher dient `.\SetupQt.cmd --cache-only`. Ohne passenden Cache bricht es ab. Für einen anderen Rechner ist der Export zuverlässiger, da vcpkg auch die Versionen seiner Werkzeuge in die Paketkennung einbezieht.

## Projekt direkt öffnen

[HeizkalenderInstallationQT.slnx](HeizkalenderInstallationQT.slnx) und [HeizkalenderInstallationQT.vcxproj](HeizkalenderInstallationQT.vcxproj) liegen direkt in diesem Verzeichnis. Die Projektmappe in Visual Studio 2026 öffnen, **x64** auswählen und mit **Strg+Umschalt+B** bauen. **F5** startet die Anwendung. Für den Test ohne CCU unter **Projekteigenschaften → Debuggen → Befehlsargumente** den Parameter `-simulation` eintragen.

| Konfiguration | Voraussetzung | Ausgabe |
| --- | --- | --- |
| Release | Qt für MSVC x64 mit `QTDIR` wie unten beschrieben | `out\windows-qt\Release` |
| Debug | Dasselbe SDK einschließlich Debug-Bibliotheken | `out\windows-qt\Debug` |
| DebugStatic | Vorbereitetes Qt, statische Debug-Laufzeit `/MTd` | `out\vs-static\Debug` |
| ReleaseStatic | Vorbereitetes Qt, statische Laufzeit `/MT` | `out\vs-static\Release` |

Die Projektdatei ruft [VisualStudio.cmd](VisualStudio.cmd) und CMake auf. Die folgenden Befehle in der Developer PowerShell bauen jeweils eine Variante.

```powershell
msbuild .\HeizkalenderInstallationQT.slnx /p:Configuration=Release /p:Platform=x64
msbuild .\HeizkalenderInstallationQT.slnx /p:Configuration=DebugStatic /p:Platform=x64
msbuild .\HeizkalenderInstallationQT.slnx /p:Configuration=ReleaseStatic /p:Platform=x64
```

## Ressourcen und Systemvariablen

Der Qt-Build liest Icon, Logo, Programmvorlagen und Variablen aus [res](res). Die auf der CCU zu installierenden Skripte kommen weiterhin aus `..\Skripte`. Der MFC-Projektordner wird nur für einen manuellen Abgleich benötigt.

Fehlt im statischen Qt unter Windows der PNG-Decoder, bindet CMake [WindowsPng.cpp](WindowsPng.cpp) direkt in die EXE ein. Qt liest dann unter anderem das Logo und die Mauszeiger zum Ändern der Spaltenbreite über die Windows Imaging Component. Dafür ist kein neuer Build der Qt-Bibliotheken erforderlich.

Die **Vorgaben der Systemvariablen** stehen in [res/SYSVARS-InitValues.txt](res/SYSVARS-InitValues.txt). Die Felder sind durch Tabulatoren getrennt. Leere Felder, insbesondere leere Anfangswerte, müssen erhalten bleiben. Die Datei in Latin-1 speichern. Die erste Spalte wird beim Einlesen zurückgesetzt. Die tatsächliche ID vergibt die CCU. Nach Änderungen den Installer neu bauen.

[SyncResources.ps1](SyncResources.ps1) kopiert geänderte Dateien von MFC nach Qt. Zuerst im Qt-Projektverzeichnis die Vorschau aufrufen. Der zweite Befehl überschreibt abweichende Qt-Kopien einschließlich der Systemvariablen. Er löscht keine zusätzlichen Dateien und ändert die Qt-Version nicht.

```powershell
.\SyncResources.ps1 -WhatIf
.\SyncResources.ps1
```

Die Qt-Version in [app.rc](app.rc) separat pflegen. Die [Entwicklerdokumentation](../docs/heizkalender-installation/entwickler.md) erläutert die Versionsfelder und den Skriptstand.

## Direkter Build mit VisualStudio.cmd

Die feste Projektmappe ruft das Skript automatisch auf. Im Qt-Projektordner kann man die folgenden Befehle auch einzeln in PowerShell ausführen.

| Befehl | Wirkung |
| --- | --- |
| `.\VisualStudio.cmd DebugStatic` | Statische Debug-EXE bauen. |
| `.\VisualStudio.cmd ReleaseStatic` | Statische Release-EXE bauen. |
| `.\VisualStudio.cmd Debug` oder `.\VisualStudio.cmd Release` | Die jeweilige Variante mit Qt-DLLs bauen. |
| `.\VisualStudio.cmd DebugStatic --clean` | Die Build-Ausgaben für DebugStatic bereinigen. |
| `.\VisualStudio.cmd DebugStatic --rebuild` | DebugStatic bereinigen und neu bauen. |

`--clean` und `--rebuild` funktionieren mit allen vier Konfigurationen. Die Qt-Bibliotheken bleiben erhalten. Ohne Konfigurationsnamen öffnet das Skript die generierte Projektmappe mit DLLs, mit `--static` die statische Projektmappe. Für die reine Konfiguration ohne Öffnen der IDE jeweils `--configure-only` ergänzen. Den internen Aufruf mit `--setup` übernimmt `SetupQt.cmd`.

## Lokaler Paketbuild

Die optionale Batchdatei `Build-Heizkalender.bat` liegt auf dem Entwicklungsrechner neben dem Repository. Sie baut zusätzlich zu MFC und Addon die Konfiguration **ReleaseStatic | x64** und kopiert `HeizkalenderInstallationQT.exe` nach `Skripte`, bevor sie das ZIP erstellt. Die statischen Bibliotheken müssen bereits eingerichtet sein. Der Ressourcenabgleich bleibt manuell.

Im Qt-Projektordner mit `..\..\Build-Heizkalender.bat --qt-only` nur die Qt-EXE bauen und kopieren. Ohne `--qt-only` ersetzt der vollständige Lauf auch das Tages-ZIP. Die [Übersicht der Build-Skripte](../docs/heizkalender-installation/entwickler.md#build-skripte) beschreibt den Ablauf und die Voraussetzungen. Der reguläre Build über die Projektmappe funktioniert unabhängig von dieser externen Batchdatei.

## EXE mit statischem Qt und externen CCU-Skripten

Visual Studio 2026 mit **Desktopentwicklung mit C++**, Windows SDK, CMake-Tools und vcpkg installieren. Bei einer separaten vcpkg-Installation die Umgebungsvariable `VCPKG_ROOT` auf deren Stammverzeichnis setzen.

Im Projektordner in PowerShell ausführen

```powershell
.\VisualStudio.cmd --static
```

In dieser rein statischen Projektmappe entsprechen **Debug | x64** und **Release | x64** den Konfigurationen **DebugStatic** und **ReleaseStatic** der festen Projektmappe. Die gewünschte Konfiguration mit **F7** bauen. Das einmalige Setup muss vorher abgeschlossen sein. Die Projektmappe lässt sich später direkt unter `out\vs-static\HeizkalenderInstallationQT.slnx` öffnen.

Die Anwendung liegt je nach Konfiguration in `out\vs-static\Debug` oder `out\vs-static\Release`. Die Qt-Bibliotheken sind statisch verlinkt. Die CCU-Skripte bleiben separate Dateien. Für den lokalen Start kopiert CMake die vorhandenen HSC-Dateien aus `..\Skripte` nach dem Linken neben die EXE. Ein anderes Verzeichnis beim Start mit `-skripte:<Pfad>` angeben. Skriptänderungen erfordern keinen neuen Build. Die aktualisierten Dateien im gewählten Skriptordner bereitstellen.

Beispielsweise enthält `res\Create_HK-Außentemperatur-Open-Meteo.hsc` die interne Vorlage zum Anlegen des Programms. Den eigentlichen Programmcode liest der Installer aus der externen Datei `HK-Außentemperatur-Open-Meteo.hsc`.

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
| `-scripts:<Pfad>`, `-skripte:<Pfad>` | Externes Skriptverzeichnis. Standard ist bei allen Builds das EXE-Verzeichnis. |
| `-simulation` | Fragt bei vorhandenen Daten, ob die Simulation geladen werden soll. „Nein“ beginnt leer. Erst das Speichern ersetzt den bisherigen Simulationsbestand einschließlich anderer Präfixe. |
| `-force`, `-updateerzwingen` | Erzwingt Programmupdates und hat Vorrang vor `-noupdate`. |
| `-noupdate`, `-keinupdate` | Überspringt Programmupdates. |
| `-export` | Schreibt alle zum Präfix gehörenden Programme als `HeizkalenderInstallationQT_Program_<Name>.hsc` ins temporäre Verzeichnis. Ohne Präfix umfasst der Export alle Programme. |

## CCU-Protokolle

Bei einer echten CCU-Verbindung schreibt der Installer automatisch vier Diagnoseprotokolle in das temporäre Verzeichnis von Qt. Unter Windows ist das üblicherweise `%TEMP%`, unter Linux `$TMPDIR` oder `/tmp`.

| Datei | Inhalt |
| --- | --- |
| `HeizkalenderInstallationQT_SysVars.log` | Alle Systemvariablen der CCU, auch außerhalb des Präfixes |
| `HeizkalenderInstallationQT_Programs.log` | Programme des Präfixes und globale Tools, ohne Präfix alle Programme |
| `HeizkalenderInstallationQT_Devices.log` | Gerätedaten und mögliche Temperatur- und Schaltvariablen |
| `HeizkalenderInstallationQT_Update.log` | Bestätigtes ReGa-Skript unmittelbar vor dem Senden |

Jede erfolgreiche Abfrage ersetzt das zugehörige Leseprotokoll. Die Update-Datei bleibt bis zum nächsten Sendeversuch erhalten. Ob das Update erfolgreich war, zeigt der Installer an. Bei einem Schreibfehler erscheint eine Warnung und der Vorgang läuft weiter. Die Simulation lässt alle vier Dateien unverändert.

**Die Protokolle können Kalenderzugangsdaten und API-Tokens im Klartext enthalten.** Vor der Weitergabe vertrauliche Daten entfernen und die Dateien nach der Diagnose löschen.

## Verbinden und speichern

Beim ersten Start öffnet sich das Hauptfenster mittig auf dem Bildschirm. Beim Beenden merkt sich der Installer Größe, Position und Maximierung für den nächsten Start. Die Mindestgröße richtet sich nach dem Platzbedarf der Einstellungen. Ist der Bildschirm kleiner, lässt sich die Seite scrollen.

Beim Start prüft der Installer alle zehn Pflichtskripte im angegebenen Verzeichnis. Ein fehlender oder ungültiger Skriptsatz beendet den Start mit einer Dateiliste. Ein expliziter Pfad hat Vorrang vor dem EXE-Verzeichnis. Beim Verbinden und vor dem Speichern erfolgt die Prüfung erneut.

Sind installierte Programme neuer, werden Programmupdates für die gesamte Installation übersprungen. Nur **Programmupdate erzwingen** bzw. `-force` hebt diese Sperre auf. Ein erzwungener Downgrade wird vor der Übertragung ausdrücklich angezeigt. Änderungen an Systemvariablen bleiben unabhängig davon möglich. Prüfen Sie die betroffenen Seiten und erstellen Sie vor der Übertragung eine aktuelle CCU-Sicherung.

Unter **Verbinden** eine gespeicherte CCU auswählen oder Host, CloudMatic, Port, Benutzer, Passwort und Präfix eingeben. Nach der Verbindung und der Moduswahl werden Programme, Einstellungen und Systemvariablen freigegeben. Für Räume und Kalenderzuordnung ist zusätzlich eine Ressourcenliste erforderlich. Der Installer merkt sich die letzten zehn erfolgreichen Verbindungen und lädt die letzte beim Start. Unter Windows übernimmt er beim ersten Start vorhandene Profile des ursprünglichen Installers. Qt speichert Passwörter mit dem Windows-Datenschutz des angemeldeten Benutzers.

Für **Google** und **iCal** unter **Verbinden → Ressourcenliste bearbeiten** eine ID je Zeile eingeben. Optional folgt der Name nach einem Gleichheitszeichen, etwa `12=Saal`. Die Zuordnung zu Räumen bleibt bei gleicher ID erhalten.

Unter **Einstellungen** ändern die Pfeile den Zeithorizont um 30 Minuten, die Temperaturen und die Kurvenanpassung um 0,1. Die acht Vorlaufzeiten müssen von links nach rechts streng abnehmen. Die [Übersicht der Wertebereiche](MFC-Vergleich.md) enthält auch die Einstellungen des Raumdialogs.

Mit dem Präfix `A-` zeigt **Programme** nur Namen an, die mit `A-HK-`, `A-Tool-` oder `Tool-` beginnen. Globale `Tool-` werden bei gesetztem Präfix nur angezeigt. Ohne Präfix sind ausschließlich `HK-` und `Tool-` sichtbar.

Das Skriptverzeichnis lässt sich unter dem Präfix auswählen. Nach erfolgreicher Verbindung bleiben Pfad und Verbindungsdaten gesperrt. Mit **Verbindung trennen** oder **Simulation schließen** lassen sich die Angaben wieder bearbeiten. Bei ausstehenden Änderungen fragt das Programm vor dem Verwerfen nach.

**Ressourcen laden** übernimmt die aktuelle Liste aus ChurchTools oder ChurchDesk. Bestehende Zuordnungen bleiben anhand der Ressourcen-ID erhalten. Für Ressourcen ohne Zuordnung sucht der Installer einen passenden Raum und legt ihn bei Bedarf im Entwurf an. So wird mit dem Präfix `A-` aus „Großer Saal“ die Variable `A-HKG-Raum-GroßerSaal`. Liefert der Dienst eine Ressource nicht mehr, entfällt ihre Zuordnung. Der Raum bleibt erhalten.

Unter **Räume** öffnet ein Doppelklick den Raumdialog. **Test** liest je nach Modus Temperaturen und Schaltzustände von der CCU ab. In der Simulation ist der Test deaktiviert. Unter **Kalenderzuordnung** öffnet ein Doppelklick die Raumauswahl mit Kontrollkästchen.

**Speichern** zeigt die geplanten Änderungen, ohne dass Sie zuvor alle Seiten öffnen müssen. Unter **Details** steht die vollständige Liste. Bei Programmen sehen Sie die Aktion und den Namen, bei neuen oder geänderten Variablen zusätzlich den neuen Inhalt. Dieser kann Zugangsdaten enthalten. Das ReGa-Skript finden Sie nach Bestätigung im Update-Protokoll der CCU-Verbindung.

Erst die Bestätigung überträgt die Änderungen an die CCU oder speichert die Simulation. Nach Erfolg schließt sich der Installer. Bei einem Übertragungsfehler können bereits Änderungen erfolgt sein. Der Entwurf bleibt zur Prüfung sichtbar. Vor dem nächsten Versuch die Verbindung trennen und die CCU neu einlesen. Beim **Abbrechen** bleiben ausstehende Änderungen erhalten, bis Sie das Verwerfen bestätigen. Die Verbindungshistorie wird bereits nach erfolgreichem Einlesen gespeichert.
