// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "InstallationPlan.h"
#include "WGetEngine.h"
#include <QtWidgets>

class InstallationDialog : public QWidget {
public:
    InstallationDialog();
protected:
    void openInstallation(Snapshot vars, Snapshot progs, bool simulate);
    void closeInstallation();
    bool review();
    InstallationOptions options;
    InstallationPlan plan;
    QTabWidget tabs;
    QVBoxLayout *connectionLayout;
    QTableWidget devices;
    QPushButton apply{"Änderungen prüfen"};
    QLabel status;
private:
    void reload();
    void refreshTables();
    void addRoom();
    void assignRooms();
    void readResources();
    Snapshot variables, programs, desired;
    QStringList resources;
    bool simulation = false;
    QWidget calendarForm;
    QComboBox mode;
    QLabel modeStatus;
    QFormLayout *credentials;
    QMap<QString,QLineEdit *> fields;
    QMap<QString,QCheckBox *> flags;
    QList<QLineEdit *> curve;
    WGetEngine calendar;
    QCheckBox allTypes{"Alle ChurchTools-Ressourcentypen"};
    QPushButton fetch{"Ressourcen laden"};
    int resourceRequest = 0;
    QTableWidget entries, programList, roomList, assignments;
    QLineEdit path;
    QCheckBox force{"Programmupdate erzwingen"}, skip{"Programmupdate überspringen"};
};
