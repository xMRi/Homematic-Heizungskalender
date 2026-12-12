// SPDX-License-Identifier: GPL-3.0-or-later
#include "InstallationPlan.h"
#include <cmath>

static QString decoded(const QByteArray &bytes)
{
    QStringDecoder decoder(QStringDecoder::Utf8);
    QString text = decoder.decode(bytes);
    return decoder.hasError() ? QString::fromLatin1(bytes) : text;
}

QString regaString(QString text)
{
    text.replace("\\", "\\\\").replace("\r\n", "\n").replace("\n", "\\n")
        .replace("\r", "\\r").replace("\t", "\\t").replace("\"", "\\\"").replace("'", "\\'");
    return '"' + text + '"';
}

static QString requiredMode(const QString &name)
{
    if (name.startsWith("HK1-CT-")) return "ChurchTools";
    if (name.startsWith("HK1-CD-")) return "ChurchDesk";
    if (name.startsWith("HK1-GK-")) return "Google";
    if (name == "HK1-ICS-Url") return "iCal";
    return {};
}

bool matchesCalendarMode(const QString &name, const QString &mode)
{
    return mode.startsWith(requiredMode(name));
}

Snapshot variableDefaults(const InstallationOptions &options)
{
    QFile file(":/installer/SYSVARS-InitValues.txt");
    Snapshot result;
    if (!file.open(QIODevice::ReadOnly)) return result;
    for (QString line : QString::fromLatin1(file.readAll()).split('\n')) {
        line.remove('\r');
        auto fields = line.split('\t');
        if (fields.size() < 8 || line.startsWith('#')) continue;
        if (!matchesCalendarMode(fields[1],options.mode)) continue;
        fields[0] = "0";
        fields[1].prepend(options.prefix);
        const QMap<QString, QString> types{{"ivtString","20"},{"ivtFloat","4"},{"ivtBinary","2"},
            {"istChar8859","11"},{"istGeneric","0"},{"istBool","2"},{"istAlarm","6"}};
        fields[4] = types.value(fields[4]);
        fields[5] = types.value(fields[5]);
        result.insert(fields[1], fields);
    }
    return result;
}

static QDate revision(const QString &script)
{
    static const QRegularExpression date(R"(Stand:\s*(\d{1,2})\.(\d{1,2})\.(\d{4}))",
                                          QRegularExpression::CaseInsensitiveOption);
    const auto m = date.match(script);
    return QDate(m.captured(3).toInt(), m.captured(2).toInt(), m.captured(1).toInt());
}

QString scriptMode(const QString &script)
{
    QString title = script.trimmed().section('\n', 0, 0).toLower();
    if (title.contains("churchdesk")) {
        if (title.contains("ical")) return "ChurchDeskiCal";
        if (title.contains("api")) return "ChurchDeskAPI";
        return {};
    }
    if (title.contains("churchtools")) return "ChurchTools";
    if (title.contains("google")) return "Google";
    if (title.contains("ical")) return "iCal";
    return {};
}

static QStringList commonScripts()
{
    return {"HK-Skript 2", "HK-Skript 3", "HK-Außentemperatur-Open-Meteo",
            "HK-Heizkurvenkontrolle", "HK-Systemprotokoll sichern"};
}

ScriptPackage readScriptPackage(const QString &directory)
{
    ScriptPackage result;
    const QDir dir(directory.trimmed());
    if (directory.trimmed().isEmpty() || !dir.exists()) {
        result.error="Skriptverzeichnis fehlt oder ist nicht erreichbar.\n"+directory;
        return result;
    }
    QStringList missing,invalid;
    auto scripts=commonScripts();
    for (QString mode : {"ChurchDeskAPI","ChurchDeskiCal","ChurchTools","Google","iCal"})
        scripts.append("HK-Skript 1_"+mode);
    for (const auto &name : scripts) {
        QFile file(dir.filePath(name+".hsc"));
        if (!file.open(QIODevice::ReadOnly)) {
            missing << name+".hsc";
            continue;
        }
        const auto code=decoded(file.readAll()).replace("\r\n","\n");
        const auto date=revision(code);
        if (file.error()!=QFile::NoError || code.section('\n',0,0).trimmed().isEmpty()
            || !date.isValid() || (name!="HK-Systemprotokoll sichern" && !code.contains("string vrp=\"\";"))) {
            invalid << name+".hsc";
            continue;
        }
        result.scripts.insert(name,code);
        result.newest=qMax(result.newest,date);
    }
    if (!missing.isEmpty() || !invalid.isEmpty()) {
        result.newest={};
        result.error="Skriptverzeichnis: "+dir.absolutePath();
        if (!missing.isEmpty()) result.error+="\n\nFehlende oder nicht lesbare Skripte:\n"+missing.join('\n');
        if (!invalid.isEmpty()) result.error+="\n\nUngültige Skripte (erste Zeile, Stand oder Präfixdeklaration prüfen):\n"+invalid.join('\n');
    }
    return result;
}

