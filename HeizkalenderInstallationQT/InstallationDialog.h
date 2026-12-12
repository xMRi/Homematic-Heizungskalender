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
#include "InstallationPlan.h"
#include "WGetEngine.h"
#include "ScriptEngine.h"
#include <QtWidgets>

// Das PropertySheet der MFC-Version entspricht hier der linken Navigation mit einem Stapel von Seiten.
// InstallationWindow ergänzt die Verbindung zur CCU. Die Raumfunktionen stehen in RoomDialog.cpp.
class InstallationDialog : public QWidget
{
public:
	InstallationDialog();

protected:
	void openInstallation(Snapshot vars, Snapshot progs, bool simulate);
	void closeInstallation();
	bool review();
	bool confirmDiscard();
	void closeEvent(QCloseEvent* event) override;
	InstallationOptions options;
	InstallationPlan plan;
	QListWidget navigation;
	QStackedWidget pages;
	QVBoxLayout* connectionLayout;
	QTableWidget devices;
	QPushButton apply{"Speichern"};
	QLineEdit path;
	QPushButton browse{"Ordner wählen …"};
	ScriptEngine* connection = nullptr;
	QStringList temperatureVariables, switchVariables;
	QLabel status;

private:
	void reload();
	void refreshTables();
	void refreshPrograms();
	void showVariable(int row);
	void editRoom(int row);
	void removeRoom();
	void changeRoomReferences(QString const& oldKey, QString const& newKey);
	void appendRoom(QStringList const& variable, QString const& info);
	void assignRooms();
	void addResource();
	QPushButton* addResourceButton;
	void removeAssignment();
	void saveAssignments();
	void readResources();
	// variables und programs sind der eingelesene Bestand. Die Seiten bearbeiten gemeinsam desired.
	// initialValues hält die Ausgangswerte für die Rückfrage beim Abbrechen fest.
	Snapshot variables, programs, desired, initialValues;
	bool simulation = false;
	// Besuchte Seiten merken, damit review vor ungeprüften Änderungen warnen kann.
	QSet<int> visited;
	void warnDowngrade();
	QWidget calendarForm;
	QComboBox mode;
	QLabel modeStatus;
	QFormLayout* credentials;
	QMap<QString, QLineEdit*> fields;
	QMap<QString, QCheckBox*> flags;
	QList<QLineEdit*> curve;
	WGetEngine calendar;
	QCheckBox allTypes{"Alle ChurchTools-Ressourcentypen"};
	QPushButton fetch{"Ressourcen laden"};
	// Die laufende Nummer verhindert, dass eine verspätete Antwort die neue Kalenderauswahl verändert.
	int resourceRequest = 0;
	QTableWidget entries, programList, roomList, assignments;
	QCheckBox force{"Programmupdate erzwingen"}, skip{"Programmupdate überspringen"};
};
