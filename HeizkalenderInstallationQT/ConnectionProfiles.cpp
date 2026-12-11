// SPDX-License-Identifier: GPL-3.0-or-later
#include "ConnectionProfiles.h"
#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#endif

bool ConnectionProfile::sameConnection(const ConnectionProfile &other) const
{
    return host.compare(other.host, Qt::CaseInsensitive)==0 && port==other.port
        && secure==other.secure && user==other.user && prefix==other.prefix;
}

bool ConnectionProfile::setPassword(const QString &password)
{
    protectedPassword.clear();
    if (password.isEmpty()) return true;
#ifdef Q_OS_WIN
    QByteArray bytes = password.toUtf8();
    DATA_BLOB input{DWORD(bytes.size()),reinterpret_cast<BYTE *>(bytes.data())}, output{};
    if (!CryptProtectData(&input,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&output))
        return false;
    protectedPassword = QByteArray(reinterpret_cast<char *>(output.pbData), output.cbData);
    LocalFree(output.pbData);
    return true;
#else
    return false;
#endif
}

QString ConnectionProfile::password() const
{
#ifdef Q_OS_WIN
    if (!protectedPassword.isEmpty()) {
        DATA_BLOB input{DWORD(protectedPassword.size()),reinterpret_cast<BYTE *>(const_cast<char *>(protectedPassword.constData()))}, output{};
        if (CryptUnprotectData(&input,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&output)) {
            QString result=QString::fromUtf8(reinterpret_cast<char *>(output.pbData), output.cbData);
            SecureZeroMemory(output.pbData,output.cbData);
            LocalFree(output.pbData);
            return result;
        }
    }
#endif
    return {};
}

QList<ConnectionProfile> loadProfiles()
{
    QSettings settings(QSettings::defaultFormat(),QSettings::UserScope,"xMRi-Software","HeizkalenderInstallationQT");
    QList<ConnectionProfile> profiles;
    const int count=settings.beginReadArray("Connections");
    for (int i=0;i<count && i<10;++i) {
        settings.setArrayIndex(i);
        profiles.append({settings.value("Host").toString(), settings.value("UserName").toString(),
            settings.value("Prefix").toString(), settings.value("CloudMatic").toBool(),
            settings.value("Port",8181).toInt(),settings.value("ProtectedPassword").toByteArray()});
    }
    settings.endArray();
#ifdef Q_OS_WIN
    if (profiles.isEmpty()) {
        QSettings old(QSettings::defaultFormat(),QSettings::UserScope,"xMRi-Software","Heizkalender Installation");
        auto read = [&](QString group,QString suffix) {
            auto value = [&](QString key){ return old.value(group+"/"+key+suffix); };
            ConnectionProfile p;
            p.host=value("Host").toString();
            p.user=value("UserName").toString();
            p.prefix=value("Prefix").toString();
            p.secure=value("CloudMatic").toBool();
            p.port=old.value(p.secure ? "Connection/PortCloudMatic" : "Connection/Port",p.secure ? 44381 : 8181).toInt();
            if (p.host.isEmpty()) return;
            for (const auto &existing : profiles) if (p.sameConnection(existing)) return;
            p.setPassword(value("Password").toString());
            profiles.append(p);
        };
        read("Connection",{});
        for (int i=1;i<=old.value("MRU/Count").toInt() && profiles.size()<10 && i<=10;++i)
            read("MRU",QString::number(i));
    }
#endif
    return profiles;
}

bool saveProfiles(const QList<ConnectionProfile> &profiles)
{
    QSettings settings(QSettings::defaultFormat(),QSettings::UserScope,"xMRi-Software","HeizkalenderInstallationQT");
    settings.beginWriteArray("Connections",profiles.size());
    for (int i=0;i<profiles.size();++i) {
        const auto &p=profiles.at(i);
        settings.setArrayIndex(i);
        settings.setValue("Host",p.host);
        settings.setValue("UserName",p.user);
        settings.setValue("Prefix",p.prefix);
        settings.setValue("CloudMatic",p.secure);
        settings.setValue("Port",p.port);
        settings.setValue("ProtectedPassword",p.protectedPassword);
    }
    settings.endArray();
    settings.sync();
    return settings.status()==QSettings::NoError;
}
