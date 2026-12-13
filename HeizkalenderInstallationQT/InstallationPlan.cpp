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
	if (name == "HK1-CT-Gemeindename" || name == "HK1-CT-Token")
		return "ChurchTools";
	if (name == "HK1-CD-OrganisationsId" || name == "HK1-CD-Token")
		return "ChurchDesk";
	if (name == "HK1-GK-API-Key" || name == "HK1-GK-Kalender-ID")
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

// Zuerst Skript 1 auswerten. Nur bei eindeutiger Zuordnung auf die vorhandenen Variablen zurückgreifen.
// Die ChurchDesk-Zugangsdaten allein unterscheiden API und iCal nicht.
// Zugangsdaten anderer Quellen vor dem möglichen Löschen kenntlich machen.
QStringList CalendarConflicts(CListSystemVariables const& vars, QString const& prefix, QString const& mode)
{
	QStringList result;
	for (auto it = vars.cbegin(); it != vars.cend(); ++it)
		if (it.key().startsWith(prefix) && !matchesCalendarMode(it.key().mid(prefix.size()), mode))
			result << it.key();
	return result;
}

QString installedMode(QString const& script, CListSystemVariables const& variables, QString const& prefix)
{
	QString const mode = scriptMode(script);
	if (!mode.isEmpty())
		return mode;
	auto has = [&](QString const& name) { return variables.contains(prefix + name); };
	QStringList candidates;
	if (has("HK1-CT-Gemeindename") && has("HK1-CT-Token"))
		candidates << "ChurchTools";
	if (has("HK1-GK-API-Key") && has("HK1-GK-Kalender-ID"))
		candidates << "Google";
	if (has("HK1-ICS-Url"))
		candidates << "iCal";
	if (has("HK1-CD-OrganisationsId") && has("HK1-CD-Token"))
		return {};
	return candidates.size() == 1 ? candidates.first() : QString();
}

// Alte Variablennamen für die Erkennung berücksichtigen, ohne die gelesenen Daten zu verändern.
QString AnalyseLoadedData(InstallationOptions& options, CListSystemVariables const& variables,
						  CListPrograms const& programs)
{
	options.renamedVariables.clear();
	// Alte Namen schon bei der Erkennung berücksichtigen. Umbenannt wird erst beim Speichern.
	auto migrate = [&](QString oldName, QString newName)
	{
		oldName.prepend(options.prefix);
		newName.prepend(options.prefix);
		if (variables.contains(oldName) && !variables.contains(newName))
			options.renamedVariables.insert(oldName, newName);
	};
	migrate("HK1-ICS-CD-Churchdesk-ID", "HK1-CD-OrganisationsId");
	migrate("HK1-Alarm-Termineinlesen", "HK-Alarm-Termineinlesen");
	QString const key = options.prefix + "HK-Skript 1";
	auto known = variables;
	for (auto it = options.renamedVariables.cbegin(); it != options.renamedVariables.cend(); ++it)
		known.insert(it.value(), variables.value(it.key()));
	return installedMode(programs.value(key).m_strSkript, known, options.prefix);
}

// Zuerst die Vorgaben, dann die CCU-Werte und zuletzt die bisherigen Eingaben übernehmen.
void UpdateSystemVariables(InstallationOptions const& options, CListSystemVariables const& variables,
						   CListSystemVariables& desired)
{
	CListSystemVariables next = variableDefaults(options);
	for (auto it = variables.cbegin(); it != variables.cend(); ++it)
	{
		if (!it.key().startsWith(options.prefix + "HK") || options.roomChanges.contains(it.key()))
			continue;
		auto const name = options.renamedVariables.value(it.key(), it.key());
		auto row = it.value();
		row.m_strName = name;
		row.m_bModifiedName = name != it.key();
		auto const definition = next.value(name);
		if (!definition.m_strName.isEmpty())
		{
			if (!row.SameType(definition))
			{
				row = definition;
				row.m_id = it->m_id;
				row.m_strContentOld = row.m_strContent = it->m_strContent;
			}
			else if (row.m_dataSubType != DataSubType::istAlarm)
				row.m_strDescription = definition.m_strDescription;
			if (!definition.m_bVisible && name.contains("-Log"))
				row.m_bVisible = false;
		}
		next[name] = row;
	}
	for (auto it = desired.cbegin(); it != desired.cend(); ++it)
		if (next.contains(it.key()) || it.key().startsWith(options.prefix + "HKG-Raum-"))
			next[it.key()] = it.value();
	desired = next;
}