bool matchesProgram(const QString &name, const QString &prefix)
{
    return name.startsWith(prefix+"HK-") || name.startsWith(prefix+"Tool-") || name.startsWith("Tool-");
}

QMap<QString,ProgramUpdate> programUpdates(const InstallationOptions &options, const Snapshot &programs,
                                         QStringList *newer, QString *error)
{
    QMap<QString,ProgramUpdate> result;
    const auto package=readScriptPackage(options.directory);
    if (error) *error=package.error;
    if (newer) newer->clear();
    if (!package.error.isEmpty()) return {};
    QStringList downgrades;
    QDir directory(options.directory);
    auto files=commonScripts();
    if (!options.mode.isEmpty()) files.prepend("HK-Skript 1_" + options.mode);
    const auto required = files;
    for (auto it = programs.cbegin(); it != programs.cend(); ++it) {
        if (!matchesProgram(it.key(),options.prefix)) continue;
        result[it.key()].installed = revision(it.value().value(4));
        // Globale Tools bei einer Installation mit Präfix nur anzeigen.
        if (!it.key().startsWith(options.prefix+"Tool-")) continue;
        const auto name = it.key().mid(options.prefix.size());
        if (name.contains('/') || name.contains('\\')) continue;
        if (directory.exists(name + ".hsc")) files.append(name);
    }
    for (const QString &fileName : files) {
        const QString base = fileName.startsWith("HK-Skript 1_") ? "HK-Skript 1" : fileName;
        const QString name = options.prefix + base;
        auto &update = result[name];
        const bool mandatory = required.contains(fileName);
        if (mandatory) update.code=package.scripts.value(fileName);
        else {
            QFile file(directory.filePath(fileName+".hsc"));
            if (!file.open(QIODevice::ReadOnly)) continue;
            update.code=decoded(file.readAll()).replace("\r\n","\n");
        }
        update.available = revision(update.code);
        if (!update.available.isValid()) {
            if (mandatory) update.error = "Skript ohne gültigen Stand: " + fileName;
            continue;
        }
        const auto installed = programs.value(name).value(4);
        const auto currentMode=scriptMode(installed);
        const bool changedMode = base=="HK-Skript 1" && currentMode!=options.mode;
        const auto installedVariant=revision(package.scripts.value("HK-Skript 1_"+currentMode));
        if (update.installed>update.available || update.installed>package.newest ||
            (changedMode && installedVariant.isValid() && update.installed>installedVariant))
            downgrades << name+" ("+update.installed.toString("dd.MM.yyyy")+")";
        const bool recognized=update.installed.isValid() && !installed.section('\n',0,0).trimmed().isEmpty();
        if (!mandatory && !recognized) continue;
        if (!options.force && !changedMode && recognized && update.installed >= update.available) {
            update.action = ProgramUpdate::Keep;
            continue;
        }
        if (!programs.contains(name)) update.action = ProgramUpdate::Install;
        else if (!recognized) update.action = ProgramUpdate::Replace;
        else update.action = ProgramUpdate::Update;
    }
    if (newer) *newer=downgrades;
    if (!options.force && (options.skipPrograms || !downgrades.isEmpty()))
        for (auto &update : result) update.action=ProgramUpdate::Ignore;
    return result;
}

