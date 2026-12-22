# Heizkalender-Installer für Windows und Linux

Der Heizkalender-Installer ist ein Installations- und Konfigurationstool für die Heizkalender-Software auf Homematic CCU und OpenCCU. Der Heizkalender steuert auf Basis von Kalenderdaten aus ChurchTools, ChurchDesk, iCal oder Google Kalender die Thermostate und Schaltgeräte einer Homematic-Installation entsprechend den gebuchten Raumbelegungen.

Das Installationstool ermöglicht sowohl die Neuinstallation als auch die Aktualisierung bestehender Installationen. Über eine benutzerfreundliche Oberfläche können die erforderlichen Einstellungen vorgenommen werden. Außerdem erstellt es automatisch alle für den Betrieb benötigten Skripte, Programme und Systemvariablen.

Lediglich die verwendeten Geräte müssen zuvor an der CCU bzw. OpenCCU angemeldet und nach Möglichkeit in Heizgruppen zusammengefasst werden.

Bei der Verwendung von ChurchTools oder ChurchDesk werden zusätzlich die benötigten Raum-Systemvariablen automatisch angelegt und den entsprechenden Räumen zugewiesen.

## Systemvoraussetzungen

Laden Sie das passende Paket unter [Releases](https://github.com/xMRi/Homematic-Heizungskalender/releases) herunter. Lassen Sie die `.hsc`-Dateien nach dem Entpacken neben dem Installer. Eine separate Qt-Installation ist nicht erforderlich.

- **Windows x64** – Entpacken Sie das ZIP-Archiv. Starten Sie `HeizkalenderInstallation.exe` (MFC, Windows 10 oder 11) oder `HeizkalenderInstallationQT.exe` (Qt, Windows 10 ab Version 1809 oder Windows 11).
- **Linux x86_64 mit grafischer Oberfläche** – Entpacken Sie das Linux-Archiv (`.tar.gz`) und starten Sie `./HeizkalenderInstallationQT-x86_64.AppImage`. Ohne FUSE verwenden Sie `./HeizkalenderInstallationQT-x86_64.AppImage --appimage-extract-and-run`.

Die Installer verwenden dieselben Skripte und CCU-Daten. Sie können bei einer bestehenden Installation ohne Migration zwischen MFC und Qt wechseln.

Für die Verbindung zur CCU gelten folgende Voraussetzungen.

- Die CCU muss in den Sicherheitseinstellungen den Zugriff auf die Remote Homematic-Script API erlauben. Dabei muss entweder ein eingeschränkter Zugriff auf die benötigten Funktionen oder ein Vollzugriff gewährt werden, damit der Installer die notwendigen Skripte und Variablen erstellen kann.
- Ein Administrator-Benutzer und das zugehörige Kennwort müssen bekannt sein.
- Der Zugriff erfolgt über das lokale Netzwerk auf die CCU. Alternativ kann der Zugriff auch über den CloudMatic-Fernzugriff erfolgen oder eine VPN-Lösung wie WireGuard oder Tailscale.
- Die vorgegebenen HK-Skripte müssen unter ihren Originalnamen im Skriptverzeichnis liegen. Zusätzliche Dateien nach dem Muster `Tool-*.hsc` dienen ausschließlich der [Aktualisierung bereits eingerichteter Tools](#optionale-tools).
- Um auf Ressourcen und externe Kalender zugreifen zu können, muss der Rechner mit dem Internet verbunden sein.

## Vorsichtsmaßnahmen

> [!WARNING]
> Viele Änderungen, die durch den Installer vorgenommen werden, können nicht rückgängig gemacht werden. Dazu gehört das Anlegen, Überschreiben und Löschen von Programmen, Skripten und Systemvariablen auf der CCU. Auch das erneute Einlesen der Raumliste, das Löschen von Kalendereinträgen oder Räumen und der Wechsel der Terminquelle können Einstellungen und Zuordnungen unwiderruflich verändern.
>
> **Erstellen Sie deshalb vor jeder Installation, jedem Update und jeder größeren Änderung ein aktuelles Backup der CCU, um bei Problemen den letzten funktionierenden Stand wiederherstellen zu können.**
>
> Die Nutzung des Installers und der zugehörigen Skripte erfolgt auf eigene Gefahr. Für Schäden oder Datenverluste wird keine Haftung übernommen.

## Vorbereiten der CCU

Um auf die CCU Zugreifen zu können müssen auch die Sicherheitseinstellungen diesen Zugriff erlauben.

### Netzwerkeinstellungen

Damit der Installer mit der CCU kommunizieren kann, muss der Zugriff auf die Homematic-Script-API freigeschaltet werden. Dies geschieht in der Homematic-WebUI unter *Einstellungen → Firewall konfigurieren → Remote Homematic-Script API*. Dort wird entweder *Vollzugriff* eingestellt:

![CCU-Zugriff: Vollzugriff](bilder/CCU-Zugriff-1.png)

Oder es wird *Eingeschränkter Zugriff* erteilt und die IP-Adresse des Rechners, von dem aus zugegriffen wird, freigegeben:

![CCU-Zugriff: Eingeschränkter Zugriff](bilder/CCU-Zugriff-2.png)

Freigegebene IP-Adresse für den Zugriff:

![CCU-Zugriff: Freigegebene IP-Adresse](bilder/CCU-Zugriff-3.png)

**Alternativ kann der Zugriff auch über den CloudMatic Fernzugriff erfolgen.**
**In diesem Fall folgen Sie der [CloudMatic Dokumentation](https://docs.easy-smarthome.de/CloudMatic/Connect/Fernzugriff/?utm_source=chatgpt.com) für das Einrichten und Vorbereiten Ihrer CCU für die Nutzung der CloudMatic mit dem Fernzugriff.**

### Sicherheitseinstellungen

In den Sicherheitseinstellungen kann eine Authentifizierung für den  XML-RPC und die Skript-Schnittstelle eingeschaltet werden.

**Beachten Sie bitte, dass diese Authentifizierung für den Zugriff mit der CloudMatic ausgeschaltet sein muss (Siehe Doku der CloudMatic)!**

![CCU-Sicherheitseinstellungen: Authentifizierung inaktiv](bilder/CCU-Sicherheitseinstellungen.png)

## Kurzanleitung

Die Kurzanleitung zeigt, welche Schritte bei einer Neuinstallation, einem Update oder einer Korrektur der Einstellungen durchgeführt werden müssen.

### Neuinstallation

Starten Sie den Installer auf Ihrem Rechner. Er richtet die Programme auf der CCU ein. Die entsprechenden Geräte sollten angelernt und in Heizgruppen zusammengefasst sein.

1. CCU vorbereiten (es sollten keine HK-Skripte oder -Variablen vorhanden sein)
1. Geräte und Heizgruppen einrichten
1. Den Installer starten
1. Verbindungsdaten angeben
1. **Verbinden mit der CCU** anklicken
1. Ressourcenquelle auswählen (ChurchTools/ChurchDesk/iCal/Google)
1. **Ressourcen / Räume einlesen** anklicken
1. Evtl. weitere Räume anlegen, die zusätzlich geschaltet werden sollen (Foyer, WCs)
1. Räume den Kalendereinträgen zuordnen
1. Einstellungen vornehmen (evtl. nicht benötigte Ressourcen löschen)
1. **OK** anklicken

### Parameter ändern oder Update installieren

Für ein Update oder das Ändern der aktuellen Parameter starten Sie den Installer und nehmen anschließend die gewünschten Änderungen vor. Sind neuere Skripte oder Module vorhanden, werden diese automatisch aktualisiert.

1. Den Installer starten
1. **Verbinden mit der CCU** anklicken
1. Anpassungen durchführen
1. **OK** anklicken

### Anpassung der Raumliste

> [!WARNING]
> Die Raumliste sollte nur dann neu eingelesen werden, wenn sich die Räume oder die Anzahl der zu verwaltenden Ressourcen ändern. Andernfalls können Einstellungen verloren gehen oder es werden bereits entfernte Räume/Ressourcen, die nicht zum Heizungssystem gehören wieder neu angelegt.

1. Den Installer starten
1. **Verbinden mit der CCU** anklicken
1. **Ressourcen / Räume einlesen** anklicken und die angezeigten Fragen und Warnungen beantworten
1. Anpassungen durchführen (evtl. nicht benötigte Ressourcen wieder löschen)
1. **OK** anklicken

## Befehlszeilenparameter der `HeizkalenderInstallation.exe`

Die folgenden Beispiele und Bildschirmfotos beziehen sich auf die MFC-Version unter Windows. Im Qt-Installer können Beschriftungen und Dialoge abweichen.

Die `HeizkalenderInstallation.exe` unterstützt verschiedene Kommandozeilenparameter, die die Arbeit mit dem Installationstool erleichtern und zusätzliche Steuerungsmöglichkeiten bieten.

- **-scripts:"\<Pfad zu den Skriptdateien>"**  
  **-scripte:"\<Pfad zu den Skriptdateien>"**  
  Mit dieser Option kann das Verzeichnis festgelegt werden, in dem die zu installierenden Skripte gesucht werden. Standardmäßig wird das Verzeichnis verwendet, aus dem die `HeizkalenderInstallation.exe` gestartet wurde.  
  Der Pfad kann frei gewählt werden, sodass beispielsweise auch zwischen verschiedenen Skriptversionen gewechselt werden kann.

- **-force**  
  **-updateerzwingen**  
  Normalerweise erlaubt die `HeizkalenderInstallation.exe` kein Downgrade. Außerdem werden Programme nicht erneut installiert, wenn ihr Zeitstempel bereits dem aktuellen Datum entspricht.  
  Mit dieser Option übernimmt der Installer auch gleiche oder ältere Skriptstände. Für [optionale Tools](#optionale-tools) gelten weiterhin die Voraussetzungen für ein Update. Fehlende Tools legt der Installer auch mit `-force` nicht an.

- **-noupdate**  
  **-keinupdate**  
  Mit dieser Option werden keine Programme aktualisiert. Dadurch können beispielsweise Raumparameter geändert werden, ohne gleichzeitig ein Update der Skripte durchzuführen.  
  Wird zusätzlich die Option **-force / -updateerzwingen** angegeben, hat diese Vorrang und die Aktualisierung wird in jedem Fall durchgeführt.

  Wird diese Option gesetzt werden auf der Eigenschaftsseite *Programme* alle Programme als *ignoriert* gekennzeichnet.  
  Beim Speichern der Einstellungen erfolgt ein zusätzlicher Hinweis, dass Programme nicht aktualisiert werden.

- **-simulation**  
  Startet das Installationstool im Simulationsmodus. Dabei werden keine Änderungen an einer CCU vorgenommen. Eine Verbindung zu einer CCU ist nicht erforderlich.  
  Alle Änderungen werden stattdessen lokal auf dem Rechner in der Registry gespeichert. So können die Funktionen des Installationstools ausprobiert und verschiedene Installationsszenarien durchgespielt werden.

- **-export**  
  Diese Option speicher alle Programme unter ihrem Namen im temporären Windows Verzeichnis mit dem Prefix "HeizkalenderInstallation_Program_". Damit lassen sich für eine Analyse der Stand aller Dateien einzeln kontrollieren.

## Beschreibung der `HeizkalenderInstallation.exe`

Im Folgenden werden die einzelnen Seiten der `HeizkalenderInstallation.exe` beschrieben.

Grundsätzlich kann die *Eigenschaftsseite Verbindung zur CCU* nicht verlassen werden, solange keine Verbindung erfolgreich hergestellt wurde.

Die Eigenschaftsseiten *Programme, Einstellungen, Kalenderzuordnungen, Räume* und *Systemvariablen* werden im nachfolgenden beschrieben.

### Eigenschaftsseite *Verbinden mit der CCU*

Der Startbildschirm enthält wichtige Informationen über die `HeizkalenderInstallation.exe`. Hier finden sich die aktuelle Version des Heizkalenders und der aktuelle Stand der Skripte, die installiert werden können.

![Mit CCU verbinden](bilder/HKI-Verbinden.png)

Über den Schalter **Info über...** können der genaue Softwarestand und die Lizenz der `HeizkalenderInstallation.exe` angezeigt werden. Außerdem lässt sich ein Browserfenster mit dem GitHub-Projekt öffnen, um gegebenenfalls eine neue Programmversion herunterzuladen.

![Info über](bilder/HKI-InfoÜber.png)

#### Verbinden mit der CCU

Im ersten Schritt muss eine Verbindung zur CCU aufgebaut werden, bevor weitere Einstellungen vorgenommen werden können.

1. Geben Sie die Ziel-IP der CCU an, oder den Namen Ihrer CloudMatic Verbindung.
2. Wählen Sie aus ob die Verbindung lokal oder über HTTPS und eine CloudMatic Verbindung hergestellt werden soll.
3. Geben Sie einen CCU Benutzernamen und Kennwort an, der administrativen Zugriff auf die CCU hat, sofern der Zugriff auf eine lokale CCU (lokale IP) erfolgt.
    Erfolgt der Zugriff über die CloudMatic geben SIe hier bitte den Benutzernamen und das Kennwort für Ihren CloudMatic Fernzugriff an. Die Adresse hat dann folgendes Format: *\<cloudmaticid>.meinecloudmatic.de*.
4. Geben Sie optional einen Prefix für Variablen und Skripte an (siehe Hinweis unten).
5. Klicken Sie auf den Schalter **Verbinden mit der CCU**.

> [!NOTE]
> Das Feld **Prefix** bleibt im Allgemeinen leer. Wird ein Prefix angegeben, erhalten alle Skripte, Programme und Variablen des Heizkalenders diesen Prefix im Namen vorangestellt.
>
> Damit lassen sich mehrere Installationen parallel testen oder eine Installation von bereits bestehenden Systemvariablen oder Programmen abgrenzen. Wird die bestehende Installation einer CCU ausgelesen, wird erwartet, dass alle bisher genutzten Variablen und Programme diesen Prefix verwenden.

Erfolgt der Zugriff über das CloudMatic Netz, wird intern der Port 44381 verwendet. Dieser Port wird über HTTPS Verschlüsselt mit dem CloudMatic Netzwerk an den Skript-Port 8181 der CCU weitergeleitet.

Es ist auch möglich den Haken bei **Verbindung über &CloudMatic mit HTTPS herstellen** nicht zu setzen und dennoch über die CloudMatic Adresse über Port 8181 auf die \<cloudmaticid>.meinecloudmatic.de zuzugreifen. Die Kommunikation über das Internet erfolgt dann aber unverschlüsselt.

Im lokalen Netzwerk erfolgt auch die Kommunikation über die Skript-Schnittstelle Port 8181 unverschlüsselt.

> [!CAUTION]
> Wird der Prefix falsch verwendet, können Skripte und Variablen mehrfach installiert werden. Das kann zu Fehlfunktionen und zu einer Überlastung der CCU führen. Sollen mehrere Installationen parallel getestet werden, achten Sie darauf, dass immer nur ein Satz Programme aktiviert ist.
>
> **Nutzen Sie dieses Feld nur, wenn Sie sich über die Folgen im Klaren sind!**

#### Fehler beim Verbindungsaufbau

Ist keine Verbindung zur CCU möglich, weil die Verbindungsdaten (IP, Benutzername und Kennwort) nicht stimmen, erhalten Sie eine Fehlermeldung:

![Keine Verbindung](bilder/HKI-Verbindungsfehler.png)

> [!NOTE]
> **Qt:** Der Installer merkt sich die letzten zehn Verbindungen. Unter Linux kann er Kennwörter im Schlüsselbund der Desktop-Sitzung speichern.
>
> **MFC:** Konnte eine Verbindung hergestellt werden, werden die aktuellen Verbindungsinformationen in der Registry des aktuellen Benutzers gespeichert. Beim Neustart der `HeizkalenderInstallation.exe` sind die Felder **IP-Adresse**, **Benutzername**, **Kennwort** und **Prefix** dann bereits ausgefüllt.

### Einrichten einer neuen Installation

Ist bisher keine Installation auf der CCU vorhanden, erhalten Sie diese Meldung:

![Neue Installation](bilder/HKI-NeueInstallation1.png)

#### Auswahl der Ressourcen-/Terminquelle

Wählen Sie die gewünschte Quelle für Ihre Termine (ChurchTools, ChurchDesk, iCal, Google):

![Neue Installation: Ressourcenquelle](bilder/HKI-NeueInstallation2.png)

Beachten Sie, dass die Terminquelle auch nachträglich geändert werden kann. Die entsprechenden Skripte werden in diesem Fall geändert und überschrieben, und die Verbindungsdaten müssen angepasst werden.

Für jede Heizkalender-Variante sind unterschiedliche Informationen zum Auslesen/Aktualisieren der Ressourcen und Kalender notwendig. Diese werden nachfolgend beschrieben.

![Neue Installation: Angaben zur Terminquelle](bilder/HKI-NeueInstallation3.png)

##### Verbindungsdaten angeben – ChurchDesk

Die benötigten Zugangsdaten für ChurchDesk sind bei den Varianten API und iCal identisch.

![ChurchDesk-iCal-Zugangsdaten](bilder/HKI-ModusCDiCal.png)

![ChurchDesk-API-Zugangsdaten](bilder/HKI-ModusCDAPI.png)

##### Verbindungsdaten angeben – ChurchTools

![ChurchTools-Zugangsdaten](bilder/HKI-ModusCT.png)

##### Verbindungsdaten angeben – iCal

![iCal-Zugangsdaten](bilder/HKI-ModusiCal.png)

##### Verbindungsdaten angeben – Google

![Google-Zugangsdaten](bilder/HKI-ModusGoogle.png)

### Nach dem Verbindungsaufbau mit der CCU

Bei einer bestehenden, eingerichteten CCU erhalten Sie eine Anzeige über den Verbindungsstatus und die Art der genutzten Ressourcen, wie in der folgenden Abbildung zu sehen ist.

![Verbunden mit der CCU](bilder/HKI-Verbunden.png)

#### Einlesen bzw. Aktualisieren der Raumliste

> [!WARNING]
> Die Raumliste sollte nur dann neu eingelesen werden, wenn sich die Räume oder die Anzahl der zu verwaltenden Ressourcen ändern. Andernfalls können Einstellungen verloren gehen.

![Warnung Raumliste neu einlesen](bilder/HKI-RaumlisteEinlesen1.png)

![Warnung Raumliste neu einlesen](bilder/HKI-RaumlisteEinlesen2.png)



#### Wechsel zu einer anderen Ressourcen-Variante

Es ist möglich in einer bestehenden Installation die Terminquelle zu wechseln.

> [!WARNING]
> Bitte nehmen Sie hier nur dann einen Wechsel der Terminquelle vor, wenn dies auch wirklich gewünscht wird.  Andernfalls können Einstellungen verloren gehen.

Nach dem Wechsel der Terminquelle empfiehlt es sich die Raum- und Ressourcenliste neu einzulesen.

### Eigenschaftsseite *Programme / Skripte*

Die Seite zeigt den installierten Stand, den verfügbaren Stand und die geplante Aktion für jedes aufgeführte Programm. Welche CCU-Programme erscheinen, hängt vom Feld **Prefix** ab.

| Eingabe im Feld **Prefix** | Angezeigte Namensanfänge |
| --- | --- |
| Leer | `HK-`, `Tool-` |
| Zum Beispiel `Test-` | `Test-HK-`, `Test-Tool-` und `Tool-` |

Der Installer stellt das Präfix unverändert vor den Programmnamen. Bei gesetztem Präfix zeigt er auch Tools ohne Präfix an, lässt sie aber unverändert. Andere Programme blendet er aus.

#### Vorgegebene HK-Skripte

Der Installer sucht die folgenden Pflichtdateien direkt im Skriptverzeichnis. Standardmäßig ist das der Ordner der `HeizkalenderInstallation.exe`. Mit `-scripts` oder `-scripte` können Sie einen anderen Ordner wählen. Fehlt eine Pflichtdatei oder ist sie ungültig, bricht der Installer den Start ab.

- `HK-Außentemperatur-Open-Meteo.hsc`
- `HK-Heizkurvenkontrolle.hsc`
- `HK-Skript 1_ChurchDeskAPI.hsc`
- `HK-Skript 1_ChurchDeskiCal.hsc`
- `HK-Skript 1_ChurchTools.hsc`
- `HK-Skript 1_iCal.hsc`
- `HK-Skript 1_Google.hsc`
- `HK-Skript 2.hsc`
- `HK-Skript 3.hsc`
- `HK-Systemprotokoll sichern.hsc`

Der Installer legt fehlende HK-Programme an und aktualisiert vorhandene. Für `HK-Skript 1` müssen alle fünf Varianten vorliegen. Auf die CCU überträgt er nur die Variante der gewählten Terminquelle. Zusätzliche Dateien wie `HK-Eigenes Skript.hsc` ignoriert er, auch wenn ein gleichnamiges CCU-Programm in der Liste erscheint.

#### Optionale Tools

Das Installationspaket enthält keine Tools. Kopieren Sie die gewünschte Datei aus dem Ordner [Tools](https://github.com/xMRi/Homematic-Heizungskalender/tree/main/Tools) direkt ins Skriptverzeichnis. Der Installer durchsucht keine Unterordner.

Ein Tool kann der Installer nur aktualisieren, wenn alle folgenden Bedingungen erfüllt sind.

- Der Dateiname entspricht dem Muster `Tool-*.hsc`. Das Präfix der Installation gehört nur zum CCU-Programmnamen.
- Das CCU-Programm existiert bereits. Sein Name entspricht dem eingestellten Präfix gefolgt vom Dateinamen ohne `.hsc`.
- Die Datei und das installierte Skript haben jeweils eine nicht leere erste Zeile und ein lesbares Versionsdatum, etwa `Stand: 30.11.2026`.

Normalerweise übernimmt der Installer nur einen neueren Stand. Mit `-force` können Sie auch einen gleichen oder älteren Stand übertragen. Fehlt das Programm oder lässt sich der Stand nicht bestimmen, überspringt der Installer das Tool auch mit `-force`.

**Beispiel mit dem Präfix `Test-`**

| Datei im Skriptverzeichnis | Wirkung |
| --- | --- |
| `Tool-Heizgruppen Modus zurücksetzen.hsc` | Kann das vorhandene Programm `Test-Tool-Heizgruppen Modus zurücksetzen` aktualisieren. Das Programm `Tool-Heizgruppen Modus zurücksetzen` bleibt unverändert. |
| `Test-Tool-Beispiel.hsc` | Wird ignoriert, weil das Präfix im Dateinamen steht. |
| `Tools-Beispiel.hsc`, `Test-Beispiel.hsc` oder `Beispiel.hsc` | Werden ignoriert, weil die Namen nicht mit `Tool-` beginnen. |

![Übersicht der Programme](bilder/HKI-Programme.png)

#### Änderungen in Skripten anzeigen

Ist das optionale Programm [WinMerge](https://winmerge.org) installiert, startet ein Klick auf den Schalter **Änderungen...** oder ein Doppelklick auf eines der Programme den Vergleich. Damit lassen sich die Änderungen zwischen altem und neuem Programmstand anzeigen und vergleichen.

### Eigenschaftsseite *Einstellungen*

Die Einstellungen auf dieser Seite beeinflussen das Grundverhalten des Heizkalenders.

![Allgemeine Einstellungen](bilder/HKI-Einstellungen.png)

#### Protokollierung im Systemprotokoll

Um die Funktionsweise des Heizkalenders transparent zu machen, wird das Systemprotokoll benutzt. Die Protokollierung kann dabei sehr granular aktiviert werden.

- **Allgemeine Protokollierung der Heizkalenderfunktionen**
    Diese Funktion umfasst die Protokollierung allgemeiner Skripte, wie zum Beispiel die Außentemperaturermittlung. Über diese Option kann die Protokollierung ein- und ausgeschaltet werden.
    Dieser Wert wird in der Variable `HK-Logging` gespeichert.

- **Protokollierung für Skript 1**
    Das `HK-Skript 1` dient dazu, die Termine aus den verschiedenen Terminquellen (ChurchDesk, ChurchTools, Google, iCal) einzulesen. Über diese Option kann die Protokollierung ein- und ausgeschaltet werden.
    Dieser Wert wird in der Variable `HK1-Logging` gespeichert.

- **Protokollierung für Skript 2**
    Das `HK-Skript 2` führt anhand der gelesenen Termine eine Berechnung der benötigten Schaltzeiten aus. Über diese Option kann die Protokollierung ein- und ausgeschaltet werden.
    Dieser Wert wird in der Variable `HK2-Logging` gespeichert.

- **Protokollierung für Skript 3**
    Das `HK-Skript 3` führt anhand der errechneten Schaltzeiten die eigentlichen Schaltvorgänge für die Heizungssteuerung durch. Über diese Option kann die Protokollierung ein- und ausgeschaltet werden.
    Dieser Wert wird in `HK3-Logging` gespeichert; die Einträge werden über `HK3-Log` erzeugt.

- **Protokollierung für die Heizkurvenkontrolle**
    Das spezielle Skript `HK-Heizkurvenkontrolle` analysiert die aktuellen Heiztemperaturen. Mit den Einträgen dieses Protokolls lässt sich die Heizkurve optimieren oder grundsätzlich prüfen, ob die eingestellte Heizkurve funktioniert.
    Dieser Wert wird in der Variable `HK-LoggingHeizkurvenkontrolle` gespeichert.

Beachten Sie, dass das Systemprotokoll nicht unendlich lang ist. Um das Heizverhalten über einen längeren Zeitraum beobachten zu können, sollten Sie einen USB-Stick einstecken und das Skript `HK-Systemprotokoll sichern` aktivieren. Dieses Skript speichert ältere Einträge des Systemprotokolls zyklisch auf dem USB-Stick. Ist kein USB-Stick eingesteckt, hat das Programm keine Wirkung.

#### Termineinstellungen

- **Legt fest, wie weit Skript 1 bei der Kalenderabfrage in die Zukunft schaut:**
    Legt fest, wie viele Minuten im Voraus `HK-Skript 1` Kalendertermine berücksichtigt und für die Heizungssteuerung vorbereitet. (Standard: 720min = 12 Stunden).

#### Rückstellungsverhalten

- **Alle Räume Nachts um 01:00 Uhr auf Grundtemperatur zurückgestellt werden**
    Ist diese Funktion aktiviert, kontrolliert `HK-Skript 3` nachts um 01:00 Uhr (genauer: täglich zwischen 00:57 und 01:03 Uhr), ob ein Heizkörper noch auf Heizen steht, also nicht auf die Grundtemperatur gestellt wurde. Das betrifft alle Räume ohne aktiven Termin. Ist dies der Fall, wird der Heizkörper bzw. die Heizgruppe auf die Raumgrundtemperatur zurückgesetzt.
    Dieser Wert wird in der Variable `HK2-Hand-Grundtemp` gespeichert.
    Details zur Nachtschaltung finden sich im [Anwenderhandbuch](../heizkalender/anwenderhandbuch.md).
    **Diese Option sollte immer eingeschaltet werden.**
- **Am Ende eines Termines eine manuell eingestellte/abweichende Temperatur für den Raum beibehalten**<
    Ist diese Option ausgeschaltet, wird nach Ablauf des Heizintervalls immer auf die Grundtemperatur des Raumes zurückgestellt. Ist die Option eingeschaltet und wird während eines Heizintervalls die Temperatur eines Raumes manuell am Thermostat geändert, bleibt diese Temperatur nach Ablauf der Heizphase erhalten, d. h. die Heizung wird nicht abgestellt. Spätestens bei eingeschalteter **Rückstellung auf Grundtemperatur** (s. o.) wird jedoch die Grundtemperatur wieder eingestellt.
    Dieser Wert wird in der Variable `HK2-Hand-Temp` gespeichert.
  **Diese Option sollte immer ausgeschaltet werden.**

#### Temperatureinstellungen

- **Grundtemperatur für alle Räume, wenn kein Heizvorgang läuft**
    Die Grundtemperatur ist die Temperatur, die eingestellt wird, wenn für einen Raum keine Heizphase eingestellt wurde. Sie kann bei Bedarf in den Einstellungen eines Raumes individuell festgelegt werden.
    Dieser Wert wird in der Variable `HK2-Grundtemperatur` gespeichert.

- **Außentemperaturgrenze, ab der kein Heizvorgang mehr ausgeführt werden soll**
    Erreicht oder überschreitet die gemittelte Außentemperatur diesen Wert, plant Skript 2 für normale Termine in den Modi **Heizen** und **Heizen+Schalten** keine neue Heizphase. Bereits laufende Heizphasen werden dadurch nicht vorzeitig beendet. Hinweise zum [Heiztest bei warmer Witterung](../heizkalender/schnellstart.md#heiztest-bei-warmer-witterung) finden Sie im Schnellstart.
    Dieser Wert wird in der Variable `HK2-A.Temp.Grenze` gespeichert.

##### Heizkurve / Vorheizzeiten bei entsprechenden Außentemperaturen

Bei der Heizkurve werden die Vorheizzeiten in Minuten zu den Außentemperaturen eingegeben.

Diese Werte sollten bei der Installation an das eigene Gebäude angepasst werden. Eine ausführliche Erklärung der Berechnung mit Beispielrechnungen findet sich im Artikel [Heizsteuerung-Vorheizzeit](../heizkalender/heizsteuerung-vorheizzeit.md).

Als Orientierungshilfe gibt es drei Beispielkurven:

| Kurventyp | −10 °C | −5 °C | 0 °C | 8 °C | 10 °C | 12 °C | 15 °C | 17,5 °C | Einsatz |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :--- |
| Konservativ (Default) | 162 | 130 | 100 | 59 | 50 | 41 | 30 | 20 | Gut gedämmte Gebäude |
| Mittel | 220 | 180 | 144 | 95 | 85 | 75 | 61 | 50 | Typische Gemeindegebäude |
| Großzügig | 451 | 370 | 297 | 196 | 174 | 154 | 125 | 103 | Träge Heizsysteme / Fußbodenheizung |

**Diese Werte sollten für jedes Gebäude mithilfe des Skripts `HK-Heizkurvenkontrolle` angepasst werden.**

Diese Werte werden in der Variable `HK2-Kurve` gespeichert.

### Eigenschaftsseite *Kalenderzuordnung*

Über die **Kalenderzuordnung** werden einem Kalender (einer Ressource bzw. einem Raum aus ChurchDesk/ChurchTools) ein oder mehrere Räume zugeordnet. Die vorhandenen Kalender werden von der `HeizkalenderInstallation.exe` bei manchen Verbindungen automatisch ermittelt.

In dieser Übersicht werden die Ressourcen-IDs und die Namen der entsprechenden Kalender/Räume angezeigt.

![Kalenderzuordnung](bilder/HKI-Kalenderzuordnung.png)

Wird eine Ressource eingelesen, für die keine zu steuernden Thermostate oder Aktoren existieren (weil sie zum Beispiel einen Beamer oder ein Fahrzeug darstellt), kann sie über den Schalter **Löschen...** entfernt werden. Das sorgt für mehr Übersicht im Heizkalender. Beim Löschen eines Kalendereintrags gehen allerdings alle zugeordneten Räume verloren. Eine gelöschte Ressource wird erneut angelegt, wenn die Funktion **Ressourcen / Räume einlesen** ausgelöst wird.

Mit einem Doppelklick auf den Kalendereintrag oder über die Funktion **Ändern...** öffnet sich ein Dialog, in dem diesem Kalender ein oder mehrere Räume aus dem Heizkalender zugeordnet werden können.

Diese Werte werden in der Variable `HK1-R-Liste` gespeichert.

#### Raumzuordnung zu den Ressourcen/Kalendern

Über diesen Dialog können Sie einem Kalender (Raum/Ressource) einen oder mehrere Räume zuordnen.

Die Zuordnung mehrerer Räume ist sinnvoll, wenn zum Beispiel bei der Nutzung eines Saales grundsätzlich auch Foyer und WCs beheizt werden sollen. Sonst müssten auch Foyer und WCs als eigene Ressourcen verwaltet und gebucht werden, was oft nicht praktikabel ist. Räume können beliebig oft beliebigen Kalendereinträgen zugeordnet werden. So lassen sich zum Beispiel WCs und Foyer immer beheizen, wenn ein bestimmter anderer Raum gebucht wurde.

![Raumzuordnung zu den Kalenderressourcen](bilder/HKI-Raumzuordnung.png)

Wird einem Kalendereintrag kein Raum zugeordnet, erfolgt auch keine Schaltung für diesen Kalender.

Diese Zuordnung wird in der Variable `HK2-HKG-Liste` gespeichert.

### Eigenschaftsseite *Räume*

Auf der Eigenschaftsseite *Räume* werden die aktuellen Räume angezeigt, die im Heizkalender benutzt werden. Alle hier aufgeführten Räume können einem oder mehreren Kalendereinträgen/Ressourcen zugeordnet werden (siehe Eigenschaftsseite *Kalenderzuordnung*).

![Übersicht der Räume](bilder/HKI-Räume.png)

Über die Funktion **Löschen...** kann ein Raum aus dem Heizkalender entfernt werden. Alle Raumzuordnungen und Einstellungen des Raumes werden dabei aus dem System entfernt.

Über die Funktion **Neu...** kann ein neuer Raum angelegt werden. Bei der ersten Verbindung zu ChurchDesk/ChurchTools legt die `HeizkalenderInstallation.exe` für jede Kalenderressource eine Raumvariable an. Räume wie die genannten Beispiele Foyer/WCs müssen manuell angelegt werden.

Über die Funktion **Ändern...** oder einen Doppelklick auf den Raum können die Einstellungen eines Raumes geändert werden.

Für jeden Raum wird eine eigene Raumvariable `HKG-Raum-<Name>` angelegt, die die entsprechenden Einstellungen enthält. Wird ein Raum gelöscht, wird auch die Variable entfernt.

#### Eigenschaften von Räumen

In diesem Dialog legen Sie die individuellen Eigenschaften eines Raumes sowie die Zuordnung der Aktoren, Thermostate bzw. Heizgruppen fest.

![Raum-Eigenschaften](bilder/HKI-Raum.png)

- **Name**
  Das Feld Name bestimmt, welche Variable `HKG-Raum-<Name>` zum Speichern der Informationen verwendet wird. Der Name wird außerdem intern in der `HeizkalenderInstallation.exe` bei der *Kalenderzuordnung* verwendet.

- **Modus**
    Es gibt drei verschiedene Modi zum Ansteuern der Thermostate oder Aktoren eines Raumes. Weitere Informationen finden Sie im Abschnitt *Modus*. Üblicherweise wird *Heizen* zur Steuerung von Thermostaten und *Schalten* zur Steuerung von Aktoren (zum Beispiel einer Außenbeleuchtung oder Lüftungsanlage) benutzt. Der Modus *Heizen+Schalten* ist ein spezieller Modus, mit dem eine Heizungsanlage mit eigener Temperatursteuerung geregelt werden kann.

- **Wohlfühltemperatur**
    Die Wohlfühltemperatur lässt sich in den Modi *Heizen* und *Heizen+Schalten* eingeben. Skript 2 nutzt sie in beiden Modi als Zieltemperatur für die Berechnung der Vorheizzeit. Da jeder Raum seine eigene Zieltemperatur hat, kann zum Beispiel ein Gruppenraum auf 20 °C und ein WC auf 18 °C vorbelegt werden.
    Im Modus *Schalten* wird dieser Wert nicht verwendet.

- **Abweichende Grundtemperatur**
    In den Modi *Heizen* (H) und *Heizen+Schalten* (HS) können Sie für jeden Raum eine eigene Grundtemperatur eintragen. Im Modus *Schalten* (S) ist das Feld gesperrt.
    Skript 2 nutzt die Grundtemperatur in H und HS als Bezugspunkt für die Vorheizzeit. In H stellt der Heizkalender diese Temperatur nach dem Heizen am Thermostat ein. In HS schaltet er die Heizung aus. Die Anlage muss die Grundtemperatur bei Bedarf selbst halten.
    Soll der Raum wieder der globalen Einstellung folgen, tragen Sie den aktuellen Wert von `HK2-Grundtemperatur` ein und speichern Sie den Raum. Der Installer entfernt dann den abweichenden Wert aus der Raumvariable.

- **Vorzeitiger Heiz-/Schaltbeginn**
    Mit diesem Wert kann der Heiz-/Schaltbeginn grundsätzlich vorverlegt werden, zusätzlich zu der Zeit, die sich aus Außentemperatur, Heizkurve und Temperaturdifferenz zur Zieltemperatur ergibt.
    Im Modus *Schalten* wird keine Vorheizzeit berechnet. Der Wert kann aber trotzdem genutzt werden, um zum Beispiel eine Außenbeleuchtung 30 min früher einzuschalten.
    Ein positiver Wert verschiebt den Einschaltpunkt nach vorne, ein negativer Wert verschiebt ihn zeitlich nach hinten.

- **Vorzeitiges Heiz-/Schaltende**
    Mit diesem Wert kann das Heiz-/Schaltende grundsätzlich vorverlegt werden.
    Es kann sinnvoll sein, das Heizen eines Raumes bereits 30 min vor dem Ende des Termins zu beenden oder die Außenbeleuchtung 30 min über das Ende eines Termins hinaus eingeschaltet zu lassen.
    Ein positiver Wert verschiebt den Ausschaltpunkt nach vorne, ein negativer Wert verschiebt ihn zeitlich nach hinten.

- **Faktor Heizkurve**
    Im Modus *Heizen* wird aus der eingestellten Heizkurve, der Außentemperatur und der aktuellen Raumtemperatur eine Vorheizzeit berechnet. Für Räume mit vielen Außenwänden oder einem trägen Heizsystem (Fußbodenheizung) kann es nützlich sein, die Vorheizzeit mit einem Faktor zu vergrößern. Für eine Fußbodenheizung kann der Faktor 3,5 eine gute Voreinstellung sein. Bei innen liegenden Räumen lässt sich die Vorheizzeit zum Beispiel mit dem Faktor 0,5 halbieren.
    Im Modus *Schalten* wird dieser Wert nicht verwendet.
    Erlaubt sind Werte zwischen 0,2 und 5. Das entspricht minimal 20 % und maximal dem Fünffachen der errechneten Vorheizzeit.

- **Minimale Vorheizzeit**
    Die minimale Vorheizzeit, schaltet die Heizung immer zu diesem Zeitpunkt ein. Selbst wenn die Vorheizzeit weiter gekürzt würde, weil die Istttemperatur zum Beispiel schon sehr nahe an der Wohlfühltemperatur liegt. Der Standard für die minimale Vorheizzeit ist 15min.

##### Modus

Der Modus legt fest, wie die Thermostate oder Aktoren des Raumes angesteuert werden.

![Auswahl des Modus](bilder/HKI-Modus.png)

Es stehen die folgenden Modis zur Verfügung:

- H = Heizen
    Dies ist der Standardmodus für den Heizkalender. Dieser wird benutzt um Thermostate oder Heizgruppen anzusteuern. In diesem Modus werden auch Vorheizzeiten berücksichtigt, die Anhand der Außentemperatur, der aktuellen Raumtemperatur und der Zieltemperatur berechnet werden.
    Für die Temperatursteuerung werden Thermostate oder Heizgruppen zugeordnet. In derselben Aktorenliste können auch boolesche CCU-Systemvariablen stehen.
- HS = Heizen+Schalten
    Dieser Modus ist ein spezieller Modus, der die Raumtemperatur aus einem Homematic-Sensorkanal oder einer CCU-Systemvariable vom Typ **Zahl** liest. Die nachfolgenden Einträge sind die Schaltobjekte. In diesem Modus werden auch Vorheizzeiten berücksichtigt, die Anhand der Außentemperatur, der aktuellen Raumtemperatur und der Zieltemperatur berechnet werden.
    Dieser Modus kann dazu verwendet werden, eine Heizung anzuschalten, deren Steuerung über ein eigenes Thermostat erfolgt. Dies kann eine z.B. Luftheizung sein. Ohne konfigurierte Temperaturquelle wird der höhere Wert aus Außen- und Grundtemperatur verwendet.
- S = Schalten
    In diesem Modus können Schaltaktoren und boolesche CCU-Systemvariablen gesteuert werden. Es gelten die festen Vor- und Nachlaufzeiten des Raums.
    Damit lässt sich zum Beispiel eine Außenbeleuchtung steuern oder ein CCU-Programm über eine Systemvariable auslösen.

##### Geräteauswahl (Thermostate/Sensoren/Schaltaktoren)

###### Modus Heizen

Im Modus **Heizen** bietet das Feld **Thermostat-Aktor/Kanal** Thermostate und Heizgruppen zur Auswahl an. Namen boolescher CCU-Systemvariablen können manuell eingegeben werden. Thermostate und Variablen werden durch Semikolon getrennt. Systemvariablen werden beim Einschalten auf **true** und beim Ausschalten auf **false** gesetzt.

Bei den Geräten ist es möglich mehrere Aktoren durch Semikolon getrennt anzugeben. Es ist aber dringend empfehlenswert mehrere Thermostate zu einem Raum in einer Heizgruppe zusammen zu fassen. Der Modus, dass hier mehrere Aktoren/Thermostate angegeben werden können wurde nur aus Gründen der Rückwärtskompatibilität erhalten.

Heizgruppen erleichtern die Verwaltung und reduzieren den Schaltaufwand.

![Zuordnung im Modus Heizen](bilder/HKI-HeizenAktoren.png)

###### Modus Schalten

Im Modus **Schalten** bietet das Feld **Schaltobjekte** Schaltaktoren mit einem Ein/Aus-Datenpunkt und boolesche CCU-Systemvariablen an. Mehrere Einträge werden durch Semikolon getrennt.

![Zuordnung im Modus Schalten](bilder/HKI-SchaltenAktoren.png)

Der Gerätetyp steht in diesem Fall immer auf *SW = Sonstiges*.

###### Modus Heizen+Schalten

Wähle im ersten Feld **Thermostat-Aktor/Kanal** (Qt **Temperaturquelle**) einen Homematic-Sensorkanal oder eine CCU-Systemvariable vom Typ **Zahl** aus. Bei einer Systemvariable muss ein externes Skript die gemessene Raumtemperatur regelmäßig in °C eintragen. Für einen Raum ohne Messung kannst du das Feld leer lassen.

Beim Testen und Speichern prüfen beide Installer auch manuell eingegebene Namen anhand der geladenen Temperaturquellen. Wenn du eine Quelle gerade erst auf der CCU angelegt hast, lies die CCU-Daten erneut ein. Über **Test...** lässt sich der gelesene Wert prüfen.

Im zweiten Feld **Schaltobjekte** kannst du Schaltaktoren oder boolesche Systemvariablen eintragen. Trenne mehrere Schaltobjekte durch Semikolon. Die Temperaturquelle darf nicht zugleich als Schaltobjekt eingetragen sein. In der Raumvariable steht die Temperaturquelle in Feld 6 und die Schaltobjekte folgen ab Feld 7.

![Zuordnung im Modus Heizen+Schalten](bilder/HKI-HeizenSchaltenAktoren.png)

Der Gerätetyp steht in diesem Fall immer auf *SW = Sonstiges*.

##### Gerätetyp

Der Gerätetyp wird benötigt um den entsprechenden Datenpunkt für die Steuerung eines Homematic Gerätes zu bestimmen. Dedr Gerätetyp wird nur im Modus Heizen benötigt. In allen anderen Fällen steht er auf *SW = Sonstiges*.

![Auswahl des Gerätetyps](bilder/HKI-GeräteTyp.png)

Wenn das Gerät ausgewählt wurde, wird wird der entsprechende Gerätetyp üblicherweise automatisch ermittelt und eingestellt.

Der Gerätetyp bestimmt, welcher Datenpunkt des Thermostates angesprochen wird. Die konkrete Kanalnummer legt der Administrator bei der Aktor-Zuordnung selbst fest (als Teil der Aktor-Adresse); die Spalte „Kanal" nennt den dabei üblichen Kanal. Die Kanalnummer ist nur in der CCU relevant; der Name des Datenpunktes ist entscheidend:

| Kennung | Kanal | Gerätetyp | Datenpunkt |
| :--- | :--- | :--- | :--- |
| `IP` | 1 | IP-Thermostate (z.B. BWTH_V1/V2, TRV-/V1–V4, WTH-/2\_V1) | `SET_POINT_TEMPERATURE` |
| `RT` | 4 | Klassik HM-CC-RT-DN | `SET_TEMPERATURE` |
| `TC` | 2 | Klassik HM-CC-TC | `SETPOINT` |
| `IT` | 2 | Klassik HM-TC-IT-WM-W-EU | `SET_TEMPERATURE` |
| `SW` | 1 (oder 1+2) | Schalt-Aktoren (z.B. HM-LC-Sw1-FM, HM-LC-Sw2-FM) | `STATE` |

##### Gerätetest

Wurde ein Gerät und der korrekte Gerätetyp ausgewählt, kann über den Schalter **Test...** geprüft werden ob die Datenpunkte angesprochen werden können.

Bei einem erfolgreichen Test werden aktuelle Raumtemperatur und eingestellte Solltemperatur bei einem Thermostat ermittelt.

![Gerätetest](bilder/HKI_Gerätetest.png)

Bei einem fehlgeschlagenem oder auch nur teilweise fehlgeschlagenem Test wird ein entsprechende Nachricht angezeigt, welcher Datenpunkt einen Fehler meldet.

![Fehler bei Gerätetest](bilder/HKI_GerätetestFehler.png)

### Eigenschaftsseite *Systemvariablen*

Auf der Eigenschaftsseite *Systemvariablen* werden alle aktuellen Systemvariablen angezeigt. In den Einstellungen verwendet die `HeizkalenderInstallation.exe` immer nur die reinen Raumnamen; intern in den Skripten werden Prefixe verwendet. So wird für jeden Raum der Prefix *HKG-Raum-* benutzt. Die Systemvariablen für die Räume müssen daher mit dem entsprechenden Prefix gesucht werden.

Auf dieser Seite können keine Änderungen direkt durchgeführt werden. Diese Seite dient zur Kontrolle der Änderungen, die das Installatinsprogramm vornimmt.

![Übersicht der Systemvariablen](bilder/HKI-Systemvariablen.png)

Es werden alle Systemvariablen mit ihrem Inhalt angezeigt, außerdem der Status, ob die Variable verändert wurde. Alle Änderungen in den Einstellungen, den Raumparametern und den Kalenderzuordnungen führen letztlich dazu, dass Systemvariablen angepasst werden. Änderungen an den Raumeinstellungen lassen sich daher sofort in den Änderungen der entsprechenden Systemvariablen nachverfolgen.

Durch einen Doppelklick auf eine Systemvariable oder auf den Schalter **Änderungen...** können Sie die Änderungen kontrollieren, die durch das Speichern der Daten durchgeführt werden.

#### Änderungsinformationen zu einer Systemvariablen

Dieser Dialog zeigt den aktuellen Status einer Systemvariablen: die interne ID, den Typ und den Namen sowie den alten und den neuen Inhalt. Außerdem werden der Status (Geändert/Unverändert) und die Angabe angezeigt, ob die Variable im Systemprotokoll protokolliert wird.

![Änderungsinformationen der Systemvariablen](bilder/HKI-SystemvariablenÄnderungen.png)

## Speichern der Einstellungen

Die Einstellungen werden gespeichert, indem Sie im Hauptdialog auf den Schalter **OK** klicken.

Änderungen werden jedoch nicht vorgenommen, solange diese durch den Nutzer nicht kontrolliert wurden.

- Sind Programme vorhanden, die aktualisiert oder installiert werden müssen wird automatisch auf die Änderungen hingewiesen, wenn die *Eigenschaftsseite Programme/Skripte* bisher nicht kontrolliert wurde.
    ![Geänderte Programme](bilder/HKI-ProgrammeGeändert.png)
    Nach Betätigen des **OK**-Schalters wird die Eigenschaftsseite zur Kontrolle aufgerufen.

- Wurden neue Räume eingelesen und die *Eigenschaftsseite Kalenderzuordnung* bisher nicht kontrolliert, wird auf die Änderungen hingewiesen um eine Kontrolle zu ermöglichen.
    ![Geänderte Raumliste](bilder/HKI-RaumListeGeändert.png)
    Nach Betätigen des **OK**-Schalters wird die Eigenschaftsseite zur Kontrolle aufgerufen.

- Wurden Systemvariablen geändert oder angepasst und die *Eigenschaftsseite Systemvariablen* bisher nicht kontrolliert, wird auf die Änderungen hingewiesen um eine Kontrolle zu ermöglichen.
    ![Geänderte Systemvariablen](bilder/HKI-SystemvariablenGeändert.png)
    Nach Betätigen des **OK**-Schalters wird die Eigenschaftsseite zur Kontrolle aufgerufen.

**Wurden alle Einstellungen kontrolliert erfolgt vor dem Update der CCU die folgende Frage:**
![Änderungen speichern](bilder/HKI-ÄnderungenSpeichern2.png)

Wird diese Frage mit **Ja** beantwortet, erfolgt ein Update der CCU.
Beachten Sie, dass viele der Änderungen, insbesondere bei Änderungen der Kalenderquelle oder dem Aktualisieren der Raumliste, nicht rückgängig gemacht werden können.
Halten Sie aus diesem Grund immer ein aktuelles Backup bereit.

Wird die Frage mit **Nein** beantwortet kehrt man in das Installationsprogramm zurück und kann weitere Korrekturen oder Änderungen vornehmen. Es werden keine Daten an die CCU übermittelt.

**Wenn die Daten erfolgreich gespeichert werden wird dies durch die folgende Meldung bestätigt.**
![Änderungen gespeichert](bilder/HKI_Gespeichert.png)

**Wird nun der **OK**-Schalter betätigt wird die `HeizkalenderInstallation.exe` automatisch beendet.**

**Um weitere Änderungen vorzunehmen, starten Sie den Installer erneut.**

### Abbrechen der Installation

Wird versucht das Programm durch Anklicken von **Abbrechen** zu beenden und wurden Änderungen vorgenommen oder stehen Aktualisierungen/Updates für Programme oder Skripte an, dann erfolgt immer die Frage, ob das Programm dennoch beendet werden soll.

![Rückfrage beim Abbrechen](bilder/HKI-ÄnderungenSpeichern.png)

Wird diese Frage mit **Ja** beantwortet gehen alle Änderungen verloren und das Installationsprogramm wird beendet.

Wird die Frage mit **Nein** beantwortet, kann man weiterhin Änderungen vornehmen. Das Programm wird nicht verlassen.

## Logdateien der `HeizkalenderInstallation.exe`

Die folgenden Log-Dateien werden bei Programmstart direkt erzeugt. Sie dienen keinem internen technische Zweck und können bei der Fehlerursache und beim evtl. Korrekturen oder Fehlerbehebungen helfen.

Der Installer schreibt die Protokolle ins temporäre Verzeichnis. Unter Linux ist das in der Regel `/tmp`, unter Windows `%TMP%`.
Unter Windows können Sie `%TMP%` direkt in die Adressleiste des Explorers eingeben.

### Folgenden Logdateien werden beim Start des Installatinsprogramms erzeugt

- `HeizkalenderInstallation_Devices.log`
    Diese Datei enthält eine Liste der auf der CCU installierten Geräte. Für jedes Gerät wird eine Ausgabezeile erzeugt.
- `HeizkalenderInstallation_Programs.log`
    Alle installierten Programme werden heruntergeladen und in dieser Protokolldatei gespeichert. Für jedes Gerät wird eine Ausgabezeile erzeugt. Zeilenschaltungen innerhalb des Programms werden durch ein %0A ersetzt. Auch bestimmte Sonderzeichen werden auf diese Weise substituiert.
- `HeizkalenderInstallation_SysVars.log`
    Bei Programmstart werden alle Systemvariablen, deren Inhalt und Typ in dieser Datei ausgegeben.
- `HeizkalenderInstallation_Program_<name>.log`
    Diese Dateien werden nur ausgegeben, wenn die Option *-export* beim Programmstart angegeben wird. Hierbei wird für jedes Programm in der CCU der Skript-Code ausgegeben. (Sofern vorhanden)

### Folgenden Logdateien werden beim Beenden des Installatinsprogramms erzeugt, wenn die CCU aktualisiert wird

- `HeizkalenderInstallation_update.log`
    Alle Änderungen, die der Installer per Skript an der CCU vornimmt werden in diesem Update-Protokoll verzeichnet. Sollte es zu Problemen bei einem Update kommen, kann man über diese Datei nachvollziehen welche Änderungen das Installationsprogramm über das Skript-Interface durchgeführt hat.

## Remote-Zugriff mit der `HeizkalenderInstallation.exe`

Für den Fernzugriff auf die Homematic-Zentrale können unterschiedliche VPN-basierte Lösungen eingesetzt werden, beispielsweise **Tailscale** und **WireGuard** für den direkten Netzwerkzugriff oder **CloudMatic Connect** für den herstellerspezifischen Fernzugriff auf die CCU.

Siehe [Remote-Zugriff](../heizkalender/remote-zugriff.md).
