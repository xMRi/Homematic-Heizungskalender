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
#include "InstallationDialog.h"
#include "ConnectionProfiles.h"
#include <QSaveFile>

// Wie in der MFC-Version je Abfrage den letzten Stand im temporären Verzeichnis aufbewahren.
// Erst nach vollständigem Schreiben das bisherige Protokoll ersetzen.
static bool writeCcuLog(QString const& path, QByteArray const& data)
{
	// In gemeinsam genutzten Temp-Verzeichnissen keinen fremden Verknüpfungen folgen.
	if (QFileInfo(path).isSymLink())
		return false;
	QSaveFile file(path);
	if (!file.open(QIODevice::WriteOnly))
		return false;
#ifdef Q_OS_UNIX
	// Die Daten können Zugangsdaten des Kalenders enthalten.
	if (!file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner))
		return false;
#endif
	return file.write(data) == data.size() && file.commit();
}

// Ein Protokollfehler soll die laufende CCU-Abfrage oder Aktualisierung nicht abbrechen.
static void logCcuData(QWidget* parent, QString const& name, QByteArray const& data)
{
	auto const path = QDir::temp().filePath("HeizkalenderInstallationQT_" + name + ".log");
	if (!writeCcuLog(path, data))
		QMessageBox::warning(parent, "CCU-Protokoll",
							 "Protokoll konnte nicht geschrieben werden. Der Vorgang wird fortgesetzt.\n" +
								 QDir::toNativeSeparators(path));
}

// Standarddialoge auch bei einem statischen Qt ohne Sprachpakete übersetzen.
class GermanButtons final : public QTranslator
{
public:
	// Qt fragt vor dem Einbinden ab, ob Übersetzungen vorhanden sind.
	bool isEmpty() const override
	{
		return false;
	}

	// Nur bekannte Standardtexte übersetzen. Das & kennzeichnet das Tastenkürzel.
	QString translate(char const* context, char const* source, char const*, int) const override
	{
		QByteArrayView const scope(context);
		if (scope != "QPlatformTheme" && scope != "QDialogButtonBox" && scope != "QMessageBox" &&
			scope != "QInputDialog" && scope != "QFileDialog")
			return {};
		static QMap<QString, QString> const labels{{"Cancel", "Abbrechen"},
												   {"Yes", "Ja"},
												   {"No", "Nein"},
												   {"Save", "Speichern"},
												   {"Close", "Schließen"},
												   {"Open", "Öffnen"},
												   {"Retry", "Wiederholen"},
												   {"Show Details...", "Details anzeigen …"},
												   {"Hide Details...", "Details ausblenden …"},
												   {"Choose", "Auswählen"},
												   {"Select Folder", "Ordner auswählen"}};
		auto key = QString::fromUtf8(source);
		bool const shortcut = key.contains('&');
		auto label = labels.value(key.remove('&'));
		if (shortcut && !label.isEmpty())
			label.prepend('&');
		return label;
	}
};

// Ohne Pfadangabe im EXE-Verzeichnis suchen. Einen explizit leeren Pfad zur Prüfung weiterreichen.
static QString startupDirectory()
{
	QString path = QCoreApplication::applicationDirPath();
#ifdef Q_OS_LINUX
	// Ein AppImage wird temporär eingehängt. Die HSC-Dateien liegen neben dem Image.
	if (qEnvironmentVariableIsSet("APPDIR") && !qEnvironmentVariableIsEmpty("APPIMAGE"))
		path = QFileInfo(qEnvironmentVariable("APPIMAGE")).absolutePath();
#endif
	for (auto const& arg : QCoreApplication::arguments().mid(1))
	{
		if (!arg.startsWith('-') && !arg.startsWith('/'))
			continue;
		auto const key = arg.mid(1).section(':', 0, 0).toLower();
		if (key == "scripts" || key == "skripte" || key == "scripte")
			path = arg.section(':', 1).trimmed();
	}
	return path.isEmpty() ? QString() : QDir(path).absolutePath();
}

