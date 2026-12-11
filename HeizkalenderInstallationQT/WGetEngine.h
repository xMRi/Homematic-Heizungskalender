// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QtNetwork>
#include <functional>

class WGetEngine : public QNetworkAccessManager {
public:
    using Result = std::function<void(QMap<int, QString>, QString)>;
    using QNetworkAccessManager::QNetworkAccessManager;
    void readChurchTools(QString community, QString token, bool allTypes, Result result);
    void readChurchDesk(QString organization, QString token, Result result);
private:
    void fetch(QUrl url, std::function<void(QJsonDocument, QString)> done);
};
