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

#include "ScriptEngine.h"
#include <QAuthenticator>
#include <QNetworkReply>
#include <QUuid>

// Die Zugangsdaten je Anfrage nur einmal und nur für die eingestellte CCU übergeben.
ScriptEngine::ScriptEngine(QUrl url, QString user, QString password, QObject* parent) : QObject(parent), endpoint(url)
{
	connect(&network, &QNetworkAccessManager::authenticationRequired, this,
			[this, user, password](QNetworkReply* reply, QAuthenticator* auth)
	{
		if (reply->url() == endpoint && !reply->property("credentialsSent").toBool())
		{
			reply->setProperty("credentialsSent", true);
			auth->setUser(user);
			auth->setPassword(password);
		}
	});
}

// Das ReGa-Skript asynchron senden. Der Aufrufer erhält die Ausgabe oder eine Fehlermeldung.
void ScriptEngine::execute(QByteArray const& script, Completion complete)
{
	// Eindeutige Marken vor und hinter dem Skript machen abgebrochene Antworten erkennbar.
	auto const id = QUuid::createUuid().toByteArray();
	auto const start = "<<Start:" + id + ">>\n";
	auto const end = "<<Ende:" + id + ">>\n";
	QNetworkRequest request(endpoint);
	request.setRawHeader("Content-Type", "text/xml");
	request.setRawHeader("User-Agent", "HeizkalenderInstallation/1.0");
	request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
	request.setTransferTimeout(5000);
	auto* reply = network.post(request, "Write(\"" + start + "\");\n" + script + "\nWrite(\"" + end + "\");\n");
	connect(reply, &QNetworkReply::finished, this, [reply, start, end, complete]
	{
		reply->deleteLater();
		if (reply->error() != QNetworkReply::NoError)
		{
			complete({}, reply->errorString());
			return;
		}
		if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200)
		{
			complete({}, QStringLiteral("Unerwarteter HTTP-Status %1")
							 .arg(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()));
			return;
		}
		// ReGa hängt an die Skriptausgabe einen XML-Block an. Auch bei HTTP 200
		// kann das Skript abgebrochen sein. Deshalb beide Ausgabemarken prüfen.
		auto body = reply->readAll();
		auto const xml =
			body.toLower().lastIndexOf("<xml><exec>/rega.exe</exec><sessionid></sessionid><httpuseragent>user-agent:");
		if (xml >= 0)
			body.truncate(xml);
		body.replace("\r\n", "\n");
		if (xml < 0 || !body.startsWith(start) || !body.endsWith(end))
		{
			complete({}, QStringLiteral("Unvollständige ReGa-Antwort"));
			return;
		}
		complete(body.mid(start.size(), body.size() - start.size() - end.size()), {});
	});
}
