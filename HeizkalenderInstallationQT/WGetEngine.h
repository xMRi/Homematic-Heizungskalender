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
#include <QtNetwork>
#include <functional>

// Beide Kalenderdienste liefern dem Dialog dieselbe Zuordnung von Ressourcen-ID zu Anzeigename.
class WGetEngine : public QNetworkAccessManager
{
public:
	using Result = std::function<void(QMap<int, QString>, QString)>;
	using QNetworkAccessManager::QNetworkAccessManager;
	void readChurchTools(QString community, QString token, bool allTypes, Result result);
	void readChurchDesk(QString organization, QString token, Result result);

private:
	void fetch(QUrl url, std::function<void(QJsonDocument, QString)> done);
};
