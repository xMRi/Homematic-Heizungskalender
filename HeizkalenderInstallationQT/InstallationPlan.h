// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QtCore>

using Snapshot = QMap<QString, QStringList>;
struct InstallationPlan {
    QStringList changes;
    QString script;
    Snapshot programs;
    Snapshot variables;
};
struct InstallationOptions {
    QString directory, prefix, mode;
    bool force = false;
    bool skipPrograms = false;
};

Snapshot variableDefaults(const InstallationOptions &options);
QString buildInstallationPlan(const InstallationOptions &options, const Snapshot &programs,
                              const Snapshot &variables, const Snapshot &desired, InstallationPlan &plan);

