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

#include "InstallationPlan.h"
#include <cmath>

// Neue Dateien als UTF-8 lesen und bei ungültigen Zeichen auf das frühere Latin-1 zurückgreifen.
static QString decoded(QByteArray const& bytes)
{
	QStringDecoder decoder(QStringDecoder::Utf8);
	QString text = decoder.decode(bytes);
	return decoder.hasError() ? QString::fromLatin1(bytes) : text;
}

// Text für einen ReGa-Ausdruck maskieren und in Anführungszeichen einschließen.
QString regaString(QString text)
{
	text.replace("\\", "\\\\")
		.replace("\r\n", "\n")
		.replace("\n", "\\n")
		.replace("\r", "\\r")
		.replace("\t", "\\t")
		.replace("\"", "\\\"")
		.replace("'", "\\'");
	return '"' + text + '"';
}

// Aus dem Variablennamen ohne Installationspräfix die zugehörige Kalenderquelle ableiten.
static QString requiredMode(QString const& name)
{
	if (name.startsWith("HK1-CT-"))
		return "ChurchTools";
	if (name.startsWith("HK1-CD-"))
		return "ChurchDesk";
	if (name.startsWith("HK1-GK-"))
		return "Google";
	if (name == "HK1-ICS-Url")
		return "iCal";
	return {};
}

// Ein leerer Filter passt immer. Beide ChurchDesk-Varianten verwenden dieselben CD-Variablen.
bool matchesCalendarMode(QString const& name, QString const& mode)
{
	return mode.startsWith(requiredMode(name));
}

// Die tabulatorgetrennten Vorgaben in das Format von SysVars.hsc umsetzen.
// Die ID 0 kennzeichnet eine Variable, die noch keine Objekt-ID von der CCU hat.
Snapshot variableDefaults(InstallationOptions const& options)
{
	QFile file(":/installer/SYSVARS-InitValues.txt");
	Snapshot result;
	if (!file.open(QIODevice::ReadOnly))
		return result;
	for (QString line : QString::fromLatin1(file.readAll()).split('\n'))
	{
		line.remove('\r');
		auto fields = line.split('\t');
		if (fields.size() < 8 || line.startsWith('#'))
			continue;
		if (!matchesCalendarMode(fields[1], options.mode))
			continue;
		fields[0] = "0";
		fields[1].prepend(options.prefix);
		QMap<QString, QString> const types{{"ivtString", "20"},   {"ivtFloat", "4"},   {"ivtBinary", "2"},
										   {"istChar8859", "11"}, {"istGeneric", "0"}, {"istBool", "2"},
										   {"istAlarm", "6"}};
		fields[4] = types.value(fields[4]);
		fields[5] = types.value(fields[5]);
		result.insert(fields[1], fields);
	}
	return result;
}

// Das Datum hinter „Stand“ lesen. Ohne gültiges Datum ist kein Versionsvergleich möglich.
static QDate revision(QString const& script)
{
	static QRegularExpression const date(R"(Stand:\s*(\d{1,2})\.(\d{1,2})\.(\d{4}))",
										 QRegularExpression::CaseInsensitiveOption);
	auto const m = date.match(script);
	return QDate(m.captured(3).toInt(), m.captured(2).toInt(), m.captured(1).toInt());
}

// An der Überschrift von Skript 1 die Kalenderquelle und ggf. die ChurchDesk-Variante erkennen.
QString scriptMode(QString const& script)
{
	QString title = script.trimmed().section('\n', 0, 0).toLower();
	if (title.contains("churchdesk"))
	{
		if (title.contains("ical"))
			return "ChurchDeskiCal";
		if (title.contains("api"))
			return "ChurchDeskAPI";
		return {};
	}
	if (title.contains("churchtools"))
		return "ChurchTools";
	if (title.contains("google"))
		return "Google";
	if (title.contains("ical"))
		return "iCal";
	return {};
}

// Diese Skripte werden unabhängig von der gewählten Kalenderquelle benötigt.
static QStringList commonScripts()
{
	return {"HK-Skript 2", "HK-Skript 3", "HK-Außentemperatur-Open-Meteo", "HK-Heizkurvenkontrolle",
			"HK-Systemprotokoll sichern"};
}