// Wie bei InitInstance der MFC-Version laufen hier Start, Verbindung und Speichern zusammen.
// Die gemeinsamen Seiten und die Prüfung vor dem Speichern liegen in InstallationDialog.
class InstallationWindow : public InstallationDialog
{
public:
	// Die Seite „Verbinden“ ergänzen und die Schaltflächen mit ihren Aktionen verbinden.
	InstallationWindow()
	{
		setWindowTitle("HeizkalenderInstallationQT");
		auto* connectionRow = new QHBoxLayout;
		connectionLayout->insertLayout(0, connectionRow);
		auto* form = new QFormLayout;
		auto* column = new QVBoxLayout;
		connectionRow->addLayout(column, 1);
		column->addLayout(form);
		auto* logo = new QLabel;
		logo->setPixmap(QPixmap(":/installer/logo.png"));
		connectionRow->addWidget(logo, 0, Qt::AlignTop | Qt::AlignRight);
		prefix.setPlaceholderText("Leer für die Standardinstallation");
		host.setEditable(true);
		host.setInsertPolicy(QComboBox::NoInsert);
		host.setCompleter(nullptr);
		form->addRow("CCU-Host", &host);
		form->addRow("CloudMatic (HTTPS)", &secure);
		port.setRange(1, 65535);
		port.setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
		port.setValue(8181);
		form->addRow("Port", &port);
		form->addRow("Benutzer", &user);
		password.setEchoMode(QLineEdit::Password);
		form->addRow("Passwort", &password);
		form->addRow("Präfix für Variablen und Programme", &prefix);
		auto* paths = new QHBoxLayout;
		paths->addWidget(&path);
		paths->addWidget(&browse);
		form->addRow("Skriptverzeichnis", paths);
		connect(&browse, &QPushButton::clicked, this, [this]
		{
			auto const dir = QFileDialog::getExistingDirectory(this, "Skriptverzeichnis", path.text());
			if (!dir.isEmpty())
				path.setText(dir);
		});
		form->addRow(&load);
		alignConnectionFields(form, column);
		options.directory = startupDirectory();
		for (auto const& arg : QCoreApplication::arguments().mid(1))
		{
			if (!arg.startsWith('-') && !arg.startsWith('/'))
				continue;
			auto const key = arg.mid(1).section(':', 0, 0).toLower();
			if (key == "force" || key == "updateerzwingen")
				options.force = true;
			if (key == "noupdate" || key == "keinupdate")
				options.skipPrograms = true;
			if (key == "simulation")
				simulationMode = true;
			if (key == "export")
				exportPrograms = true;
		}
		auto* version = new QLabel;
		auto font = version->font();
		font.setBold(true);
		version->setFont(font);
		auto* versionRow = new QHBoxLayout;
		connectionLayout->addLayout(versionRow);
		versionRow->addWidget(version, 1);
		auto* about = new QPushButton("Info …");
		versionRow->addWidget(about);
		connect(about, &QPushButton::clicked, this, [this, version]
		{
			QMessageBox::about(
				this, "Informationen zur Heizkalender Installation",
				"<b>Heizkalender Installation<br>" + version->text().toHtmlEscaped() +
					"<br>Copyright © 2026 Martin Richter (xMRi-Software)</b>"
					"<p>Dieses Programm ist freie Software im Sinne der GNU General Public License (GPL) Version 3 oder neuer.</p>"
					"<p>Sie dürfen dieses Programm verwenden, verändern und weiterverbreiten, sofern die Bedingungen der GPL eingehalten werden.</p>"
					"<p>Dieses Programm wird OHNE JEGLICHE GEWÄHRLEISTUNG bereitgestellt. Die Nutzung erfolgt auf eigene Verantwortung.</p>"
					"<a href=\"https://www.gnu.org/licenses/\">Lizenz</a> · "
					"<a href=\"https://github.com/xMRi/Homematic-Heizungskalender\">Projekt auf GitHub</a>");
		});
		auto updateVersion = [this, version]
		{
			auto const stand = readScriptPackage(path.text()).newest;
			version->setText(QString("Version %1 - Softwarestand vom: %2")
								 .arg(QCoreApplication::applicationVersion().section('.', 0, 2),
									  stand.isValid() ? stand.toString("dd.MM.yyyy") : "nicht ermittelbar"));
		};
		path.setText(options.directory);
		updateVersion();
		connect(&path, &QLineEdit::editingFinished, this, updateVersion);
		connect(&browse, &QPushButton::clicked, this, updateVersion);
		connect(&load, &QPushButton::clicked, this, updateVersion);
		for (auto* edit : {&prefix, &user, &password})
			connect(edit, &QLineEdit::textChanged, this, [this] { reset(); });
		connect(&host, &QComboBox::currentTextChanged, this, [this] { reset(); });
		connect(host.lineEdit(), &QLineEdit::textEdited, &password, &QLineEdit::clear);
		connect(&host, &QComboBox::activated, this, [this](int index) { selectProfile(index); });
		connect(&port, &QSpinBox::valueChanged, this, [this] { reset(); });
		connect(&secure, &QCheckBox::toggled, this, [this](bool on)
		{
			reset();
			port.setValue(on ? 44381 : 8181);
		});
		connect(&apply, &QPushButton::clicked, this, [this]
		{
			if (review())
				save();
		});
		if (simulationMode)
		{
			setWindowTitle("HeizkalenderInstallationQT – Simulation");
			for (int i = 0; i < 5; ++i)
				form->setRowVisible(i, false);
			load.setText("Simulation neu laden");
			connect(&load, &QPushButton::clicked, this, [this]
			{
				if (!confirmDiscard())
					return;
				if (!prefix.isEnabled())
					reset();
				else
					ConnectToSimulation();
			});
			ConnectToSimulation();
			return;
		}
		connect(&load, &QPushButton::clicked, this, [this]
		{
			if (connection)
			{
				if (confirmDiscard())
					reset();
			}
			else
				ConnectToCCU();
		});
		profiles = loadProfiles();
		populateHosts();
		if (!profiles.isEmpty())
			selectProfile(0);
	}

private:
	// In der Auswahlliste die Profile unterscheiden, im Eingabefeld nur den Host anzeigen.
	void populateHosts()
	{
		QSignalBlocker blocker(&host);
		host.clear();
		for (auto const& p : profiles)
		{
			QString label = QString("%1://%2:%3").arg(p.secure ? "https" : "http", p.host).arg(p.port);
			if (!p.user.isEmpty())
				label += " · " + p.user;
			if (!p.prefix.isEmpty())
				label += " · " + p.prefix;
			host.addItem(label);
		}
		if (!profiles.isEmpty())
			host.setEditText(profiles.first().host);
	}