// Wie in AnalyseLoadedData fehlende Räume und Namenskorrekturen nur im Entwurf vormerken.
// Bei mehreren Verweisen auf denselben Raum darf nur eine neue Variable entstehen.
QStringList AnalyseRoomData(InstallationOptions& options, CListSystemVariables& desired)
{
	auto const prefix = options.prefix + "HKG-Raum-";
	auto rooms = LoadRoomMapFromSysVars(desired, options.prefix);
	QStringList changes;
	QMap<QString, QString> corrections;
	for (auto& pair : rooms)
	{
		for (auto& key : pair.second.m_lstRaeume)
		{
			if (corrections.contains(key))
			{
				key = corrections.value(key);
				continue;
			}
			auto name = key;
			if (name.startsWith(options.prefix))
				name.remove(0, options.prefix.size());
			if (name.startsWith("HKG-Raum-"))
				name.remove(0, QStringLiteral("HKG-Raum-").size());
			name = CleanupNameForRoom(name);
			if (name.isEmpty())
				name = "NeuerRaum";
			auto target = prefix + name;
			if (desired.contains(key) && key == target)
				continue;
			if (desired.contains(key) && key.startsWith(prefix))
			{
				// Eine bereits belegte Zielvariable darf nicht überschrieben werden.
				for (int n = 1; desired.contains(target) || options.roomChanges.contains(target); ++n)
					target = prefix + name + "_" + QString::number(n);
				auto variable = desired.take(key);
				variable.m_strName = target;
				variable.m_bModifiedName = true;
				desired.insert(target, variable);
				options.roomChanges.insert(key, target);
				changes << "Raum umbenennen: " + key + " → " + target;
			}
			else
			{
				// Fremde Variablen niemals anhand einer Kalenderzuordnung umbenennen.
				if (!desired.contains(target))
				{
					desired[target].InitNeuerRaum(target, prefix);
					changes << "Raum anlegen: " + target;
				}
				if (target != key)
					changes << "Zuordnung korrigieren: " + key + " → " + target;
			}
			corrections.insert(key, target);
			key = target;
		}
	}
	if (!changes.isEmpty())
		SaveRoomMapToSysVars(rooms, desired, options.prefix);
	return changes;
}

// Wie in ReadResources der MFC-Version bestimmt die geladene Liste die gültigen Ressourcen-IDs.
// Vorhandene Räume bleiben auch dann erhalten, wenn ihre Ressource nicht mehr geliefert wird.
int ReadResources(QMap<int, QString> const& resources, InstallationOptions const& options,
				  CListSystemVariables& desired)
{
	auto const old = LoadRoomMapFromSysVars(desired, options.prefix);
	auto const prefix = options.prefix + "HKG-Raum-";
	CMapRaumListe rooms;
	int created = 0;
	for (auto it = resources.cbegin(); it != resources.cend(); ++it)
	{
		auto const id = QString::number(it.key());
		auto& entry = rooms[id];
		auto const previous = old.find(id);
		if (previous != old.end() && !previous->second.m_lstRaeume.isEmpty())
			entry = previous->second;
		if (entry.m_strResourceName.isEmpty())
			entry.m_strResourceName = CleanupNameForRoom(it.value());

		// Auch eine bekannte Ressource ohne Zuordnung erhält ihren gleichnamigen Raum.
		if (entry.m_lstRaeume.isEmpty() && !entry.m_strResourceName.isEmpty())
		{
			auto const key = prefix + entry.m_strResourceName;
			// Eine vorgemerkte Umbenennung oder Löschung beim erneuten Abruf respektieren.
			auto const target = options.roomChanges.value(key, key);
			if (!target.isEmpty())
				entry.m_lstRaeume.append(target);
		}
		for (auto const& key : entry.m_lstRaeume)
		{
			if (!desired.Find(key))
			{
				desired[key].InitNeuerRaum(key, prefix);
				++created;
			}
		}
	}
	SaveRoomMapToSysVars(rooms, desired, options.prefix);
	return created;
}