// Im angegebenen Ordner auch alle Varianten von Skript 1 prüfen, damit ein späterer Wechsel möglich ist.
ScriptPackage readScriptPackage(QString const& directory)
{
	ScriptPackage result;
	QDir const dir(directory.trimmed());
	if (directory.trimmed().isEmpty() || !dir.exists())
	{
		result.error = "Skriptverzeichnis fehlt oder ist nicht erreichbar.\n" + directory;
		return result;
	}
	QStringList missing, invalid;
	auto scripts = commonScripts();
	for (QString mode : {"ChurchDeskAPI", "ChurchDeskiCal", "ChurchTools", "Google", "iCal"})
		scripts.append("HK-Skript 1_" + mode);
	for (auto const& name : scripts)
	{
		QFile file(dir.filePath(name + ".hsc"));
		if (!file.open(QIODevice::ReadOnly))
		{
			missing << name + ".hsc";
			continue;
		}
		auto const code = decoded(file.readAll()).replace("\r\n", "\n");
		auto const date = revision(code);
		if (file.error() != QFile::NoError || code.section('\n', 0, 0).trimmed().isEmpty() || !date.isValid() ||
			(name != "HK-Systemprotokoll sichern" && !code.contains("string vrp=\"\";")))
		{
			invalid << name + ".hsc";
			continue;
		}
		result.scripts.insert(name, code);
		result.newest = qMax(result.newest, date);
	}
	if (!missing.isEmpty() || !invalid.isEmpty())
	{
		result.newest = {};
		result.error = "Skriptverzeichnis: " + dir.absolutePath();
		if (!missing.isEmpty())
			result.error += "\n\nFehlende oder nicht lesbare Skripte:\n" + missing.join('\n');
		if (!invalid.isEmpty())
			result.error +=
				"\n\nUngültige Skripte (erste Zeile, Stand oder Präfixdeklaration prüfen):\n" + invalid.join('\n');
	}
	return result;
}

// Neben den Programmen dieser Installation auch gemeinsam genutzte Programme mit Tool- anzeigen.
bool matchesProgram(QString const& name, QString const& prefix)
{
	return name.startsWith(prefix + "HK-") || name.startsWith(prefix + "Tool-") || name.startsWith("Tool-");
}

// Für Programmliste und Installation dieselbe Entscheidung über Neuinstallation und Update treffen.
// Über newer erhält der Dialog die Programme, deren Stand auf der CCU neuer ist.
QMap<QString, ProgramUpdate> programUpdates(InstallationOptions const& options, Snapshot const& programs,
											QStringList* newer, QString* error)
{
	QMap<QString, ProgramUpdate> result;
	auto const package = readScriptPackage(options.directory);
	if (error)
		*error = package.error;
	if (newer)
		newer->clear();
	if (!package.error.isEmpty())
		return {};
	QStringList downgrades;
	QDir directory(options.directory);
	auto files = commonScripts();
	if (!options.mode.isEmpty())
		files.prepend("HK-Skript 1_" + options.mode);
	auto const required = files;
	for (auto it = programs.cbegin(); it != programs.cend(); ++it)
	{
		if (!matchesProgram(it.key(), options.prefix))
			continue;
		result[it.key()].installed = revision(it.value().value(4));
		// Globale Tools bei einer Installation mit Präfix nur anzeigen.
		if (!it.key().startsWith(options.prefix + "Tool-"))
			continue;
		auto const name = it.key().mid(options.prefix.size());
		if (name.contains('/') || name.contains('\\'))
			continue;
		if (directory.exists(name + ".hsc"))
			files.append(name);
	}
	for (QString const& fileName : files)
	{
		QString const base = fileName.startsWith("HK-Skript 1_") ? "HK-Skript 1" : fileName;
		QString const name = options.prefix + base;
		auto& update = result[name];
		bool const mandatory = required.contains(fileName);
		if (mandatory)
			update.code = package.scripts.value(fileName);
		else
		{
			QFile file(directory.filePath(fileName + ".hsc"));
			if (!file.open(QIODevice::ReadOnly))
				continue;
			update.code = decoded(file.readAll()).replace("\r\n", "\n");
		}
		update.available = revision(update.code);
		if (!update.available.isValid())
		{
			if (mandatory)
				update.error = "Skript ohne gültigen Stand: " + fileName;
			continue;
		}
		auto const installed = programs.value(name).value(4);
		auto const currentMode = scriptMode(installed);
		// Bei einem Wechsel der Kalenderquelle muss Skript 1 auch bei gleichem Datum ausgetauscht werden.
		bool const changedMode = base == "HK-Skript 1" && currentMode != options.mode;
		auto const installedVariant = revision(package.scripts.value("HK-Skript 1_" + currentMode));
		if (update.installed > update.available || update.installed > package.newest ||
			(changedMode && installedVariant.isValid() && update.installed > installedVariant))
			downgrades << name + " (" + update.installed.toString("dd.MM.yyyy") + ")";
		bool const recognized = update.installed.isValid() && !installed.section('\n', 0, 0).trimmed().isEmpty();
		if (!mandatory && !recognized)
			continue;
		if (!options.force && !changedMode && recognized && update.installed >= update.available)
		{
			update.action = ProgramUpdate::Keep;
			continue;
		}
		if (!programs.contains(name))
			update.action = ProgramUpdate::Install;
		else if (!recognized)
			update.action = ProgramUpdate::Replace;
		else
			update.action = ProgramUpdate::Update;
	}
	if (newer)
		*newer = downgrades;
	// Ein drohendes Downgrade sperrt alle Programmänderungen, bis der Benutzer das Update erzwingt.
	if (!options.force && (options.skipPrograms || !downgrades.isEmpty()))
		for (auto& update : result)
			update.action = ProgramUpdate::Ignore;
	return result;
}

