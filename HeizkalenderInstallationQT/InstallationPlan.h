// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QtCore>

using Snapshot = QMap<QString, QStringList>;
struct InstallationPlan {
    QStringList changes;
    QString script;
    Snapshot programs;
    Snapshot variables;
    QStringList newerPrograms;
    bool programsSkipped = false;
    bool programChanges = false;
};
struct InstallationOptions {
    QString directory, prefix, mode;
    bool force = false;
    bool skipPrograms = false;
    // Original name to new name. An empty destination marks a confirmed removal.
    QMap<QString,QString> roomChanges;
    QMap<QString,QString> renamedVariables;
};
QString regaString(QString text);
struct ScriptPackage {
    QDate newest;
    QMap<QString,QString> scripts;
    QString error;
};
ScriptPackage readScriptPackage(const QString &directory);
QString scriptMode(const QString &script);
bool matchesProgram(const QString &name, const QString &prefix);

struct ProgramUpdate {
    enum Action { Ignore, Keep, Install, Replace, Update };
    Action action = Ignore;
    QDate installed, available;
    QString code, error;
};

QMap<QString,ProgramUpdate> programUpdates(const InstallationOptions &options, const Snapshot &programs,
                                         QStringList *newer = nullptr, QString *error = nullptr);
bool matchesCalendarMode(const QString &name, const QString &mode);

Snapshot variableDefaults(const InstallationOptions &options);
QString buildInstallationPlan(const InstallationOptions &options, const Snapshot &programs,
                              const Snapshot &variables, const Snapshot &desired, InstallationPlan &plan);

