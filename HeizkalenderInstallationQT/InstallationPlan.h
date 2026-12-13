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

#include "Data.h"

// Aus demselben Vergleich entstehen die Änderungsliste für den Benutzer, das ReGa-Skript
// für die CCU und der erwartete Datenbestand für die Simulation.
struct InstallationPlan
{
	struct Change
	{
		QString action;
		QString variableName;
	};
	QList<Change> changes;
	QString script;
	CListPrograms programs;
	CListSystemVariables variables;
	QStringList newerPrograms;
	bool programsSkipped = false;

	void addChange(QString const& action, QString const& variableName = {});
	QString details() const;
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

// Gemeinsame Grenzen für die Eingabefelder und die Prüfung vor dem Schreiben.
struct SettingRange
{
	double minimum, maximum, step;
	int decimals;
};
inline constexpr SettingRange temperatureRange{0, 30, 0.1, 1};
inline constexpr SettingRange adjustmentRange{0.3, 1, 0.1, 1};
inline constexpr SettingRange horizonRange{0, 1380, 30, 0};
inline constexpr SettingRange curveRange{0, 1440, 1, 0};

QString CheckSettings(CListSystemVariables const& vars, QString const& prefix);
QString CheckResources(QString const& list);
QString ApplyResources(QString const& list, InstallationOptions& options, CListSystemVariables& desired);
QStringList CalendarConflicts(CListSystemVariables const& vars, QString const& prefix, QString const& mode);
QString regaString(QString text);
QString installedMode(QString const& script, CListSystemVariables const& variables, QString const& prefix);
QString AnalyseLoadedData(InstallationOptions& options, CListSystemVariables const& variables,
						  CListPrograms const& programs);
void UpdateSystemVariables(InstallationOptions const& options, CListSystemVariables const& variables,
						   CListSystemVariables& desired);
QStringList AnalyseRoomData(InstallationOptions& options, CListSystemVariables& desired);
int ReadResources(QMap<int, QString> const& resources, InstallationOptions const& options,
				  CListSystemVariables& desired);

// Externe Pflichtskripte mit ihrem jüngsten Stand. Bei Lesefehlern enthält error die Diagnose.
struct ScriptPackage
{
	QDate newest;
	QMap<QString, QString> scripts, tools;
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

QMap<QString, ProgramUpdate> UpdatePrograms(InstallationOptions const& options, CListPrograms const& programs,
											QStringList* newer = nullptr, QString* error = nullptr);
bool matchesCalendarMode(QString const& name, QString const& mode);

CListSystemVariables variableDefaults(InstallationOptions const& options);
QString buildInstallationPlan(InstallationOptions const& options, CListPrograms const& programs,
							  CListSystemVariables const& variables, CListSystemVariables const& desired,
							  InstallationPlan& plan);