// Für jedes zu ändernde Programm den externen Skripttext in die passende ReGa-Vorlage einsetzen.
static QString planPrograms(InstallationOptions const& options, InstallationPlan& plan)
{
	QString error;
	auto const updates = programUpdates(options, plan.programs, &plan.newerPrograms, &error);
	if (!error.isEmpty())
		return error;
	plan.programsSkipped = !options.force && (options.skipPrograms || !plan.newerPrograms.isEmpty());
	for (auto it = updates.cbegin(); it != updates.cend(); ++it)
	{
		auto const& update = it.value();
		if (!update.error.isEmpty())
			return update.error;
		if (update.action == ProgramUpdate::Ignore || update.action == ProgramUpdate::Keep)
			continue;
		QString const name = it.key();
		QString const base = name.mid(options.prefix.size());
		auto const existing = plan.programs.value(name);
		QString code = update.code;
		// Die mitgelieferten UTF-8-Skripte verwenden Gedankenstriche in Kommentarzeilen.
		static QRegularExpression const commentLine(R"(^\s*!//)");
		QStringList lines = code.split('\n');
		for (auto& line : lines)
			if (line.contains(QChar(0x2014)) && commentLine.match(line).hasMatch())
				line.replace(QChar(0x2014), '-');
		code = lines.join('\n');
		code.replace("string vrp=\"\";", "string vrp=" + regaString(options.prefix) + ";");
		// Zum Anlegen werden auch die Auslöser benötigt. Beim Update bleibt das vorhandene Programm erhalten.
		bool const recreate = update.action != ProgramUpdate::Update;
		QFile tmpl(recreate ? ":/installer/Create_" + base + ".hsc" : ":/UpdateProgram.hsc");
		if (!tmpl.open(QIODevice::ReadOnly))
			return "Programmvorlage fehlt: " + tmpl.fileName();
		QString statement = decoded(tmpl.readAll());
		int const id = existing.value(0).toInt();
		if (!existing.isEmpty() && id <= 0)
			return "Ungültige Programm-ID: " + name;
		statement.replace("%1%", QString::number(id));
		if (recreate)
			statement.replace("%2%", regaString(options.prefix).sliced(1, regaString(options.prefix).size() - 2));
		QString const literal = regaString(code);
		statement.replace(recreate ? "%3%" : "%2%", literal.mid(1, literal.size() - 2));
		plan.script += statement + '\n';
		plan.programChanges = true;
		plan.changes << (update.action == ProgramUpdate::Replace ? "Programm löschen und neu anlegen: "
						 : recreate                              ? "Programm anlegen: "
																 : "Programm aktualisieren: ") +
							name;
		plan.programs[name] = {QString::number(id), name, existing.value(2), existing.value(3, "true"), code};
	}
	return {};
}

