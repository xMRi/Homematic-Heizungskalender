// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "InstallationPlan.h"
#include "WGetEngine.h"
#include "ScriptEngine.h"
#include <QtWidgets>

class InstallationDialog : public QWidget {
public:
    InstallationDialog();
protected:
    void openInstallation(Snapshot vars, Snapshot progs, bool simulate);
    void closeInstallation();
    bool review();
    bool confirmDiscard();
    void closeEvent(QCloseEvent *event) override;
    InstallationOptions options;
    InstallationPlan plan;
    QListWidget navigation;
    QStackedWidget pages;
    QVBoxLayout *connectionLayout;
    QTableWidget devices;
    QPushButton apply{"Speichern"};
    QLineEdit path;
    QPushButton browse{"Ordner wählen …"};
    ScriptEngine *connection=nullptr;
    QStringList temperatureVariables, switchVariables;
    QLabel status;
private:
    void reload();
    void refreshTables();
    void refreshPrograms();
    void showVariable(int row);
    void editRoom(int row);
    void removeRoom();
    void changeRoomReferences(const QString &oldKey, const QString &newKey);
    void appendRoom(const QStringList &variable, const QString &info);
    void assignRooms();
    void addResource();
    QPushButton *addResourceButton;
    void removeAssignment();
    void saveAssignments();
    void readResources();
    Snapshot variables, programs, desired, initialValues;
    bool simulation = false;
    QSet<int> visited;
    void warnDowngrade();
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
    QCheckBox force{"Programmupdate erzwingen"}, skip{"Programmupdate überspringen"};
};
