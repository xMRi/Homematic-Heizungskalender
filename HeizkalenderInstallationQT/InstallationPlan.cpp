// SPDX-License-Identifier: GPL-3.0-or-later
#include "InstallationPlan.h"
#include <cmath>

static QString decoded(const QByteArray &bytes)
{
    QStringDecoder decoder(QStringDecoder::Utf8);
    QString text = decoder.decode(bytes);
    return decoder.hasError() ? QString::fromLatin1(bytes) : text;
}

static QString quoted(QString text)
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

Snapshot variableDefaults(const InstallationOptions &options)
{
    QFile file(":/installer/SYSVARS-InitValues.txt");
    Snapshot result;
    if (!file.open(QIODevice::ReadOnly)) return result;
    for (QString line : QString::fromLatin1(file.readAll()).split('\n')) {
        line.remove('\r');
        auto fields = line.split('\t');
        if (fields.size() < 8 || line.startsWith('#')) continue;
        const QString mode = requiredMode(fields[1]);
        if (!mode.isEmpty() && !options.mode.startsWith(mode)) continue;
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

static QString planPrograms(const InstallationOptions &options, InstallationPlan &plan)
{
    if (options.skipPrograms && !options.force) return {};
    QDir directory(options.directory);
    QStringList files{"HK-Skript 1_" + options.mode, "HK-Skript 2", "HK-Skript 3",
        "HK-Außentemperatur-Open-Meteo", "HK-Heizkurvenkontrolle", "HK-Systemprotokoll sichern"};
    const auto required = files;
    for (auto it = plan.programs.cbegin(); it != plan.programs.cend(); ++it) {
        if (!it.key().startsWith(options.prefix)) continue;
        const auto name = it.key().mid(options.prefix.size());
        if (name.contains('/') || name.contains('\\') || name.startsWith("HK-Skript 1") || files.contains(name)) continue;
        if (directory.exists(name + ".hsc")) files.append(name);
    }
    for (const QString &fileName : files) {
        QFile file(directory.filePath(fileName + ".hsc"));
        if (!file.open(QIODevice::ReadOnly)) return file.errorString() + "\n" + file.fileName();
        QString code = decoded(file.readAll()).replace("\r\n", "\n");
        // Die mitgelieferten UTF-8-Skripte verwenden Gedankenstriche in Kommentarzeilen.
        static const QRegularExpression commentLine(R"(^\s*!//)");
        QStringList lines = code.split('\n');
        for (auto &line : lines)
            if (line.contains(QChar(0x2014)) && commentLine.match(line).hasMatch())
                line.replace(QChar(0x2014), '-');
        code = lines.join('\n');
        const QString base = fileName.startsWith("HK-Skript 1_") ? "HK-Skript 1" : fileName;
        const QString name = options.prefix + base;
        auto existing = plan.programs.value(name);
        const auto installed = existing.value(4);
        const auto newDate = revision(code);
        if (!newDate.isValid()) {
            if (required.contains(fileName)) return "Skript ohne gültigen Stand: " + fileName;
            continue;
        }
        const bool changedMode = base == "HK-Skript 1" && installed.section('\n',0,0) != code.section('\n',0,0);
        if (!existing.isEmpty() && !options.force && !changedMode && revision(installed) >= newDate) continue;
        if (!required.contains(fileName) && !revision(installed).isValid()) continue;
        if (required.contains(fileName) && base != "HK-Systemprotokoll sichern" && !code.contains("string vrp=\"\";"))
            return "Präfixdeklaration fehlt in " + fileName;
        code.replace("string vrp=\"\";", "string vrp=" + quoted(options.prefix) + ";");
        bool recreate = existing.isEmpty() || !revision(installed).isValid();
        QFile tmpl(recreate ? ":/installer/Create_" + base + ".hsc" : ":/UpdateProgram.rega");
        if (!tmpl.open(QIODevice::ReadOnly)) return "Programmvorlage fehlt: " + tmpl.fileName();
        QString statement = decoded(tmpl.readAll());
        const int id = existing.value(0).toInt();
        if (!existing.isEmpty() && id <= 0) return "Ungültige Programm-ID: " + name;
        statement.replace("%1%", QString::number(id));
        if (recreate) statement.replace("%2%", quoted(options.prefix).sliced(1, quoted(options.prefix).size()-2));
        const QString literal = quoted(code);
        statement.replace(recreate ? "%3%" : "%2%", literal.mid(1, literal.size()-2));
        plan.script += statement + '\n';
        plan.changes << (recreate ? "Programm anlegen: " : "Programm aktualisieren: ") + name;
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
    for (auto it = variables.cbegin(); it != variables.cend(); ++it) {
        if (!it.key().startsWith(options.prefix)) continue;
        const QString mode = requiredMode(it.key().mid(options.prefix.size()));
        if (mode.isEmpty() || options.mode.startsWith(mode)) continue;
        const int id = it.value().value(0).toInt();
        if (id <= 0) return "Ungültige Variablen-ID: " + it.key();
        plan.script += QString("if (dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1)) { dom.DeleteObject(%1); }\n").arg(id);
        plan.changes << "Variable der bisherigen Kalenderquelle löschen: " + it.key();
        plan.variables.remove(it.key());
    }
    for (auto it = desired.cbegin(); it != desired.cend(); ++it) {
        const auto &v = it.value();
        const auto old = variables.value(it.key());
        const bool fresh = old.isEmpty();
        const bool room = it.key().startsWith(options.prefix + "HKG-Raum-");
        if (v.size() < 8 || (!defaults.contains(it.key()) && !room)) continue;
        auto value = v[2];
        if (old == v) continue;
        if (v[4] == "20") value = quoted(value);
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
            plan.script += "object oSV = dom.CreateObject(" + QString(v[5]=="6" ? "OT_ALARMDP" : "OT_VARDP") + ");\n"
                "dom.GetObject(ID_SYSTEM_VARIABLES).Add(oSV.ID());\n";
            plan.script += "oSV.Name(" + quoted(v[1]) + ");\noSV.DPInfo(" + quoted(v[3]) + ");\n";
            plan.script += QString("oSV.ValueType(%1);\noSV.ValueSubType(%2);\noSV.DPArchive(%3);\noSV.Visible(%4);\noSV.Internal(false);\n")
                .arg(v[4], v[5], v[6], v[7]);
            const QMap<QString, QString> methods{{"unit","ValueUnit"},{"min","ValueMin"},{"max","ValueMax"},{"true","ValueName1"},{"false","ValueName0"}};
            for (const auto &attr : v.value(8).split(';', Qt::SkipEmptyParts)) {
                const auto key = attr.section('=',0,0);
                const auto val = attr.section('=',1);
                if (methods.contains(key)) plan.script += "oSV." + methods[key] + "(" + ((key=="min" || key=="max") ? QString::number(val.toDouble()) : quoted(val)) + ");\n";
            }
            if (v[5]=="6") plan.script += "oSV.AlSetBinaryCondition();\noSV.AlType(atSystem);\noSV.AlArm(true);\n";
        } else {
            const int id = old.value(0).toInt();
            if (id <= 0) return "Ungültige Variablen-ID: " + it.key();
            plan.script += QString("object oSV = dom.GetObject(ID_SYSTEM_VARIABLES).Get(%1);\n").arg(id);
        }
        if (fresh || (old.value(2) != v[2] && v[5] != "6")) {
            if (!fresh && room) {
                if (!v[2].contains(';')) return "Ungültiger Raumwert: " + it.key();
                value = "oSV.State().StrValueByIndex(\";\",0) # " + quoted(";" + v[2].section(';',1));
            }
            plan.script += "oSV.State(" + value + ");\n";
        }
        plan.variables[it.key()] = v;
        plan.changes << (fresh ? "Variable anlegen: " : "Variable aktualisieren: ") + it.key();
    }
    if (!plan.changes.isEmpty()) plan.script += "dom.RTUpdate(0);\n";
    if (QString::fromLatin1(plan.script.toLatin1()) != plan.script)
        return "Das Update enthält Zeichen außerhalb des CCU-Zeichensatzes.";
    return {};
}

