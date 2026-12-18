# KI-Arbeitsregeln für den HomeMatic-Heizungskalender

## Arbeitsweise

- Kommuniziere und dokumentiere auf Deutsch. Verwende Deutsch auch für Commit- und PR-Texte.
- Prüfe vor Änderungen den aktuellen Branch und den Arbeitsstand mit `git status`. Erhalte vorhandene Änderungen und beschränke Dich auf den Auftrag.
- Führe niemals einen Commit ohne ausdrückliche Erlaubnis aus. Eine ausdrückliche Commit-Anweisung genügt. Frage dann nicht erneut nach. Der Auftrag, einen Commit-Text zu erstellen, erlaubt keinen Commit.
- Pushe Änderungen, erstelle Pull Requests und veröffentliche Releases nur auf ausdrücklichen Auftrag.
- Das Repository ist öffentlich. Übernimm keine persönlichen oder vertraulichen Daten, Zugangsdaten, privaten Kalenderlinks oder realen Installationsdaten. Verwende fiktive Beispiele.

## Projektgedächtnis

Lies zu Beginn einer Aufgabe die folgenden Dateien, soweit vorhanden.

- `.ai/ARCHITECTURE.md` beschreibt Abhängigkeiten und begründet dauerhafte technische Entscheidungen. Aktualisiere sie, wenn sich Schnittstellen, Abhängigkeiten oder Entscheidungen ändern.
- `.ai/PROGRESS.md` hält laufende Arbeiten, offene Entscheidungen, ausstehende Tests und nächste Schritte fest. Aktualisiere sie zum Abschluss, wenn sich der Stand ändert. Entferne erledigte Punkte und verweise bei Bedarf auf öffentliche Issues oder Commits.

Beachte den erlaubten Änderungsumfang. Lege fehlende Dateien nur auf Auftrag an. Halte das Projektgedächtnis knapp, verlinke vorhandene Dokumentation und vermeide Sitzungsprotokolle sowie eine zweite Änderungshistorie.

## Technische Orientierung

Lies vor Änderungen die einschlägigen Abschnitte der [Beitragsrichtlinien](CONTRIBUTING.md) und der jeweiligen Entwicklerdokumentation.

- **CCU-Skripte** – [Architektur und HSC-Syntax](docs/heizkalender/entwickler.md) und [Skriptreferenz](docs/skripte/readme.md). Klammere zusammengesetzte HSC-Ausdrücke ausdrücklich. Verlasse Dich nicht auf die aus C++ bekannte Operatorrangfolge.
- **Installer** – [MFC und Qt](docs/heizkalender-installation/entwickler.md). Prüfe gemeinsame Funktionen in beiden Implementierungen. Der manuelle Ressourcenabgleich über `SyncResources.ps1` kopiert von MFC nach Qt. Prüfe vor dem Kopieren mit `-WhatIf`, welche Dateien ersetzt würden.
- **Add-on** – [Entwicklerdokumentation](docs/addon/entwickler.md) und [verbindliche Entwicklungsstandards](docs/addon/development-standards.md). Beachte besonders Tcl 8.2 und die Zeichenkodierung der CCU.
- **Build und Release** – [Buildverfahren, Tests und Veröffentlichung](docs/build-release.md). Beachte, dass lokale Builds versionierte Dateien in `Skripte/` ersetzen können.

## Änderungen und Prüfung

- Bewahre den vorhandenen Programmierstil, die Dateikodierung einschließlich BOM, die Zeilenenden und die Einrückung.
- Prüfe bei Änderungen an Systemvariablen oder Datenformaten alle Erzeuger und Leser. Berücksichtige Init-Skripte, betroffene Skriptvarianten, beide Installer samt Ressourcen, Add-on, Diagnosewerkzeuge und Tests.
- Achte auf Präfixe, Feldreihenfolge, leere Felder und die Kompatibilität mit bestehenden Installationen. Erhalte beim Aktualisieren von Raumvariablen den aktuellen Laufzeitstatus.
- Pflege bei inhaltlichen Skriptänderungen den Datumsstand und die Änderungshistorie im Dateikopf. Prüfe bei Installer- und Add-on-Änderungen die jeweiligen Versionsangaben.
- Aktualisiere die betroffene Dokumentation an ihrer maßgeblichen Stelle. Ergänze [CHANGELOG.md](CHANGELOG.md) unter dem passenden Datum und der passenden Kategorie mit dem üblichen Komponentenpräfix, etwa `HeizkalenderInstallation:`.
- Führe passende Tests gemäß den Anleitungen in `Tests/` und der Entwicklerdokumentation aus. Prüfe Änderungen an der MkDocs-Dokumentation mit `mkdocs build --strict`. Unterscheide Simulationen von Tests auf einer CCU.
- Kontrolliere abschließend den Diff und den Git-Status. Nenne durchgeführte Prüfungen, Ergebnisse und noch offene Tests.

## Commit- und PR-Texte

- Verwende für Commit-Titel `typ(bereich): kurze deutsche Beschreibung`, etwa `fix(installer): Raumstatus beim Aktualisieren erhalten`.
- Erläutere im Commit-Text bei Bedarf Anlass, wesentliche Änderungen und Teststand.
- Orientiere Dich bei Pull Requests an der [PR-Vorlage](.github/pull_request_template.md).
