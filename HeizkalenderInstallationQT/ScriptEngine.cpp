// SPDX-License-Identifier: GPL-3.0-or-later
#include "ScriptEngine.h"
#include <QAuthenticator>
#include <QNetworkReply>
#include <QUuid>

ScriptEngine::ScriptEngine(QUrl url, QString user, QString password, QObject *parent)
    : QObject(parent), endpoint(url)
{
    connect(&network, &QNetworkAccessManager::authenticationRequired, this,
            [this, user, password](QNetworkReply *reply, QAuthenticator *auth) {
        if (reply->url() == endpoint && !reply->property("credentialsSent").toBool()) {
            reply->setProperty("credentialsSent", true);
            auth->setUser(user);
            auth->setPassword(password);
        }
    });
}

void ScriptEngine::execute(const QByteArray &script, Completion complete)
{
    const auto id = QUuid::createUuid().toByteArray();
    const auto start = "<<Start:" + id + ">>\n";
    const auto end = "<<Ende:" + id + ">>\n";
    QNetworkRequest request(endpoint);
    request.setRawHeader("Content-Type", "text/xml");
    request.setRawHeader("User-Agent", "HeizkalenderInstallation/1.0");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(5000);
    auto *reply = network.post(request, "Write(\"" + start + "\");\n" + script + "\nWrite(\"" + end + "\");\n");
    connect(reply, &QNetworkReply::finished, this, [reply, start, end, complete] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            complete({}, reply->errorString());
            return;
        }
        if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) {
            complete({}, QStringLiteral("Unerwarteter HTTP-Status %1").arg(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()));
            return;
        }
        auto body = reply->readAll();
        const auto xml = body.toLower().lastIndexOf("<xml><exec>/rega.exe</exec><sessionid></sessionid><httpuseragent>user-agent:");
        if (xml >= 0)
            body.truncate(xml);
        body.replace("\r\n", "\n");
        if (xml < 0 || !body.startsWith(start) || !body.endsWith(end)) {
            complete({}, QStringLiteral("Unvollständige ReGa-Antwort"));
            return;
        }
        complete(body.mid(start.size(), body.size() - start.size() - end.size()), {});
    });
}
