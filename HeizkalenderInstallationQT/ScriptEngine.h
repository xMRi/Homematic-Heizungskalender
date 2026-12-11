// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QNetworkAccessManager>
#include <functional>

class ScriptEngine : public QObject {
public:
    using Completion = std::function<void(QByteArray, QString)>;
    ScriptEngine(QUrl endpoint, QString user, QString password, QObject *parent);
    void execute(const QByteArray &script, Completion complete);
private:
    QNetworkAccessManager network;
    QUrl endpoint;
};
