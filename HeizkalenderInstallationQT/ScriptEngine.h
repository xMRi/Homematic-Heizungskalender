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
#include <QNetworkAccessManager>
#include <functional>

// Verbindung zu /rega.exe für die Abfragen, Raumtests und Änderungen einer Sitzung.
class ScriptEngine : public QObject
{
public:
	// Das erste Argument enthält die ReGa-Ausgabe, das zweite im Fehlerfall den Meldungstext.
	using Completion = std::function<void(QByteArray, QString)>;
	ScriptEngine(QUrl endpoint, QString user, QString password, QObject* parent);
	void execute(QByteArray const& script, Completion complete);

private:
	QNetworkAccessManager network;
	QUrl endpoint;
};
