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

// Gespeicherte CCU-Verbindung einschließlich Präfix und geschütztem Passwort.
struct ConnectionProfile
{
	QString host, user, prefix;
	bool secure = false;
	int port = 8181;
	QByteArray protectedPassword;
	bool sameConnection(ConnectionProfile const& other) const;
	bool setPassword(QString const& password);
	QString password() const;
};

QList<ConnectionProfile> loadProfiles();
bool saveProfiles(QList<ConnectionProfile> const& profiles);