	// Alle Verbindungsdaten des gewählten Profils in die Eingabefelder übernehmen.
	void selectProfile(int index)
	{
		if (index < 0 || index >= profiles.size())
			return;
		auto const& p = profiles.at(index);
		host.setEditText(p.host);
		secure.setChecked(p.secure);
		port.setValue(p.port);
		user.setText(p.user);
		password.setText(p.password());
		prefix.setText(p.prefix);
		reset();
	}

	// Nach erfolgreichem Einlesen die Verbindung an die Spitze der letzten zehn Profile setzen.
	void rememberConnection()
	{
		ConnectionProfile p{host.currentText().trimmed(), user.text(),  prefix.text(),
							secure.isChecked(),           port.value(), {}};
		bool const passwordSaved = p.setPassword(password.text());
		profiles.removeIf([&](ConnectionProfile const& other) { return p.sameConnection(other); });
		profiles.prepend(p);
		if (profiles.size() > 10)
			profiles.removeLast();
		populateHosts();
		if (!saveProfiles(profiles))
			status.setText(status.text() + " · Verbindungsprofil konnte nicht gespeichert werden.");
		else if (!passwordSaved)
			status.setText(status.text() + " · Bitte das Passwort beim nächsten Start erneut eingeben.");
	}

	// Während der Sitzung die Verbindungsdaten sperren und die Beschriftung der Taste anpassen.
	void setConnected(bool active)
	{
		for (QWidget* widget : QList<QWidget*>{&host, &user, &password, &prefix, &secure, &port})
			widget->setEnabled(!active);
		load.setText(active ? (connection ? "Verbindung trennen" : "Simulation schließen")
							: (simulationMode ? "Simulation neu laden" : "Verbinden mit der CCU"));
	}

	// Die Sitzung beenden und alle Daten verwerfen, die zur bisherigen Verbindung gehören.
	void reset()
	{
		if (connection)
			connection->deleteLater();
		connection = nullptr;
		setConnected(false);
		navigation.setEnabled(true);
		m_lstSysVars.clear();
		m_lstPrograms.clear();
		closeInstallation();
		options.prefix = prefix.text();
		status.clear();
	}

	// Erst nach Prüfung aller Pflichtskripte den Ordner für diese Sitzung übernehmen.
	bool selectDirectory()
	{
		QDir directory(path.text().trimmed());
		auto const package = readScriptPackage(path.text());
		if (!package.error.isEmpty())
		{
			QMessageBox::critical(this, "Skripte prüfen", package.error);
			path.setFocus();
			return false;
		}
		options.directory = directory.absolutePath();
		return true;
	}