// Den eingelesenen Bestand mit den gewünschten Werten vergleichen und alle Befehle sammeln.
// Hier erfolgt noch kein Zugriff auf die CCU. Ein leerer Rückgabewert bedeutet, dass die Prüfung gelang.
QString buildInstallationPlan(InstallationOptions const& options, Snapshot const& programs, Snapshot const& variables,
							  Snapshot const& desired, InstallationPlan& plan)
{
	plan = {};
	plan.variables = variables;
	plan.programs = programs;
	if (options.mode.isEmpty())
		return "Bitte eine Kalenderquelle auswählen.";
	QString error = planPrograms(options, plan);
	if (!error.isEmpty())
		return error;
	auto const defaults = variableDefaults(options);
	if (defaults.isEmpty())
		return "Die Vorlagen für Systemvariablen fehlen.";
	auto const roomPrefix = options.prefix + "HKG-Raum-";
	for (auto it = options.renamedVariables.cbegin(); it != options.renamedVariables.cend(); ++it)
	{
		auto row = variables.value(it.key());
		int const id = row.value(0).toInt();
		if (id <= 0 || variables.contains(it.value()))
			return "Ungültige Umbenennung: " + it.key();
		if (!defaults.contains(it.value()))
			continue;
		plan.script +=
			QString("dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1).Name(").arg(id) + regaString(it.value()) + ");\n";
		plan.changes << "Variable umbenennen: " + it.key() + " → " + it.value();
		row[1] = it.value();
		plan.variables.remove(it.key());
		plan.variables.insert(row[1], row);
	}

	// Vorgemerkte Raumänderungen über die ursprüngliche Objekt-ID ausführen, bevor die Werte verglichen werden.
	for (auto it = options.roomChanges.cbegin(); it != options.roomChanges.cend(); ++it)
	{
		auto const old = variables.value(it.key());
		int const id = old.value(0).toInt();
		if (!it.key().startsWith(roomPrefix) || id <= 0 || desired.contains(it.key()))
			return "Ungültiger Raum: " + it.key();
		auto const name = it.value();
		if (name.isEmpty())
		{
			plan.script +=
				QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
			plan.changes << "Raum löschen: " + it.key();
		}
		else
		{
			if (!name.startsWith(roomPrefix) || variables.contains(name) || desired.value(name).value(0) != old[0])
				return "Ungültiger neuer Raumname: " + name;
			plan.script +=
				QString("dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1).Name(").arg(id) + regaString(name) + ");\n";
			plan.changes << "Raum umbenennen: " + it.key() + " → " + name;
			auto renamed = old;
			renamed[1] = name;
			plan.variables.insert(name, renamed);
		}
		plan.variables.remove(it.key());
	}

	// Beim Wechsel der Kalenderquelle die Variablen der bisherigen Quelle zum Löschen vormerken.
	for (auto it = variables.cbegin(); it != variables.cend(); ++it)
	{
		if (!it.key().startsWith(options.prefix))
			continue;
		if (!plan.variables.contains(it.key()))
			continue;
		if (matchesCalendarMode(it.key().mid(options.prefix.size()), options.mode))
			continue;
		int const id = it.value().value(0).toInt();
		if (id <= 0)
			return "Ungültige Variablen-ID: " + it.key();
		plan.script += QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
		plan.changes << "Variable der bisherigen Kalenderquelle löschen: " + it.key();
		plan.variables.remove(it.key());
	}

	// Nur bekannte Vorgaben und Raumvariablen bearbeiten. Ein Typwechsel erfordert eine Neuanlage.
	for (auto it = desired.cbegin(); it != desired.cend(); ++it)
	{
		if (!matchesCalendarMode(it.key().mid(options.prefix.size()), options.mode))
			continue;
		auto const& v = it.value();
		auto const old = plan.variables.value(it.key());
		bool const room = it.key().startsWith(options.prefix + "HKG-Raum-");
		if (v.size() < 8 || (!defaults.contains(it.key()) && !room))
			continue;
		bool const replace = !old.isEmpty() && (old.value(4) != v[4] || old.value(5) != v[5]);
		bool const fresh = old.isEmpty() || replace;
		auto value = v[2];
		if (old == v)
			continue;
		if (v[4] == "20")
			value = regaString(value);
		else if (v[4] == "2")
		{
			if (value == "0")
				value = "false";
			if (value == "1")
				value = "true";
			if (value != "true" && value != "false")
				return "Ungültiger Wahrheitswert: " + it.key();
		}
		else
		{
			bool ok;
			double const n = value.toDouble(&ok);
			if (!ok || !std::isfinite(n))
				return "Ungültiger Zahlenwert: " + it.key();
			value = QString::number(n, 'g', 15);
		}
		if (fresh)
		{
			if (replace)
			{
				int const id = old.value(0).toInt();
				if (id <= 0)
					return "Ungültige Variablen-ID: " + it.key();
				plan.script +=
					QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
			}
			plan.script += "object oSV = dom.CreateObject(" + QString(v[5] == "6" ? "OT_ALARMDP" : "OT_VARDP") +
						   ");\n"
						   "dom.GetObject(ID_SYSTEM_VARIABLES).Add(oSV.ID());\n";
			plan.script += "oSV.Name(" + regaString(v[1]) + ");\noSV.DPInfo(" + regaString(v[3]) + ");\n";
			plan.script +=
				QString(
					"oSV.ValueType(%1);\noSV.ValueSubType(%2);\noSV.DPArchive(%3);\noSV.Visible(%4);\noSV.Internal(false);\n")
					.arg(v[4], v[5], v[6], v[7]);
			QMap<QString, QString> const methods{{"unit", "ValueUnit"},
												 {"min", "ValueMin"},
												 {"max", "ValueMax"},
												 {"true", "ValueName1"},
												 {"false", "ValueName0"}};
			for (auto const& attr : v.value(8).split(';', Qt::SkipEmptyParts))
			{
				auto const key = attr.section('=', 0, 0);
				auto const val = attr.section('=', 1);
				if (methods.contains(key))
					plan.script +=
						"oSV." + methods[key] + "(" +
						((key == "min" || key == "max") ? QString::number(val.toDouble()) : regaString(val)) + ");\n";
			}
			if (v[5] == "6")
				plan.script += "oSV.AlSetBinaryCondition();\noSV.AlType(atSystem);\noSV.AlArm(true);\n";
		}
		else
		{
			int const id = old.value(0).toInt();
			if (id <= 0)
				return "Ungültige Variablen-ID: " + it.key();
			plan.script += QString("object oSV = dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1);\n").arg(id);
			if (v[5] != "6" && old.value(3) != v[3])
				plan.script += "oSV.DPInfo(" + regaString(v[3]) + ");\n";
			if (old.value(7) != v[7] && v[7] == "false")
				plan.script += "oSV.Visible(false);\n";
		}
		if (fresh || (old.value(2) != v[2] && v[5] != "6"))
		{
			if (!fresh && room)
			{
				if (!v[2].contains(';'))
					return "Ungültiger Raumwert: " + it.key();
				// Den aktuellen Zustand erst auf der CCU lesen. Er kann sich seit dem Öffnen des Dialogs geändert haben.
				value = "oSV.State().StrValueByIndex(\";\",0) # " + regaString(";" + v[2].section(';', 1));
			}
			plan.script += "oSV.State(" + value + ");\n";
		}
		plan.variables[it.key()] = v;
		if (replace)
			plan.variables[it.key()][0] = "0";
		plan.changes << (replace ? "Variable wegen Typwechsel löschen und neu anlegen: "
						 : fresh ? "Variable anlegen: "
								 : "Variable aktualisieren: ") +
							it.key();
	}
	if (!plan.changes.isEmpty())
		plan.script += "dom.RTUpdate(0);\n";
	if (QString::fromLatin1(plan.script.toLatin1()) != plan.script)
		return "Das Update enthält Zeichen außerhalb des CCU-Zeichensatzes.";
	return {};
}