// Die tabulatorgetrennten Vorgaben in das Format von SysVars.hsc umsetzen.
// Die ID 0 kennzeichnet eine Variable, die noch keine Objekt-ID von der CCU hat.
CListSystemVariables variableDefaults(InstallationOptions const& options)
{
	QFile file(":/installer/SYSVARS-InitValues.txt");
	CListSystemVariables result;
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
		CDataSystemVariable variable(fields);
		variable.m_id = 0;
		variable.m_bNew = true;
		variable.m_strName.prepend(options.prefix);
		result.insert(variable.m_strName, variable);
	}
	return result;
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
	scripts.sort(Qt::CaseInsensitive);
	for (auto const& name : scripts)
	{
		QFile file(dir.filePath(name + ".hsc"));
		if (!file.open(QIODevice::ReadOnly))
		{
			missing << name + ".hsc";
			continue;
		}
		auto const code = decoded(file.readAll()).replace("\r\n", "\n");
		auto const date = ParseDate(code);
		if (file.error() != QFile::NoError || code.section('\n', 0, 0).trimmed().isEmpty() || !date.isValid() ||
			(name != "HK-Systemprotokoll sichern" && !code.contains("string vrp=\"\";")))
		{
			invalid << name + ".hsc";
			continue;
		}
		result.scripts.insert(name, code);
		result.newest = qMax(result.newest, date);
	}
	// Optionale Tools beeinflussen wie im Original nicht den Stand des Pflichtpakets.
	for (auto const& name : dir.entryList({"Tool-*.hsc"}, QDir::Files))
	{
		QFile file(dir.filePath(name));
		if (!file.open(QIODevice::ReadOnly))
			continue;
		auto const code = decoded(file.readAll()).replace("\r\n", "\n");
		if (!code.section('\n', 0, 0).trimmed().isEmpty() && ParseDate(code).isValid())
			result.tools.insert(name.chopped(4), code);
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
QMap<QString, ProgramUpdate> UpdatePrograms(InstallationOptions const& options, CListPrograms const& programs,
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
	// Auch ohne lokale Entsprechung kann ein neueres CCU-Programm den Paketstand überschreiten.
	auto files = commonScripts();
	if (!options.mode.isEmpty())
		files.prepend("HK-Skript 1_" + options.mode);
	auto const required = files;
	for (auto it = programs.cbegin(); it != programs.cend(); ++it)
	{
		if (it.key().startsWith(options.prefix) && it->m_date > package.newest)
			downgrades << it.key() + " (" + it->m_date.toString("dd.MM.yyyy") + ")";
		if (!matchesProgram(it.key(), options.prefix))
			continue;
		result[it.key()].installed = it->m_date;
		// Globale Tools bei einer Installation mit Präfix nur anzeigen.
		if (!it.key().startsWith(options.prefix + "Tool-"))
			continue;
		auto const name = it.key().mid(options.prefix.size());
		if (name.contains('/') || name.contains('\\'))
			continue;
		if (package.tools.contains(name))
			files.append(name);
	}
	for (QString const& fileName : files)
	{
		QString const base = fileName.startsWith("HK-Skript 1_") ? "HK-Skript 1" : fileName;
		QString const name = options.prefix + base;
		auto& update = result[name];
		bool const mandatory = required.contains(fileName);
		update.code = mandatory ? package.scripts.value(fileName) : package.tools.value(fileName);
		update.available = ParseDate(update.code);
		if (!update.available.isValid())
		{
			if (mandatory)
				update.error = "Skript ohne gültigen Stand: " + fileName;
			continue;
		}
		auto const* program = programs.Find(name);
		auto const installed = program ? program->m_strSkript : QString{};
		auto const currentMode = scriptMode(installed);
		// Bei einem Wechsel der Kalenderquelle muss Skript 1 auch bei gleichem Datum ausgetauscht werden.
		bool const changedMode = base == "HK-Skript 1" && currentMode != options.mode;
		auto const installedVariant = ParseDate(package.scripts.value("HK-Skript 1_" + currentMode));
		if (base == "HK-Skript 1" && update.installed <= package.newest &&
			((installedVariant.isValid() && update.installed > installedVariant) ||
			 (changedMode && update.installed > update.available)))
			downgrades << name + " (" + update.installed.toString("dd.MM.yyyy") + ")";
		bool const recognized =
			program && update.installed.isValid() && !program->m_strSkriptBeschreibung.trimmed().isEmpty();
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
	auto const updates = UpdatePrograms(options, plan.programs, &plan.newerPrograms, &error);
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
		int const id = existing.m_id;
		if (!existing.m_strName.isEmpty() && id <= 0)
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
		auto& program = plan.programs[name];
		program.m_strName = name;
		program.m_bNew = recreate;
		if (recreate)
			program.m_bActive = true;
		program.SetScript(code);
	}
	return {};
}

// Wertebereiche und Reihenfolge der acht Heizkurvenpunkte vor einem Seitenwechsel und Update prüfen.
QString CheckSettings(CListSystemVariables const& vars, QString const& prefix)
{
	auto valid = [](QString text, SettingRange range)
	{
		bool ok;
		double const value = text.replace(',', '.').toDouble(&ok);
		double const scale = range.decimals ? 10.0 : 1.0;
		return ok && value >= range.minimum && value <= range.maximum &&
			   std::abs(value * scale - std::round(value * scale)) < 1e-8;
	};
	for (auto const& key : {"HK2-Grundtemperatur", "HK2-A.Temp.Grenze", "HK2-Kurvenanpassung", "HK1-Vorlaufzeit"})
	{
		auto const range = QString(key) == "HK1-Vorlaufzeit" ? horizonRange :
						   QString(key) == "HK2-Kurvenanpassung" ? adjustmentRange : temperatureRange;
		if (!valid(vars.value(prefix + key).m_strContent, range))
			return QString("%1 muss zwischen %2 und %3 liegen (%4 Nachkommastellen).")
				.arg(key).arg(range.minimum).arg(range.maximum).arg(range.decimals);
	}
	auto const curve = vars.value(prefix + "HK2-Kurve").m_strContent.split(';');
	if (curve.size() != 8)
		return "Die Heizkurve benötigt acht Werte.";
	int previous = 1441;
	for (auto const& point : curve)
	{
		bool ok;
		int const value = point.toInt(&ok);
		if (!ok || value < curveRange.minimum || value > curveRange.maximum || value >= previous)
			return "Die acht Vorlaufzeiten müssen ganzzahlig zwischen 0 und 1440 liegen und streng abfallen.";
		previous = value;
	}
	return {};
}

// Für Google und iCal sind IDs mit optionalem Anzeigenamen zulässig.
QString CheckResources(QString const& list)
{
	QSet<QString> ids;
	if (list.isEmpty())
		return "Bitte mindestens eine Kalenderressource angeben.";
	for (auto const& item : list.split(';'))
	{
		auto const id = item.section('=', 0, 0);
		auto const name = item.section('=', 1);
		if (id.isEmpty() || ids.contains(id) || id != CleanupNameForRoom(id) || name != CleanupNameForRoom(name) ||
			item.endsWith('=') || item.contains(QRegularExpression("\\s")))
			return "Ungültige oder doppelte Kalenderressource „" + item + "“. Erlaubt sind ID und ID=Name.";
		ids.insert(id);
	}
	return {};
}

// Die neue Liste nach ID mit den Zuordnungen verbinden und fehlende referenzierte Räume ergänzen.
QString ApplyResources(QString const& list, InstallationOptions& options, CListSystemVariables& desired)
{
	auto const error = CheckResources(list);
	if (!error.isEmpty())
		return error;
	auto const old = LoadRoomMapFromSysVars(desired, options.prefix);
	CMapRaumListe rooms;
	for (auto const& item : list.split(';'))
	{
		auto const id = item.section('=', 0, 0);
		auto& entry = rooms[id];
		entry.m_strResourceName = item.section('=', 1);
		auto const it = old.find(id);
		if (it != old.end())
			entry.m_lstRaeume = it->second.m_lstRaeume;
	}
	SaveRoomMapToSysVars(rooms, desired, options.prefix);
	AnalyseRoomData(options, desired);
	return {};
}

// Den eingelesenen Bestand mit den gewünschten Werten vergleichen und alle Befehle sammeln.
// Hier erfolgt noch kein Zugriff auf die CCU. Ein leerer Rückgabewert bedeutet, dass die Prüfung gelang.
QString buildInstallationPlan(InstallationOptions const& options, CListPrograms const& programs,
							  CListSystemVariables const& variables, CListSystemVariables const& desired,
							  InstallationPlan& plan)
{
	plan = {};
	plan.variables = variables;
	plan.programs = programs;
	if (options.mode.isEmpty())
		return "Bitte eine Kalenderquelle auswählen.";
	auto error = CheckSettings(desired, options.prefix);
	if (error.isEmpty() && (options.mode == "Google" || options.mode == "iCal"))
		error = CheckResources(desired.value(options.prefix + "HK1-R-Liste").m_strContent);
	if (!error.isEmpty())
		return error;
	error = planPrograms(options, plan);
	if (!error.isEmpty())
		return error;
	auto const defaults = variableDefaults(options);
	if (defaults.isEmpty())
		return "Die Vorlagen für Systemvariablen fehlen.";
	// Erst löschen, dann neu anlegen und zum Schluss vorhandene Variablen aktualisieren.
	QString deletions, creations, updates;
	auto const roomPrefix = options.prefix + "HKG-Raum-";
	for (auto it = options.renamedVariables.cbegin(); it != options.renamedVariables.cend(); ++it)
	{
		auto row = variables.value(it.key());
		int const id = row.m_id;
		if (id <= 0 || variables.contains(it.value()))
			return "Ungültige Umbenennung: " + it.key();
		if (!defaults.contains(it.value()))
			continue;
		updates +=
			QString("dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1).Name(").arg(id) + regaString(it.value()) + ");\n";
		plan.changes << "Variable umbenennen: " + it.key() + " → " + it.value();
		row.m_strName = it.value();
		plan.variables.remove(it.key());
		plan.variables.insert(row.m_strName, row);
	}

	// Vorgemerkte Raumänderungen über die ursprüngliche Objekt-ID ausführen, bevor die Werte verglichen werden.
	for (auto it = options.roomChanges.cbegin(); it != options.roomChanges.cend(); ++it)
	{
		auto const old = variables.value(it.key());
		int const id = old.m_id;
		if (!it.key().startsWith(roomPrefix) || id <= 0 || (desired.contains(it.key()) && !options.roomChanges.values().contains(it.key())))
			return "Ungültiger Raum: " + it.key();
		auto const name = it.value();
		if (name.isEmpty())
		{
			deletions +=
				QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
			plan.changes << "Raum löschen: " + it.key();
		}
		else
		{
			bool const freed = options.roomChanges.contains(name) && options.roomChanges.value(name).isEmpty();
			if (!name.startsWith(roomPrefix) || (variables.contains(name) && !freed) || desired.value(name).m_id != old.m_id)
				return "Ungültiger neuer Raumname: " + name;
			updates +=
				QString("dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1).Name(").arg(id) + regaString(name) + ");\n";
			plan.changes << "Raum umbenennen: " + it.key() + " → " + name;
			auto renamed = old;
			renamed.m_strName = name;
			plan.variables.insert(name, renamed);
		}
		if (plan.variables.value(it.key()).m_id == id)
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
		int const id = it.value().m_id;
		if (id <= 0)
			return "Ungültige Variablen-ID: " + it.key();
		deletions += QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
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
		if (!defaults.contains(it.key()) && !room)
			continue;
		bool const replace = !old.m_strName.isEmpty() && !old.SameType(v);
		bool const fresh = old.m_strName.isEmpty() || replace;
		auto value = v.m_strContent;
		if (old == v)
			continue;
		if (v.m_dataType == DataType::ivtString)
			value = regaString(value);
		else if (v.m_dataType == DataType::ivtBinary)
		{
			value = value.toLower();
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
		auto& commands = fresh ? creations : updates;
		if (fresh)
		{
			if (replace)
			{
				int const id = old.m_id;
				if (id <= 0)
					return "Ungültige Variablen-ID: " + it.key();
				deletions +=
					QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
			}
			commands += "object oSV = dom.CreateObject(" +
						   QString(v.m_dataSubType == DataSubType::istAlarm ? "OT_ALARMDP" : "OT_VARDP") +
						   ");\n"
						   "dom.GetObject(ID_SYSTEM_VARIABLES).Add(oSV.ID());\n";
			commands += "oSV.Name(" + regaString(v.m_strName) + ");\n";
			commands +=
				QString("oSV.ValueType(%1);\noSV.ValueSubType(%2);\n").arg(int(v.m_dataType)).arg(int(v.m_dataSubType));
			commands += "oSV.DPInfo(" + regaString(v.m_strDescription) + ");\n";
			commands += "oSV.Visible(" + BoolToString(v.m_bVisible) + ");\n";
			commands += "oSV.DPArchive(" + BoolToString(v.m_bProtocoll) + ");\noSV.Internal(false);\n";

			// Wie in UpdateCCU erst Einheit und Grenzen setzen, dann die beiden Zustandsnamen.
			auto const attributes = v.GetAttributesAsMap();
			for (auto const& key : QStringList{"unit", "min", "max", "false", "true"})
			{
				auto const val = attributes.value(key);
				if (val.isEmpty())
					continue;
				if (key == "unit")
					commands += "oSV.ValueUnit(" + regaString(val) + ");\n";
				else if (key == "min" || key == "max")
					commands += QString("oSV.%1(%2);\n")
									   .arg(key == "min" ? "ValueMin" : "ValueMax", QString::number(val.toDouble()));
				else
					commands +=
						QString("oSV.%1(%2);\n").arg(key == "false" ? "ValueName0" : "ValueName1", regaString(val));
			}
			if (v.m_dataSubType == DataSubType::istAlarm)
				commands += "oSV.AlSetBinaryCondition();\noSV.AlType(atSystem);\noSV.AlArm(true);\n";
		}
		else
		{
			int const id = old.m_id;
			if (id <= 0)
				return "Ungültige Variablen-ID: " + it.key();
			commands += QString("object oSV = dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1);\n").arg(id);
			if (v.m_dataSubType != DataSubType::istAlarm && old.m_strDescription != v.m_strDescription)
				commands += "oSV.DPInfo(" + regaString(v.m_strDescription) + ");\n";
			if (old.m_bVisible && !v.m_bVisible)
				commands += "oSV.Visible(false);\n";
		}
		if (fresh || (old.m_strContent != v.m_strContent && v.m_dataSubType != DataSubType::istAlarm))
		{
			if (!fresh && room)
			{
				if (!v.m_strContent.contains(';'))
					return "Ungültiger Raumwert: " + it.key();
				// Den aktuellen Zustand erst auf der CCU lesen. Er kann sich seit dem Öffnen des Dialogs geändert haben.
				commands += "string sRoomValue = oSV.State();\n";
				value = "sRoomValue.StrValueByIndex(\";\",0) # " + regaString(";" + v.m_strContent.section(';', 1));
			}
			commands += "oSV.State(" + value + ");\n";
		}
		plan.variables[it.key()] = v;
		if (replace)
			plan.variables[it.key()].m_id = 0;
		plan.changes << (replace ? "Variable wegen Typwechsel löschen und neu anlegen: "
						 : fresh ? "Variable anlegen: "
								 : "Variable aktualisieren: ") +
							it.key();
	}
	plan.script += deletions + creations + updates;
	if (!plan.changes.isEmpty())
		plan.script += "dom.RTUpdate(0);\n";
	if (QString::fromLatin1(plan.script.toLatin1()) != plan.script)
		return "Das Update enthält Zeichen außerhalb des CCU-Zeichensatzes.";
	return {};
}