	// Für Variablen gilt das Präfix vor HK. Bei Programmen sind zusätzlich die Tools zu beachten.
	bool matches(QString const& name, bool program) const
	{
		return program ? matchesProgram(name, options.prefix) : name.startsWith(options.prefix + "HK");
	}

	// Aus dem gemeinsamen Simulationsbestand die Daten für das gewählte Präfix herausfiltern.
	template <class TList> TList scoped(TList const& source, bool program) const
	{
		TList result;
		for (auto it = source.cbegin(); it != source.cend(); ++it)
			if (matches(it.key(), program))
				result.insert(it.key(), it.value());
		return result;
	}

	// Den lokal gespeicherten Stand laden und dieselben Dialogseiten wie bei einer CCU öffnen.
	void ConnectToSimulation()
	{
		reset();
		if (!selectDirectory())
			return;
		QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, "xMRi-Software",
						   "HeizkalenderInstallationQT");
		auto const stored = settings.value("Simulation/Snapshot").toByteArray();
		if (stored.isEmpty())
			QMessageBox::information(this, "Simulation", "Die Simulation arbeitet lokal ohne Verbindung zur CCU.");
		else
		{
			auto const choice = QMessageBox::question(this, "Simulation",
				"Gespeicherte Simulation laden? Mit Nein beginnen Sie neu und ersetzen den bisherigen Stand erst beim Speichern.",
				QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::Yes);
			if (choice == QMessageBox::Cancel)
				return;
			if (choice == QMessageBox::Yes)
			{
				QDataStream reader(stored);
				reader.setVersion(QDataStream::Qt_6_0);
				reader >> m_lstSysVars >> m_lstPrograms;
				if (reader.status() != QDataStream::Ok)
				{
					status.setText("Simulationsdaten können nicht gelesen werden.");
					return;
				}
			}
		}
		openInstallation(scoped(m_lstSysVars, false), scoped(m_lstPrograms, true), true);
		setConnected(true);
		status.setText("Simulation geöffnet");
	}

	// Adresse, Port und Präfix prüfen und die erste ReGa-Abfrage anstoßen.
	void ConnectToCCU()
	{
		reset();
		if (!selectDirectory())
			return;
		QUrl url;
		url.setScheme(secure.isChecked() ? "https" : "http");
		QString const address = host.currentText().trimmed();
		if (address.contains("://"))
		{
			QUrl const input(address);
			if (!input.isValid() || (input.scheme() != "http" && input.scheme() != "https") ||
				!input.userInfo().isEmpty() || input.hasQuery() || input.hasFragment() ||
				(!input.path().isEmpty() && input.path() != "/" && input.path() != "/rega.exe"))
			{
				status.setText("Bitte CCU-Host oder HTTP(S)-Adresse mit optionalem Port angeben.");
				return;
			}
			secure.setChecked(input.scheme() == "https");
			if (input.port() > 0)
				port.setValue(input.port());
			host.setEditText(input.host());
			url.setScheme(input.scheme());
		}
		url.setHost(host.currentText().trimmed());
		url.setPort(port.value());
		url.setPath("/rega.exe");
		if (!url.isValid() || url.host().isEmpty())
		{
			status.setText("Bitte einen gültigen CCU-Host eingeben.");
			return;
		}
		if (QString::fromLatin1(options.prefix.toLatin1()) != options.prefix)
		{
			status.setText("Das Präfix enthält Zeichen außerhalb des CCU-Zeichensatzes.");
			return;
		}
		setEnabled(false);
		connection = new ScriptEngine(url, user.text(), password.text(), this);
		readPage(0);
	}

	// Variablen, Programme und Geräte nacheinander lesen. Erst die Antwort startet die nächste Abfrage.
	// Nach der letzten Antwort gibt openInstallation die weiteren Seiten frei.
	void readPage(int index)
	{
		QStringList const files = {":/SysVars.hsc", ":/Programs.hsc", ":/Devices.hsc"};
		QFile file(files.at(index));
		if (!file.open(QIODevice::ReadOnly))
		{
			failed(file.errorString());
			return;
		}
		auto query = file.readAll();
		if (index == 1)
		{
			auto filter = options.prefix.toLatin1();
			filter.replace("\\", "\\\\").replace("\"", "\\\"").replace("\r", "\\r").replace("\n", "\\n");
			query.replace("string vrp=\"\";", "string vrp=\"" + filter + "\";");
		}
		status.setText(QStringList{"Systemvariablen", "Programme", "Geräte"}.at(index) + " werden gelesen …");
		connection->execute(query, [this, index](QByteArray data, QString error)
		{
			if (!error.isEmpty())
			{
				failed(error);
				return;
			}
			// Die vollständige ReGa-Ausgabe vor dem Aufteilen und Dekodieren sichern.
			logCcuData(this, QStringList{"SysVars", "Programs", "Devices"}.at(index), data);
			bool const valid = index == 0   ? m_lstSysVars.LoadFromString(data)
							   : index == 1 ? m_lstPrograms.LoadFromString(data)
											: m_lstDevices.LoadFromString(data);
			if (!valid)
			{
				failed("Unvollständiger Datensatz oder doppelter Name beim Einlesen der CCU.");
				return;
			}
			if (index == 0)
				m_lstSysVars.removeIf([this](auto it) { return !matches(it.key(), false); });
			if (index < 2)
			{
				readPage(index + 1);
				return;
			}
			setEnabled(true);
			openInstallation(m_lstSysVars, m_lstPrograms, false);
			// Den eingelesenen Bestand zählen, bevor neu vorgeschlagene Räume und Variablen hinzukommen.
			// Die Variablen wurden bereits nach Präfix gefiltert, die Programme liegen vollständig vor.
			auto const roomPrefix = options.prefix + "HKG-Raum-";
			int rooms = 0;
			for (auto it = m_lstSysVars.cbegin(); it != m_lstSysVars.cend(); ++it)
				if (it.key().startsWith(roomPrefix))
					++rooms;
			status.setText(QString("CCU-Daten geladen - %1 Kalenderressourcen - %2 Programme - %3 Räume - %4 Systemvariablen")
							   .arg(LoadRoomMapFromSysVars(m_lstSysVars, options.prefix).size())
							   .arg(scoped(m_lstPrograms, true).size())
							   .arg(rooms)
							   .arg(m_lstSysVars.size()));
			rememberConnection();
			setConnected(true);
			if (exportPrograms)
				exportScripts();
		});
	}

	// Bei -export die eingelesenen Programmtexte zur Kontrolle im temporären Verzeichnis ablegen.
	void exportScripts()
	{
		QDir const directory = QDir::temp();
		QSet<QString> exported;
		for (auto const& program : std::as_const(m_lstPrograms))
		{
			if (!program.m_strName.startsWith(options.prefix))
				continue;
			QString name = program.m_strName;
			name.replace(QRegularExpression(R"([\\/:*?"<>|\x00-\x1f])"), "_");
			auto const path = directory.filePath("HeizkalenderInstallationQT_Program_" + name + ".hsc");
			if (exported.contains(path.toCaseFolded()) || !writeCcuLog(path, program.m_strSkript.toLatin1()))
			{
				status.setText("Programmexport fehlgeschlagen: " + path);
				return;
			}
			exported.insert(path.toCaseFolded());
		}
		status.setText(status.text() + " · Export: " + QDir::toNativeSeparators(directory.absolutePath()));
	}

	// Einen unvollständig gelesenen Bestand verwerfen und einen neuen Verbindungsversuch erlauben.
	void failed(QString const& message)
	{
		reset();
		setEnabled(true);
		status.setText(message);
	}

	// Den in review bestätigten Plan auf der CCU ausführen oder lokal in der Simulation speichern.
	void save()
	{
		if (connection)
			UpdateCCU();
		else
			UpdateSimulation();
	}

	// Das bestätigte ReGa-Skript protokollieren und einmal an die CCU senden.
	void UpdateCCU()
	{
		setEnabled(false);
		// Auch bei einem Verbindungsabbruch soll das gesendete Skript zur Prüfung vorliegen.
		auto const script = plan.script.toLatin1();
		logCcuData(this, "Update", script);
		connection->execute(script, [this](QByteArray, QString error)
		{
			setEnabled(true);
			if (error.isEmpty())
			{
				QMessageBox::information(this, "CCU aktualisiert", "Aktualisierung abgeschlossen.");
				reset();
				close();
				return;
			}
			// Nach einem Teilupdate keine zweite Übertragung mit veralteten Objekt-IDs zulassen.
			lockAfterFailedUpdate();
			status.setText("Übertragung fehlgeschlagen. Bitte trennen und die CCU neu einlesen.");
			QMessageBox message(QMessageBox::Critical, "CCU-Aktualisierung fehlgeschlagen",
				status.text() + "\n" + error, QMessageBox::Ok, this);
			message.setDetailedText(plan.details());
			message.exec();
		});
	}

	// Wie in der MFC-Simulation werden neu angelegten Objekten fortlaufende IDs zugeteilt.
	void UpdateSimulation()
	{
		int id = 1;
		for (auto const& entry : std::as_const(m_lstSysVars))
			id = qMax(id, entry.m_id + 1);
		for (auto const& entry : std::as_const(m_lstPrograms))
			id = qMax(id, entry.m_id + 1);
		// Die übrigen Installationen behalten und für neu angelegte Objekte freie IDs vergeben.
		auto merge = [&](auto& all, auto& changes, bool programs)
		{
			all.removeIf([&](auto it) { return matches(it.key(), programs); });
			for (auto it = changes.begin(); it != changes.end(); ++it)
			{
				if (it->m_id == 0)
					it->m_id = id++;
				all.insert(it.key(), it.value());
			}
		};
		merge(m_lstSysVars, plan.variables, false);
		merge(m_lstPrograms, plan.programs, true);
		QByteArray stored;
		QDataStream writer(&stored, QIODevice::WriteOnly);
		writer.setVersion(QDataStream::Qt_6_0);
		writer << m_lstSysVars << m_lstPrograms;
		QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, "xMRi-Software",
						   "HeizkalenderInstallationQT");
		settings.setValue("Simulation/Snapshot", stored);
		settings.sync();
		if (settings.status() != QSettings::NoError)
		{
			status.setText("Speichern fehlgeschlagen");
			return;
		}
		QMessageBox::information(this, "Simulation", "Simulation gespeichert.");
		reset();
		close();
	}

	CListSystemVariables m_lstSysVars;
	CListPrograms m_lstPrograms;
	QList<ConnectionProfile> profiles;
	QComboBox host;
	QLineEdit prefix, user, password;
	QCheckBox secure;
	QSpinBox port;
	bool exportPrograms = false, simulationMode = false;
	QPushButton load{"Verbinden mit der CCU"};
};