static QString planPrograms(const InstallationOptions &options, InstallationPlan &plan)
{
    QString error;
    const auto updates = programUpdates(options, plan.programs,&plan.newerPrograms,&error);
    if (!error.isEmpty()) return error;
    plan.programsSkipped=!options.force && (options.skipPrograms || !plan.newerPrograms.isEmpty());
    for (auto it=updates.cbegin(); it!=updates.cend(); ++it) {
        const auto &update = it.value();
        if (!update.error.isEmpty()) return update.error;
        if (update.action == ProgramUpdate::Ignore || update.action == ProgramUpdate::Keep) continue;
        const QString name = it.key();
        const QString base = name.mid(options.prefix.size());
        const auto existing = plan.programs.value(name);
        QString code = update.code;
        // Die mitgelieferten UTF-8-Skripte verwenden Gedankenstriche in Kommentarzeilen.
        static const QRegularExpression commentLine(R"(^\s*!//)");
        QStringList lines = code.split('\n');
        for (auto &line : lines)
            if (line.contains(QChar(0x2014)) && commentLine.match(line).hasMatch())
                line.replace(QChar(0x2014), '-');
        code = lines.join('\n');
        code.replace("string vrp=\"\";", "string vrp=" + regaString(options.prefix) + ";");
        const bool recreate = update.action != ProgramUpdate::Update;
        QFile tmpl(recreate ? ":/installer/Create_" + base + ".hsc" : ":/UpdateProgram.hsc");
        if (!tmpl.open(QIODevice::ReadOnly)) return "Programmvorlage fehlt: " + tmpl.fileName();
        QString statement = decoded(tmpl.readAll());
        const int id = existing.value(0).toInt();
        if (!existing.isEmpty() && id <= 0) return "Ungültige Programm-ID: " + name;
        statement.replace("%1%", QString::number(id));
        if (recreate) statement.replace("%2%", regaString(options.prefix).sliced(1, regaString(options.prefix).size()-2));
        const QString literal = regaString(code);
        statement.replace(recreate ? "%3%" : "%2%", literal.mid(1, literal.size()-2));
        plan.script += statement + '\n';
        plan.programChanges=true;
        plan.changes << (update.action==ProgramUpdate::Replace ? "Programm löschen und neu anlegen: " :
                         recreate ? "Programm anlegen: " : "Programm aktualisieren: ") + name;
        plan.programs[name] = {QString::number(id), name, existing.value(2), existing.value(3,"true"), code};
    }
    return {};
}

