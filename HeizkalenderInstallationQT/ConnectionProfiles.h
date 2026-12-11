// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QtCore>

struct ConnectionProfile {
    QString host, user, prefix;
    bool secure = false;
    int port = 8181;
    QByteArray protectedPassword;
    bool sameConnection(const ConnectionProfile &other) const;
    bool setPassword(const QString &password);
    QString password() const;
};

QList<ConnectionProfile> loadProfiles();
bool saveProfiles(const QList<ConnectionProfile> &profiles);