// Qt und die deutsche Oberfläche vorbereiten. Nur mit vollständigem Skriptpaket das Hauptfenster öffnen.
int main(int argc, char** argv)
{
	QApplication app(argc, argv);
#ifdef Q_OS_WIN
	// Fusion zeichnet die Pfeile von Zahlenfeldern und Auswahllisten ohne Windows-Symbolschrift.
	QApplication::setStyle("Fusion");
#endif
	app.setApplicationVersion(HK_VERSION);
	GermanButtons buttons;
	app.installTranslator(&buttons);
	QTranslator german;
	if (german.load("qtbase_de", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
		app.installTranslator(&german);
	app.setWindowIcon(QIcon(":/installer/HeizkalenderInstallation.ico"));
	QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, "xMRi-Software", "HeizkalenderInstallationQT");
	if (settings.value("General/ShowWarning", true).toBool())
	{
		QMessageBox notice(
			QMessageBox::Information, "Heizkalender-Installation",
			"Dieses Programm wird als Freeware zur Verfügung gestellt. Die Nutzung erfolgt auf eigene Verantwortung. "
			"Eine Gewährleistung sowie eine Haftung für direkte oder indirekte Schäden sind ausgeschlossen.\n\n"
			"Bitte erstellen Sie vor Änderungen eine aktuelle Sicherung der CCU.",
			QMessageBox::Ok);
		auto* hide = new QCheckBox("Warnung nicht erneut anzeigen");
		notice.setCheckBox(hide);
		notice.exec();
		if (hide->isChecked())
			settings.setValue("General/ShowWarning", false);
	}
	auto const package = readScriptPackage(startupDirectory());
	if (!package.error.isEmpty())
	{
		QMessageBox::critical(nullptr, "Heizkalender – Skripte prüfen", package.error);
		return EXIT_FAILURE;
	}
	InstallationWindow window;
	window.restoreWindowGeometry(settings.value("General/WindowGeometry").toByteArray());
	QObject::connect(&app, &QCoreApplication::aboutToQuit, &window, [&settings, &window]
	{
		settings.setValue("General/WindowGeometry", window.saveGeometry());
		settings.sync();
	});
	window.show();
	return app.exec();
}
