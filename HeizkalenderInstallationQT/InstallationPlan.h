// Heizkalender-Installer
// Copyright (C) 2026 Martin Richter (xMRi-Software) - heizkalender@m-ri.de
//
// Dieses Programm ist freie Software: Sie können es unter den Bedingungen
// der GNU General Public License, wie von der Free Software Foundation
// veröffentlicht, weitergeben und/oder modifizieren, entweder gemäß
// Version 3 der Lizenz oder (nach Ihrer Wahl) jeder späteren Version.
//
// Dieses Programm wird in der Hoffnung verteilt, dass es nützlich ist,
// jedoch OHNE JEDE GEWÄHRLEISTUNG; sogar ohne die implizite Gewährleistung
// der MARKTFÄHIGKEIT oder EIGNUNG FÜR EINEN BESTIMMTEN ZWECK.
// Weitere Details finden Sie in der GNU General Public License.
//
// Sie sollten eine Kopie der GNU General Public License zusammen mit
// diesem Programm erhalten haben. Falls nicht, siehe
// <https://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <QtCore>

// Der vollständige Objektname ist der Schlüssel. Die Spalten entsprechen den ReGa-Abfragen.
// SysVars.hsc   [0] ID, [1] Name, [2] Wert, [3] Beschreibung, [4] Typ, [5] Untertyp,
//               [6] Protokollierung, [7] Sichtbarkeit. Die Vorlage kann [8] Attribute ergänzen.
// Programs.hsc  [0] ID, [1] Name, [2] Beschreibung, [3] aktiv, [4] Skripttext.
using Snapshot = QMap<QString, QStringList>;

// Aus demselben Vergleich entstehen die Änderungsliste für den Benutzer, das ReGa-Skript
// für die CCU und der erwartete Datenbestand für die Simulation.
struct InstallationPlan
{
	QStringList changes;
	QString script;
	Snapshot programs;
	Snapshot variables;
	QStringList newerPrograms;
	bool programsSkipped = false;
	bool programChanges = false;
};

// Auswahl auf den Dialogseiten und vorgemerkte Namensänderungen für den nächsten Abgleich.
struct InstallationOptions
{
	QString directory, prefix, mode;
	bool force = false;
	bool skipPrograms = false;
	// Ursprünglicher Raumname auf der CCU und neuer Name. Ein leeres Ziel bedeutet Löschen.
	QMap<QString, QString> roomChanges;
	// Bei älteren Installationen haben einzelne Systemvariablen noch die früheren Namen.
	QMap<QString, QString> renamedVariables;
};

QString regaString(QString text);

// Externe Pflichtskripte mit ihrem jüngsten Stand. Bei Lesefehlern enthält error die Diagnose.
struct ScriptPackage
{
	QDate newest;
	QMap<QString, QString> scripts;
	QString error;
};

ScriptPackage readScriptPackage(QString const& directory);
QString scriptMode(QString const& script);
bool matchesProgram(QString const& name, QString const& prefix);

// Entscheidung für ein Programm. Replace legt das Objekt neu an, Update tauscht den Skripttext aus.
struct ProgramUpdate
{
	enum Action
	{
		Ignore,
		Keep,
		Install,
		Replace,
		Update
	};

	Action action = Ignore;
	QDate installed, available;
	QString code, error;
};

QMap<QString, ProgramUpdate> programUpdates(InstallationOptions const& options, Snapshot const& programs,
											QStringList* newer = nullptr, QString* error = nullptr);
bool matchesCalendarMode(QString const& name, QString const& mode);

Snapshot variableDefaults(InstallationOptions const& options);
QString buildInstallationPlan(InstallationOptions const& options, Snapshot const& programs, Snapshot const& variables,
							  Snapshot const& desired, InstallationPlan& plan);
