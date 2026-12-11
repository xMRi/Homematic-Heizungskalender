// SPDX-License-Identifier: GPL-3.0-or-later
#include "WGetEngine.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrlQuery>

void WGetEngine::fetch(QUrl url, std::function<void(QJsonDocument, QString)> done)
{
    QNetworkRequest request(url);
    request.setTransferTimeout(10000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::SameOriginRedirectPolicy);
    auto *reply = get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError || status != 200) {
            // Die URL enthält das API-Token und darf nicht in der Fehlermeldung erscheinen.
            done({}, QString("Kalenderabfrage fehlgeschlagen (HTTP %1, Netzwerkfehler %2)").arg(status).arg(int(reply->error())));
            return;
        }
        QJsonParseError error;
        auto document = QJsonDocument::fromJson(reply->readAll(), &error);
        done(document, error.error == QJsonParseError::NoError ? QString() : error.errorString());
    });
}

void WGetEngine::readChurchTools(QString community, QString token, bool allTypes, Result result)
{
    static const QRegularExpression subdomain("^[A-Za-z0-9-]+$");
    if (!subdomain.match(community).hasMatch()) {
        result({}, "Ungültiger Gemeindename");
        return;
    }
    QUrl url("https://" + community + ".church.tools/api/resource/masterdata");
    QUrlQuery query;
    query.addQueryItem("login_token", token);
    url.setQuery(query);
    fetch(url, [allTypes, result](QJsonDocument doc, QString error) {
        auto data = doc.object()["data"].toObject();
        if (!error.isEmpty() || !data["resources"].isArray() || !data["resourceTypes"].isArray()) {
            result({}, error.isEmpty() ? QString("Ungültige ChurchTools-Ressourcenliste") : error);
            return;
        }
        QSet<int> types;
        for (auto entry : data["resourceTypes"].toArray()) {
            auto type = entry.toObject();
            auto name = type["name"].toString().toUpper();
            if (allTypes || name.contains("RAUM") || name.contains("RÄUME"))
                types.insert(type["id"].toInt());
        }
        QMap<int, QString> rooms;
        for (auto entry : data["resources"].toArray()) {
            auto room = entry.toObject();
            if (room["id"].toInt() > 0 && types.contains(room["resourceTypeId"].toInt()))
                rooms.insert(room["id"].toInt(), room["name"].toString());
        }
        result(rooms, {});
    });
}

void WGetEngine::readChurchDesk(QString organization, QString token, Result result)
{
    QUrl url("https://api2.churchdesk.com/api/v3.0.0/events/resources");
    QUrlQuery query;
    query.addQueryItem("organizationId", organization);
    query.addQueryItem("partnerToken", token);
    url.setQuery(query);
    fetch(url, [result](QJsonDocument doc, QString error) {
        if (!error.isEmpty() || !doc.isArray()) {
            result({}, error.isEmpty() ? QString("Ungültige ChurchDesk-Ressourcenliste") : error);
            return;
        }
        QMap<int, QString> rooms;
        for (auto entry : doc.array()) {
            auto room = entry.toObject();
            if (room["color"].toInt() && room["id"].toInt() > 0)
                rooms.insert(room["id"].toInt(), room["name"].toString());
        }
        result(rooms, {});
    });
}
