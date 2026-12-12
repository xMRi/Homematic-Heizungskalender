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

#include "ConnectionProfiles.h"
#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#endif

// Prüfen, ob ein gespeichertes Profil ersetzt werden soll. Ein Passwortwechsel erzeugt kein neues Profil.
bool ConnectionProfile::sameConnection(ConnectionProfile const& other) const
{
	return host.compare(other.host, Qt::CaseInsensitive) == 0 && port == other.port && secure == other.secure &&
		   user == other.user && prefix == other.prefix;
}

// Das Passwort mit dem Windows-Benutzerkonto schützen. Bei einem Fehler keinen Klartext speichern.
bool ConnectionProfile::setPassword(QString const& password)
{
	protectedPassword.clear();
	if (password.isEmpty())
		return true;
#ifdef Q_OS_WIN
	QByteArray bytes = password.toUtf8();
	DATA_BLOB input{DWORD(bytes.size()), reinterpret_cast<BYTE*>(bytes.data())}, output{};
	if (!CryptProtectData(&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output))
		return false;
	protectedPassword = QByteArray(reinterpret_cast<char*>(output.pbData), output.cbData);
	LocalFree(output.pbData);
	return true;
#else
	return false;
#endif
}

// Das Passwort für die Anmeldung entschlüsseln. Bei fehlendem Zugriff bleibt das Eingabefeld leer.
QString ConnectionProfile::password() const
{
#ifdef Q_OS_WIN
	if (!protectedPassword.isEmpty())
	{
		DATA_BLOB input{DWORD(protectedPassword.size()),
						reinterpret_cast<BYTE*>(const_cast<char*>(protectedPassword.constData()))},
			output{};
		if (CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output))
		{
			QString result = QString::fromUtf8(reinterpret_cast<char*>(output.pbData), output.cbData);
			SecureZeroMemory(output.pbData, output.cbData);
			LocalFree(output.pbData);
			return result;
		}
	}
#endif
	return {};
}

// Zuerst die Qt-Profile lesen. Sind noch keine vorhanden, die Einstellungen der MFC-Version übernehmen.
QList<ConnectionProfile> loadProfiles()
{
	QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, "xMRi-Software", "HeizkalenderInstallationQT");
	QList<ConnectionProfile> profiles;
	int const count = settings.beginReadArray("Connections");
	for (int i = 0; i < count && i < 10; ++i)
	{
		settings.setArrayIndex(i);
		profiles.append({settings.value("Host").toString(), settings.value("UserName").toString(),
						 settings.value("Prefix").toString(), settings.value("CloudMatic").toBool(),
						 settings.value("Port", 8181).toInt(), settings.value("ProtectedPassword").toByteArray()});
	}
	settings.endArray();
#ifdef Q_OS_WIN
	if (profiles.isEmpty())
	{
		QSettings old(QSettings::defaultFormat(), QSettings::UserScope, "xMRi-Software", "Heizkalender Installation");
		// Die letzte Verbindung und die nummerierten Einträge der alten Version haben unterschiedliche Schlüssel.
		auto read = [&](QString group, QString suffix)
		{
			auto value = [&](QString key) { return old.value(group + "/" + key + suffix); };
			ConnectionProfile p;
			p.host = value("Host").toString();
			p.user = value("UserName").toString();
			p.prefix = value("Prefix").toString();
			p.secure = value("CloudMatic").toBool();
			p.port =
				old.value(p.secure ? "Connection/PortCloudMatic" : "Connection/Port", p.secure ? 44381 : 8181).toInt();
			if (p.host.isEmpty())
				return;
			for (auto const& existing : profiles)
				if (p.sameConnection(existing))
					return;
			p.setPassword(value("Password").toString());
			profiles.append(p);
		};
		read("Connection", {});
		for (int i = 1; i <= old.value("MRU/Count").toInt() && profiles.size() < 10 && i <= 10; ++i)
			read("MRU", QString::number(i));
	}
#endif
	return profiles;
}

// Die Profile in der übergebenen Reihenfolge speichern und Schreibfehler an den Aufrufer melden.
bool saveProfiles(QList<ConnectionProfile> const& profiles)
{
	QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, "xMRi-Software", "HeizkalenderInstallationQT");
	settings.beginWriteArray("Connections", profiles.size());
	for (int i = 0; i < profiles.size(); ++i)
	{
		auto const& p = profiles.at(i);
		settings.setArrayIndex(i);
		settings.setValue("Host", p.host);
		settings.setValue("UserName", p.user);
		settings.setValue("Prefix", p.prefix);
		settings.setValue("CloudMatic", p.secure);
		settings.setValue("Port", p.port);
		settings.setValue("ProtectedPassword", p.protectedPassword);
	}
	settings.endArray();
	settings.sync();
	return settings.status() == QSettings::NoError;
}