QString buildInstallationPlan(const InstallationOptions &options, const Snapshot &programs,
                              const Snapshot &variables, const Snapshot &desired, InstallationPlan &plan)
{
    plan = {};
    plan.variables = variables;
    plan.programs = programs;
    if (options.mode.isEmpty()) return "Bitte eine Kalenderquelle auswählen.";
    QString error = planPrograms(options, plan);
    if (!error.isEmpty()) return error;
    const auto defaults = variableDefaults(options);
    if (defaults.isEmpty()) return "Die Vorlagen für Systemvariablen fehlen.";
    const auto roomPrefix = options.prefix+"HKG-Raum-";
    for (auto it=options.renamedVariables.cbegin();it!=options.renamedVariables.cend();++it) {
        auto row=variables.value(it.key());
        const int id=row.value(0).toInt();
        if (id<=0 || variables.contains(it.value())) return "Ungültige Umbenennung: "+it.key();
        if (!defaults.contains(it.value())) continue;
        plan.script+=QString("dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1).Name(").arg(id)+regaString(it.value())+");\n";
        plan.changes<<"Variable umbenennen: "+it.key()+" → "+it.value();
        row[1]=it.value();
        plan.variables.remove(it.key());
        plan.variables.insert(row[1],row);
    }
    for (auto it=options.roomChanges.cbegin(); it!=options.roomChanges.cend(); ++it) {
        const auto old=variables.value(it.key());
        const int id=old.value(0).toInt();
        if (!it.key().startsWith(roomPrefix) || id<=0 || desired.contains(it.key()))
            return "Ungültiger Raum: "+it.key();
        const auto name=it.value();
        if (name.isEmpty()) {
            plan.script += QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
            plan.changes << "Raum löschen: "+it.key();
        } else {
            if (!name.startsWith(roomPrefix) || variables.contains(name) || desired.value(name).value(0)!=old[0])
                return "Ungültiger neuer Raumname: "+name;
            plan.script += QString("dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1).Name(").arg(id)+regaString(name)+");\n";
            plan.changes << "Raum umbenennen: "+it.key()+" → "+name;
            auto renamed=old;
            renamed[1]=name;
            plan.variables.insert(name,renamed);
        }
        plan.variables.remove(it.key());
    }
    for (auto it = variables.cbegin(); it != variables.cend(); ++it) {
        if (!it.key().startsWith(options.prefix)) continue;
        if (!plan.variables.contains(it.key())) continue;
        if (matchesCalendarMode(it.key().mid(options.prefix.size()),options.mode)) continue;
        const int id = it.value().value(0).toInt();
        if (id <= 0) return "Ungültige Variablen-ID: " + it.key();
        plan.script += QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
        plan.changes << "Variable der bisherigen Kalenderquelle löschen: " + it.key();
        plan.variables.remove(it.key());
    }
    for (auto it = desired.cbegin(); it != desired.cend(); ++it) {
        if (!matchesCalendarMode(it.key().mid(options.prefix.size()),options.mode)) continue;
        const auto &v = it.value();
        const auto old = plan.variables.value(it.key());
        const bool room = it.key().startsWith(options.prefix + "HKG-Raum-");
        if (v.size() < 8 || (!defaults.contains(it.key()) && !room)) continue;
        const bool replace=!old.isEmpty() && (old.value(4)!=v[4] || old.value(5)!=v[5]);
        const bool fresh=old.isEmpty() || replace;
        auto value = v[2];
        if (old == v) continue;
        if (v[4] == "20") value = regaString(value);
        else if (v[4] == "2") {
            if (value == "0") value = "false";
            if (value == "1") value = "true";
            if (value != "true" && value != "false") return "Ungültiger Wahrheitswert: " + it.key();
        } else {
            bool ok;
            const double n = value.toDouble(&ok);
            if (!ok || !std::isfinite(n)) return "Ungültiger Zahlenwert: " + it.key();
            value = QString::number(n, 'g', 15);
        }
        if (fresh) {
            if (replace) {
                const int id=old.value(0).toInt();
                if (id<=0) return "Ungültige Variablen-ID: "+it.key();
                plan.script+=QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
            }
            plan.script += "object oSV = dom.CreateObject(" + QString(v[5]=="6" ? "OT_ALARMDP" : "OT_VARDP") + ");\n"
                "dom.GetObject(ID_SYSTEM_VARIABLES).Add(oSV.ID());\n";
            plan.script += "oSV.Name(" + regaString(v[1]) + ");\noSV.DPInfo(" + regaString(v[3]) + ");\n";
            plan.script += QString("oSV.ValueType(%1);\noSV.ValueSubType(%2);\noSV.DPArchive(%3);\noSV.Visible(%4);\noSV.Internal(false);\n")
                .arg(v[4], v[5], v[6], v[7]);
            const QMap<QString, QString> methods{{"unit","ValueUnit"},{"min","ValueMin"},{"max","ValueMax"},{"true","ValueName1"},{"false","ValueName0"}};
            for (const auto &attr : v.value(8).split(';', Qt::SkipEmptyParts)) {
                const auto key = attr.section('=',0,0);
                const auto val = attr.section('=',1);
                if (methods.contains(key)) plan.script += "oSV." + methods[key] + "(" + ((key=="min" || key=="max") ? QString::number(val.toDouble()) : regaString(val)) + ");\n";
            }
            if (v[5]=="6") plan.script += "oSV.AlSetBinaryCondition();\noSV.AlType(atSystem);\noSV.AlArm(true);\n";
        } else {
            const int id = old.value(0).toInt();
            if (id <= 0) return "Ungültige Variablen-ID: " + it.key();
            plan.script += QString("object oSV = dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1);\n").arg(id);
            if (v[5]!="6" && old.value(3)!=v[3]) plan.script+="oSV.DPInfo("+regaString(v[3])+");\n";
            if (old.value(7)!=v[7] && v[7]=="false") plan.script+="oSV.Visible(false);\n";
        }
        if (fresh || (old.value(2) != v[2] && v[5] != "6")) {
            if (!fresh && room) {
                if (!v[2].contains(';')) return "Ungültiger Raumwert: " + it.key();
                value = "oSV.State().StrValueByIndex(\";\",0) # " + regaString(";" + v[2].section(';',1));
            }
            plan.script += "oSV.State(" + value + ");\n";
        }
        plan.variables[it.key()] = v;
        if (replace) plan.variables[it.key()][0]="0";
        plan.changes << (replace ? "Variable wegen Typwechsel löschen und neu anlegen: " :
                         fresh ? "Variable anlegen: " : "Variable aktualisieren: ") + it.key();
    }
    if (!plan.changes.isEmpty()) plan.script += "dom.RTUpdate(0);\n";
    if (QString::fromLatin1(plan.script.toLatin1()) != plan.script)
        return "Das Update enthält Zeichen außerhalb des CCU-Zeichensatzes.";
    return {};
}
