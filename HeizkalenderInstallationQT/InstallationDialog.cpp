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

#include "InstallationDialog.h"

// Die Spalten für eine schreibgeschützte Liste mit zeilenweiser Auswahl einrichten.
static void columns(QTableWidget& table, QStringList titles, QList<int> widths)
{
	table.setColumnCount(titles.size());
	table.setHorizontalHeaderLabels(titles);
	table.setEditTriggers(QAbstractItemView::NoEditTriggers);
	table.setSelectionBehavior(QAbstractItemView::SelectRows);
	table.setWordWrap(false);
	table.verticalHeader()->hide();
	for (int i = 0; i < widths.size(); ++i)
		table.setColumnWidth(i, qMax(widths[i], table.fontMetrics().horizontalAdvance(titles[i]) + 28));
	table.horizontalHeader()->setStretchLastSection(true);
}

// Eine Tabellenzeile in der Reihenfolge der Spaltenüberschriften ergänzen.
static void appendRow(QTableWidget& table, QStringList const& values)
{
	int row = table.rowCount();
	table.insertRow(row);
	for (int i = 0; i < table.columnCount(); ++i)
		table.setItem(row, i, new QTableWidgetItem(values.value(i)));
}

// Zuerst Skript 1 auswerten. Nur bei eindeutiger Zuordnung auf die vorhandenen Variablen zurückgreifen.
// Die ChurchDesk-Zugangsdaten allein unterscheiden API und iCal nicht.
static QString installedMode(QString const& script, Snapshot const& variables, QString const& prefix)
{
	QString const mode = scriptMode(script);
	if (!mode.isEmpty())
		return mode;
	auto has = [&](QString const& name) { return variables.contains(prefix + name); };
	QStringList candidates;
	if (has("HK1-CT-Gemeindename") && has("HK1-CT-Token"))
		candidates << "ChurchTools";
	if (has("HK1-GK-API-Key") && has("HK1-GK-Kalender-ID"))
		candidates << "Google";
	if (has("HK1-ICS-Url"))
		candidates << "iCal";
	if (has("HK1-CD-OrganisationsId") && has("HK1-CD-Token"))
		return {};
	return candidates.size() == 1 ? candidates.first() : QString();
}

// Die Seiten des PropertySheets aufbauen und die Ereignisse wie in der MFC-Message-Map zuordnen.
InstallationDialog::InstallationDialog()
{
	auto* layout = new QVBoxLayout(this);
	auto* content = new QHBoxLayout;
	layout->addLayout(content, 1);
	content->addWidget(&navigation);
	content->addWidget(&pages, 1);
	navigation.setSpacing(4);
	navigation.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	auto* buttons = new QHBoxLayout;
	layout->addLayout(buttons);
	buttons->addWidget(&status, 1);
	buttons->addWidget(&apply);
	auto* cancel = new QPushButton("Abbrechen");
	buttons->addWidget(cancel);
	connect(cancel, &QPushButton::clicked, this, &QWidget::close);
	connect(&navigation, &QListWidget::currentRowChanged, &pages, &QStackedWidget::setCurrentIndex);
	// Listeneintrag und Seite erhalten denselben Index. Dieser wird auch bei der Prüfung vor dem Speichern benutzt.
	auto page = [this](QString const& title)
	{
		auto* widget = new QWidget;
		pages.addWidget(widget);
		navigation.addItem(title);
		return new QVBoxLayout(widget);
	};
	connectionLayout = page("Verbinden");
	connectionLayout->addWidget(&calendarForm);
	credentials = new QFormLayout(&calendarForm);
	credentials->addRow(&modeStatus);
	mode.addItems({"ChurchTools", "ChurchDeskAPI", "ChurchDeskiCal", "Google", "iCal"});
	mode.setPlaceholderText("Bitte Kalendermodus auswählen");
	credentials->addRow("Kalendermodus (Skript 1)", &mode);
	// Das Eingabefeld unter dem Variablennamen ohne Präfix registrieren.
	auto field = [this](QFormLayout* form, QString name, QString label)
	{
		auto* edit = new QLineEdit;
		fields.insert(name, edit);
		form->addRow(label, edit);
		connect(edit, &QLineEdit::textEdited, this, [this, name](QString const& text)
		{
			auto it = desired.find(options.prefix + name);
			if (it != desired.end())
				it.value()[2] = text;
			if (name.startsWith("HK1-"))
			{
				++resourceRequest;
			}
		});
	};
	field(credentials, "HK1-CT-Gemeindename", "ChurchTools-Gemeindename");
	field(credentials, "HK1-CT-Token", "ChurchTools-Token");
	field(credentials, "HK1-CD-OrganisationsId", "ChurchDesk-Organisations-ID");
	field(credentials, "HK1-CD-Token", "ChurchDesk-Token");
	field(credentials, "HK1-GK-API-Key", "Google-API-Key");
	field(credentials, "HK1-GK-Kalender-ID", "Google-Kalender-ID");
	field(credentials, "HK1-ICS-Url", "iCal-URL");
	credentials->addRow(&allTypes);
	credentials->addRow(&fetch);
	connect(&fetch, &QPushButton::clicked, this, &InstallationDialog::readResources);
	connectionLayout->addStretch();
	auto* programPage = page("Programme");
	columns(programList, {"Name", "Datum akt.", "Datum neu", "Info"}, {300, 112, 112, 290});
	programPage->addWidget(&programList);
	auto* programForm = new QFormLayout;
	programPage->addLayout(programForm);
	programForm->addRow(&force, &skip);
	connect(&force, &QCheckBox::clicked, this, &InstallationDialog::refreshPrograms);
	connect(&skip, &QCheckBox::clicked, this, &InstallationDialog::refreshPrograms);
	auto* settingsPage = page("Einstellungen");
	auto* scroll = new QScrollArea;
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	settingsPage->addWidget(scroll);
	auto* panel = new QWidget;
	scroll->setWidget(panel);
	auto* groups = new QVBoxLayout(panel);
	// Zusammengehörige Einstellungen wie im MFC-Dialog in einer Gruppe anordnen.
	auto group = [groups](QString const& title)
	{
		auto* box = new QGroupBox(title);
		groups->addWidget(box);
		return new QFormLayout(box);
	};
	auto* settings = group("Protokollierung im Systemprotokoll");
	// Den Schalter mit der zugehörigen Systemvariablen verknüpfen.
	auto flag = [this, &settings](QString name, QString label)
	{
		auto* box = new QCheckBox(label);
		flags.insert(name, box);
		settings->addRow(box);
		connect(box, &QCheckBox::clicked, this,
				[this, name](bool on) { desired[options.prefix + name][2] = on ? "true" : "false"; });
	};
	flag("HK-Logging", "Allgemeine Protokollierung");
	for (int i = 1; i <= 3; ++i)
		flag(QString("HK%1-Logging").arg(i), QString("Protokollierung für Skript %1").arg(i));
	flag("HK-LoggingHeizkurvenkontrolle", "Protokollierung der Heizkurvenkontrolle");
	settings = group("Termineinstellungen");
	field(settings, "HK1-Vorlaufzeit", "Zeithorizont der Terminabfrage (min)");
	settings = group("Rückstellungsverhalten");
	flag("HK2-Hand-Grundtemp", "Räume um 01:00 Uhr auf Grundtemperatur zurückstellen");
	flag("HK2-Hand-Temp", "Manuelle Temperatur am Terminende beibehalten");
	settings = group("Temperatureinstellungen");
	field(settings, "HK2-Grundtemperatur", "Grundtemperatur (°C)");
	field(settings, "HK2-A.Temp.Grenze", "Außentemperaturgrenze (°C)");
	settings = group("Heizkurve und Vorlaufzeiten nach Außentemperatur");
	field(settings, "HK2-Kurvenanpassung", "Kurvenanpassung");
	auto* points = new QHBoxLayout;
	for (QString temp : {"−10", "−5", "0", "8", "10", "12", "15", "17,5"})
	{
		auto* column = new QVBoxLayout;
		points->addLayout(column);
		column->addWidget(new QLabel(temp + " °C"));
		auto* edit = new QLineEdit;
		curve.append(edit);
		column->addWidget(edit);
		connect(edit, &QLineEdit::textEdited, this, [this]
		{
			QStringList values;
			for (auto* point : curve)
				values << point->text();
			desired[options.prefix + "HK2-Kurve"][2] = values.join(';');
		});
	}
	settings->addRow("Heizkurve (Vorlauf in min)", points);
	groups->addStretch();
	auto* assignmentPage = page("Kalenderzuordnung");
	columns(assignments, {"Id", "Name", "Zugeordnete Räume"}, {95, 245, 380});
	assignmentPage->addWidget(&assignments);
	auto* assignActions = new QHBoxLayout;
	assignmentPage->addLayout(assignActions);
	addResourceButton = new QPushButton("Kalenderressource hinzufügen …");
	assignActions->addWidget(addResourceButton);
	connect(addResourceButton, &QPushButton::clicked, this, &InstallationDialog::addResource);
	// Für Räume und Kalenderzuordnungen führen Doppelklick und Bearbeiten zum gleichen Dialog.
	auto actions = [this](QTableWidget& table, QHBoxLayout* layout, auto edit, auto remove)
	{
		table.setSelectionMode(QAbstractItemView::SingleSelection);
		auto* modify = new QPushButton("Ändern …");
		auto* erase = new QPushButton("Löschen …");
		layout->addWidget(modify);
		layout->addWidget(erase);
		modify->setEnabled(false);
		erase->setEnabled(false);
		connect(&table, &QTableWidget::itemSelectionChanged, this, [&table, modify, erase]
		{
			bool const selected = !table.selectedItems().isEmpty();
			modify->setEnabled(selected);
			erase->setEnabled(selected);
		});
		connect(modify, &QPushButton::clicked, this, edit);
		connect(erase, &QPushButton::clicked, this, remove);
		connect(&table, &QTableWidget::cellDoubleClicked, this, edit);
		auto* shortcut = new QShortcut(QKeySequence::Delete, &table);
		shortcut->setContext(Qt::WidgetShortcut);
		connect(shortcut, &QShortcut::activated, erase, &QPushButton::click);
	};
	actions(assignments, assignActions, [this] { assignRooms(); }, &InstallationDialog::removeAssignment);
	auto* roomPage = page("Räume");
	columns(roomList, {"Name", "S/V/H/HS", "Temp.", "Grund.", "Faktor", "Einsch.", "Aussch.", "Heizgr.", "Info"},
			{145, 78, 65, 65, 65, 68, 70, 165, 94});
	roomList.horizontalHeader()->setStretchLastSection(false);
	roomList.horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
	roomList.horizontalHeader()->setMinimumSectionSize(65);
	roomPage->addWidget(&roomList);
	auto* roomActions = new QHBoxLayout;
	roomPage->addLayout(roomActions);
	auto* add = new QPushButton("Neu …");
	roomActions->addWidget(add);
	connect(add, &QPushButton::clicked, this, [this] { editRoom(-1); });
	actions(roomList, roomActions, [this] { editRoom(roomList.currentRow()); }, &InstallationDialog::removeRoom);
	columns(entries, {"Name", "Inhalt", "Info"}, {310, 300, 125});
	entries.horizontalHeader()->setStretchLastSection(false);
	entries.horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
	entries.setSelectionMode(QAbstractItemView::SingleSelection);
	auto* variablePage = page("Systemvariablen");
	variablePage->addWidget(&entries);
	auto* details = new QPushButton("Änderungen …");
	variablePage->addWidget(details, 0, Qt::AlignRight);
	details->setEnabled(false);
	connect(&entries, &QTableWidget::itemSelectionChanged, this,
			[this, details] { details->setEnabled(!entries.selectedItems().isEmpty()); });
	connect(details, &QPushButton::clicked, this, [this] { showVariable(entries.currentRow()); });
	connect(&entries, &QTableWidget::cellDoubleClicked, this, &InstallationDialog::showVariable);
	columns(devices, {"Gerätename", "Typ", "Kanal", "Kanaltyp", "Datenpunkt", "Operationen"},
			{230, 150, 230, 85, 285, 100});
	// Die Gerätedaten werden für die Aktorauswahl gebraucht. Die Diagnoseseite bleibt ausgeblendet.
	// page("Geräte")->addWidget(&devices);
	// Vor dem Wechsel auf betroffene Zuordnungen und Zugangsdaten hinweisen. Bei Abbruch ohne neues Signal zurückstellen.
	connect(&mode, &QComboBox::currentIndexChanged, this, [this]
	{
		auto const previous = options.mode;
		if (!previous.isEmpty() && previous != mode.currentText())
		{
			QStringList consequences;
			auto const rooms = options.prefix + "HK1-R-Liste";
			auto const groups = options.prefix + "HK2-HKG-Liste";
			if (!desired.value(rooms).value(2).isEmpty() || !desired.value(groups).value(2).isEmpty())
				consequences
					<< "Die Ressourcenliste und Kalenderzuordnungen werden geleert. Die Räume bleiben erhalten.";
			for (auto it = fields.cbegin(); it != fields.cend(); ++it)
			{
				if (credentials->indexOf(it.value()) >= 0 && !it.value()->isHidden() && !it.value()->text().isEmpty() &&
					!matchesCalendarMode(it.key(), mode.currentText()))
				{
					consequences << "Die bisherigen Kalenderzugangsdaten werden beim Speichern gelöscht.";
					break;
				}
			}
			if (!consequences.isEmpty() &&
				QMessageBox::warning(this, "Kalendermodus wechseln",
									 consequences.join("\n") + "\n\nKalendermodus wirklich wechseln?",
									 QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
			{
				QSignalBlocker blocker(&mode);
				mode.setCurrentText(previous);
				return;
			}
			for (auto const& key : {rooms, groups})
				if (desired.contains(key))
					desired[key][2].clear();
		}
		++resourceRequest;
		visited.clear();
		reload();
		warnDowngrade();
	});
	navigation.setFixedWidth(navigation.sizeHintForColumn(0) + 40);
	connect(&pages, &QStackedWidget::currentChanged, this, [this]
	{
		if (calendarForm.isEnabled())
		{
			visited.insert(pages.currentIndex());
			reload();
		}
	});
	closeInstallation();
}

// Die Sitzung aufräumen und bis zur nächsten Verbindung nur die erste Seite freigeben.
void InstallationDialog::closeInstallation()
{
	++resourceRequest;
	temperatureVariables.clear();
	switchVariables.clear();
	options.roomChanges.clear();
	options.renamedVariables.clear();
	visited.clear();
	path.setEnabled(true);
	browse.setEnabled(true);
	variables.clear();
	initialValues.clear();
	programs.clear();
	desired.clear();
	calendarForm.setEnabled(false);
	calendarForm.hide();
	navigation.setCurrentRow(0);
	for (int i = 1; i < navigation.count(); ++i)
		navigation.item(i)->setFlags(Qt::NoItemFlags);
	apply.setEnabled(false);
	for (auto* table : {&devices, &programList, &roomList, &entries, &assignments})
		table->setRowCount(0);
}

// Den eingelesenen Stand übernehmen, den Kalendermodus bestimmen und die Seiten zur Bearbeitung freigeben.
void InstallationDialog::openInstallation(Snapshot vars, Snapshot progs, bool simulate)
{
	variables = std::move(vars);
	programs = std::move(progs);
	simulation = simulate;
	visited.clear();
	options.renamedVariables.clear();
	// Alte Namen schon bei der Erkennung berücksichtigen. Umbenannt wird erst beim Speichern.
	auto migrate = [this](QString oldName, QString newName)
	{
		oldName.prepend(options.prefix);
		newName.prepend(options.prefix);
		if (variables.contains(oldName) && !variables.contains(newName))
			options.renamedVariables.insert(oldName, newName);
	};
	migrate("HK1-ICS-CD-Churchdesk-ID", "HK1-CD-OrganisationsId");
	migrate("HK1-Alarm-Termineinlesen", "HK-Alarm-Termineinlesen");
	desired.clear();
	QString const key = options.prefix + "HK-Skript 1";
	auto known = variables;
	for (auto it = options.renamedVariables.cbegin(); it != options.renamedVariables.cend(); ++it)
		known.insert(it.value(), variables.value(it.key()));
	QString const detected = installedMode(programs.value(key).value(4), known, options.prefix);
	if (!detected.isEmpty())
		modeStatus.setText("Erkannter Kalendermodus: " + detected);
	else if (!programs.contains(key) && variables.isEmpty())
		modeStatus.setText("Neue Installation");
	else
		modeStatus.setText("Kalendermodus nicht eindeutig. Bitte Modus auswählen.");
	QSignalBlocker blocker(&mode);
	mode.setCurrentIndex(mode.findText(detected));
	path.setText(options.directory);
	path.setEnabled(false);
	browse.setEnabled(false);
	force.setChecked(options.force);
	skip.setChecked(options.skipPrograms);
	calendarForm.show();
	calendarForm.setEnabled(true);
	for (int i = 1; i < navigation.count(); ++i)
		navigation.item(i)->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
	reload();
	initialValues = desired;
	warnDowngrade();
	QStringList missing;
	for (auto const& group : desired.value(options.prefix + "HK2-HKG-Liste").value(2).split(';'))
		for (auto const& key : group.split('+', Qt::SkipEmptyParts))
			if (!key.startsWith(options.prefix + "HKG-Raum-") || !desired.contains(key))
				missing << key;
	if (!missing.isEmpty())
	{
		missing.removeDuplicates();
		QMessageBox::warning(
			this, "Raumzuordnung prüfen",
			"Folgende Raumvariablen fehlen oder haben ein falsches Präfix. Bitte prüfen Sie die Kalenderzuordnung.\n\n" +
				missing.join('\n'));
	}
}

// Frühzeitig melden, wenn die CCU neuere Skripte als der gewählte Ordner enthält.
void InstallationDialog::warnDowngrade()
{
	QStringList newer;
	programUpdates(options, programs, &newer);
	if (newer.isEmpty())
		return;
	QMessageBox::warning(this, "Downgrade erkannt",
						 "Installierte Programme sind neuer als das Skriptpaket.\n\n" + newer.join('\n') +
							 "\n\nAlle Programmupdates sind gesperrt, außer wenn Sie das Update ausdrücklich erzwingen."
							 "\nSystemvariablen können weiterhin geändert werden.");
}

// Beim Seitenwechsel zuerst die Vorgaben laden, dann die CCU-Werte und zuletzt die bisherigen Eingaben übernehmen.
void InstallationDialog::reload()
{
	options.mode = mode.currentText();
	addResourceButton->setVisible(options.mode == "Google" || options.mode == "iCal");
	Snapshot next = variableDefaults(options);
	for (auto it = variables.cbegin(); it != variables.cend(); ++it)
	{
		if (!it.key().startsWith(options.prefix + "HK") || options.roomChanges.contains(it.key()))
			continue;
		auto const name = options.renamedVariables.value(it.key(), it.key());
		auto row = it.value();
		row[1] = name;
		auto const definition = next.value(name);
		if (!definition.isEmpty())
		{
			if (row[4] != definition[4] || row[5] != definition[5])
			{
				row = definition;
				row[0] = it.value()[0];
				row[2] = it.value()[2];
			}
			else if (row[5] != "6")
				row[3] = definition[3];
			if (definition[7] == "false" && name.contains("-Log"))
				row[7] = "false";
		}
		next[name] = row;
	}
	for (auto it = desired.cbegin(); it != desired.cend(); ++it)
		if (next.contains(it.key()) || it.key().startsWith(options.prefix + "HKG-Raum-"))
			next[it.key()] = it.value();
	desired = next;
	for (auto it = fields.cbegin(); it != fields.cend(); ++it)
	{
		auto value = desired.value(options.prefix + it.key()).value(2);
		it.value()->setText(value);
		if (credentials->indexOf(it.value()) >= 0)
		{
			QString const family = it.key().section('-', 1, 1);
			bool const visible = (family == "CT" && options.mode == "ChurchTools") ||
								 (family == "CD" && options.mode.startsWith("ChurchDesk")) ||
								 (family == "GK" && options.mode == "Google") ||
								 (family == "ICS" && options.mode == "iCal");
			credentials->setRowVisible(it.value(), visible);
		}
	}
	for (auto it = flags.cbegin(); it != flags.cend(); ++it)
	{
		auto value = desired.value(options.prefix + it.key()).value(2);
		it.value()->setChecked(value == "true" || value == "1");
	}
	auto const values = desired.value(options.prefix + "HK2-Kurve").value(2).split(';');
	for (int i = 0; i < curve.size(); ++i)
		curve[i]->setText(values.value(i));
	credentials->setRowVisible(&allTypes, options.mode == "ChurchTools");
	credentials->setRowVisible(&fetch, options.mode.startsWith("Church"));
	apply.setEnabled(!options.mode.isEmpty());
	refreshTables();
}

// Die geplante Aktion und die Skriptstände für jedes passende Programm anzeigen.
void InstallationDialog::refreshPrograms()
{
	InstallationOptions preview = options;
	preview.force = force.isChecked();
	preview.skipPrograms = skip.isChecked();
	QStringList newer;
	QString error;
	auto const updates = programUpdates(preview, programs, &newer, &error);
	programList.setRowCount(0);
	if (!error.isEmpty())
	{
		appendRow(programList, {"Skriptpaket", {}, {}, "Fehler im Skriptverzeichnis"});
		programList.item(0, 3)->setToolTip(error);
		return;
	}
	for (auto it = updates.cbegin(); it != updates.cend(); ++it)
	{
		auto const& update = it.value();
		QString info;
		switch (update.action)
		{
		case ProgramUpdate::Ignore:
			info = "Programm wird ignoriert";
			break;
		case ProgramUpdate::Keep:
			info = "Keine Aktion notwendig";
			break;
		case ProgramUpdate::Install:
			info = "Programm wird neu installiert";
			break;
		case ProgramUpdate::Replace:
			info = "Programm wird gelöscht und neu angelegt";
			break;
		case ProgramUpdate::Update:
			info = "Programm wird aktualisiert";
			break;
		}
		if (!update.error.isEmpty())
			info = update.error.section('\n', 0, 0);
		if (!newer.isEmpty() && !preview.force && update.available.isValid())
			info = "Gesperrt (Downgrade)";
		appendRow(programList,
				  {it.key(), update.installed.toString("dd.MM.yyyy"), update.available.toString("dd.MM.yyyy"), info});
		programList.item(programList.rowCount() - 1, 3)->setToolTip(update.error.isEmpty() ? info : update.error);
	}
}

// Im Detaildialog Beschreibung, bisherigen Wert und geplante Änderung zur Kontrolle anzeigen.
void InstallationDialog::showVariable(int row)
{
	if (row < 0 || row >= entries.rowCount())
		return;
	QString const name = entries.item(row, 0)->text();
	auto const value = desired.value(name);
	auto const info = entries.item(row, 2)->text();
	QString type = "Unbekannt";
	switch (value.value(4).toInt())
	{
	case 20:
		type = "String";
		break;
	case 4:
		type = "Float";
		break;
	case 2:
		type = value.value(5) == "6" ? "Alarm" : "Boolean";
		break;
	}
	QDialog dialog(this);
	dialog.setWindowTitle("Systemvariable: " + name);
	auto* form = new QFormLayout(&dialog);
	auto addField = [form](QString const& title, QString const& text)
	{
		auto* edit = new QLineEdit(text);
		edit->setReadOnly(true);
		edit->setCursorPosition(0);
		form->addRow(title, edit);
	};
	addField("ID", value.value(0));
	addField("Typ", type);
	addField("Name", name);
	addField("Beschreibung", value.value(3));
	addField("Neuer Inhalt", value.value(2));
	addField("Alter Inhalt",
			 variables.value(options.renamedVariables.key(name, options.roomChanges.key(name, name))).value(2));
	addField("Status", info.isEmpty() ? "Unverändert" : info);
	addField("Protokolliert", value.value(6));
	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
	form->addRow(buttons);
	connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	dialog.resize(600, dialog.sizeHint().height());
	dialog.exec();
}

// Variablen, Räume und Kalenderzuordnungen aus dem gemeinsamen Bearbeitungsstand neu anzeigen.
void InstallationDialog::refreshTables()
{
	if (programList.isVisibleTo(&pages))
		refreshPrograms();
	entries.setRowCount(0);
	roomList.setRowCount(0);
	for (auto const& v : std::as_const(desired))
	{
		auto const name = v.value(1);
		auto const base = name.mid(options.prefix.size());
		if (!matchesCalendarMode(base, options.mode))
			continue;
		QString info;
		if (options.renamedVariables.values().contains(name))
			info = "Umbenannt";
		else if (!variables.contains(options.roomChanges.key(name, name)))
			info = "Neu";
		else if (variables.contains(name) && variables.value(name).mid(4, 2) != v.mid(4, 2))
			info = "Neu anlegen";
		else if (variables.value(name) != v)
			info = "Geändert";
		appendRow(entries, {name, v.value(2), info});
		for (int col = 0; col < entries.columnCount(); ++col)
		{
			auto* item = entries.item(entries.rowCount() - 1, col);
			item->setFlags(item->flags() & ~Qt::ItemIsEditable);
		}
		if (base.startsWith("HKG-Raum-"))
			appendRoom(v, info);
	}
	assignments.setRowCount(0);
	auto const ids = desired.value(options.prefix + "HK1-R-Liste").value(2).split(';');
	auto const rooms = desired.value(options.prefix + "HK2-HKG-Liste").value(2).split(';');
	auto const prefix = options.prefix + "HKG-Raum-";
	for (int i = 0; i < ids.size(); ++i)
	{
		if (ids[i].isEmpty())
			continue;
		auto labels = rooms.value(i).split('+', Qt::SkipEmptyParts);
		for (auto& label : labels)
			if (label.startsWith(prefix))
				label.remove(0, prefix.size());
		appendRow(assignments, {ids[i].section('=', 0, 0), ids[i].section('=', 1), labels.join("; ")});
		assignments.item(assignments.rowCount() - 1, 2)->setData(Qt::UserRole, rooms.value(i));
	}
}

// Ressourcen des gewählten Dienstes abrufen und anhand der ID ergänzen oder umbenennen.
void InstallationDialog::readResources()
{
	bool ct = options.mode == "ChurchTools";
	auto org = fields.value(ct ? "HK1-CT-Gemeindename" : "HK1-CD-OrganisationsId")->text();
	auto token = fields.value(ct ? "HK1-CT-Token" : "HK1-CD-Token")->text();
	if (org.isEmpty() || token.isEmpty())
	{
		status.setText("Bitte Organisation und Token angeben.");
		return;
	}
	if (assignments.rowCount() > 0 &&
		QMessageBox::question(this, "Kalenderressourcen aktualisieren",
							  "Die Ressourcenliste ist bereits gefüllt. Vorhandene Zuordnungen bleiben erhalten. "
							  "Namen werden aktualisiert und neue Ressourcen ergänzt. Fortfahren?",
							  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
		return;
	int const request = ++resourceRequest;
	auto done = [this, request](QMap<int, QString> result, QString error)
	{
		if (request != resourceRequest)
			return;
		if (!error.isEmpty())
		{
			status.setText(error);
			return;
		}
		for (auto it = result.cbegin(); it != result.cend(); ++it)
		{
			auto const id = QString::number(it.key());
			auto const label = QString(it.value()).replace(';', ',');
			int row = 0;
			while (row < assignments.rowCount() && assignments.item(row, 0)->text() != id)
				++row;
			if (row == assignments.rowCount())
				appendRow(assignments, {id, label, {}});
			else
				assignments.item(row, 1)->setText(label);
		}
		saveAssignments();
		status.setText(QString("%1 Ressourcen geladen. Siehe Kalenderzuordnung.").arg(result.size()));
	};
	if (ct)
		calendar.readChurchTools(org, token, allTypes.isChecked(), done);
	else
		calendar.readChurchDesk(org, token, done);
}

// Die beiden Listen gehören positionsweise zusammen. Pro Ressource stehen die Raumvariablen mit + verbunden.
// Leere Einträge in der Mitte erhalten die Zuordnung aller nachfolgenden Ressourcen.
void InstallationDialog::saveAssignments()
{
	QStringList ids, rooms;
	for (int row = 0; row < assignments.rowCount(); ++row)
	{
		auto const id = assignments.item(row, 0)->text();
		auto const name = assignments.item(row, 1)->text();
		ids << (name.isEmpty() ? id : id + "=" + name);
		rooms << assignments.item(row, 2)->data(Qt::UserRole).toString();
	}
	while (!rooms.isEmpty() && rooms.last().isEmpty())
		rooms.removeLast();
	desired[options.prefix + "HK1-R-Liste"][2] = ids.join(';');
	desired[options.prefix + "HK2-HKG-Liste"][2] = rooms.join(';');
	if (pages.currentIndex() != 3)
		visited.remove(3);
	int const row = assignments.currentRow();
	refreshTables();
	if (row >= 0)
		assignments.selectRow(qMin(row, assignments.rowCount() - 1));
}

// Eine manuell eingegebene Ressourcen-ID auf Trennzeichen und doppelte Vergabe prüfen und einfügen.
void InstallationDialog::addResource()
{
	auto const id = QInputDialog::getText(this, "Kalenderressource", "Ressourcen-ID").trimmed();
	if (id.isEmpty())
		return;
	if (id.contains(QRegularExpression("[;=\\s]")))
	{
		QMessageBox::warning(this, "Kalenderressource", "Ungültige Ressourcen-ID.");
		return;
	}
	for (int i = 0; i < assignments.rowCount(); ++i)
	{
		if (assignments.item(i, 0)->text() == id)
		{
			assignments.selectRow(i);
			return;
		}
	}
	appendRow(assignments, {id, {}, {}});
	assignments.selectRow(assignments.rowCount() - 1);
	saveAssignments();
}

// Die gewählte Zuordnung nach Rückfrage entfernen. Die Raumvariablen bleiben erhalten.
void InstallationDialog::removeAssignment()
{
	int const row = assignments.currentRow();
	if (row < 0)
		return;
	if (QMessageBox::question(this, "Kalenderzuordnung",
							  "Ressource " + assignments.item(row, 0)->text() + " aus der Zuordnung entfernen?",
							  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
		return;
	assignments.removeRow(row);
	saveAssignments();
}

// Die zur Ressource gehörenden Räume vorwählen und die Häkchen erst bei OK übernehmen.
void InstallationDialog::assignRooms()
{
	int const row = assignments.currentRow();
	if (row < 0)
		return;
	auto const id = assignments.item(row, 0)->text();
	auto const prefix = options.prefix + "HKG-Raum-";
	auto selected = assignments.item(row, 2)->data(Qt::UserRole).toString().split('+', Qt::SkipEmptyParts);
	QDialog dialog(this);
	dialog.setWindowTitle("Raumzuordnung für " + id + " " + assignments.item(row, 1)->text());
	auto* layout = new QVBoxLayout(&dialog);
	auto* list = new QListWidget;
	layout->addWidget(list);
	for (auto it = desired.cbegin(); it != desired.cend(); ++it)
	{
		if (!it.key().startsWith(prefix))
			continue;
		auto* item = new QListWidgetItem(it.key().mid(prefix.size()), list);
		item->setData(Qt::UserRole, it.key());
		item->setCheckState(selected.contains(it.key()) ? Qt::Checked : Qt::Unchecked);
	}
	if (!list->count())
	{
		QMessageBox::information(this, "Kalenderzuordnung", "Bitte zuerst unter „Räume“ einen Raum anlegen.");
		return;
	}
	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	dialog.resize(420, 420);
	if (dialog.exec() != QDialog::Accepted)
		return;
	for (int i = 0; i < list->count(); ++i)
	{
		auto* item = list->item(i);
		auto const key = item->data(Qt::UserRole).toString();
		if (item->checkState() != Qt::Checked)
			selected.removeAll(key);
		else if (!selected.contains(key))
			selected << key;
	}
	assignments.item(row, 2)->setData(Qt::UserRole, selected.join('+'));
	saveAssignments();
}

// Vor dem Trennen oder Schließen prüfen, ob der Benutzer ungespeicherte Änderungen verwerfen möchte.
bool InstallationDialog::confirmDiscard()
{
	if (!calendarForm.isEnabled())
		return true;
	InstallationPlan pending;
	auto preview = options;
	preview.force = force.isChecked();
	preview.skipPrograms = skip.isChecked();
	if (preview.mode.isEmpty())
	{
		if (options.roomChanges.isEmpty() && desired == initialValues)
			return true;
	}
	else if (buildInstallationPlan(preview, programs, variables, desired, pending).isEmpty() &&
			 pending.changes.isEmpty())
		return true;
	return QMessageBox::warning(this, "Änderungen verwerfen",
								"Es liegen ungespeicherte Änderungen vor. Beim Fortfahren gehen diese verloren.\n\n"
								"Änderungen wirklich verwerfen?",
								QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}

// Auch beim Schließen über das Fensterkreuz die Rückfrage zum Verwerfen beachten.
void InstallationDialog::closeEvent(QCloseEvent* event)
{
	if (confirmDiscard())
		event->accept();
	else
		event->ignore();
}

// Den Plan neu berechnen, auf Konflikte und noch ungeprüfte Seiten hinweisen und die Änderungen bestätigen lassen.
bool InstallationDialog::review()
{
	options.skipPrograms = skip.isChecked();
	options.force = force.isChecked();
	auto error = buildInstallationPlan(options, programs, variables, desired, plan);
	if (!error.isEmpty())
	{
		QMessageBox::warning(this, "Installationsplan", error);
		return false;
	}
	QString warning;
	if (plan.programsSkipped)
		warning = "Programme werden nicht aktualisiert.\n";
	if (!plan.newerPrograms.isEmpty())
	{
		warning += plan.programsSkipped ? "Downgrade verhindert" : "Achtung! Ein Downgrade wird erzwungen";
		warning += " für folgende Programme:\n" + plan.newerPrograms.join('\n') + "\n";
	}
	auto const installed = programs.value(options.prefix + "HK-Skript 1");
	if (plan.programsSkipped && !installed.isEmpty() &&
		installedMode(installed.value(4), variables, options.prefix) != options.mode)
	{
		QMessageBox::warning(this, "Installationsplan", warning + "Der Moduswechsel erfordert ein Programmupdate.");
		return false;
	}
	if (plan.changes.isEmpty())
	{
		QMessageBox::information(this, "Installationsplan", warning + "Keine Änderungen.");
		return false;
	}

	// Wurde die Seite noch nicht besucht, dorthin wechseln und den Speichervorgang unterbrechen.
	auto checkPage = [this](int index, QString const& message)
	{
		if (visited.contains(index))
			return true;
		QMessageBox::warning(this, "Änderungen prüfen",
							 message + " Bitte prüfen Sie die Seite „" + navigation.item(index)->text() +
								 "“ vor dem Speichern.");
		navigation.setCurrentRow(index);
		return false;
	};
	for (QString suffix : {"HK1-R-Liste", "HK2-HKG-Liste"})
	{
		auto const key = options.prefix + suffix;
		if (plan.variables.value(key).value(2) != variables.value(key).value(2) &&
			!checkPage(3, "Die Kalenderzuordnung wird geändert."))
			return false;
	}
	if (plan.programChanges && !checkPage(1, "Programme werden geändert."))
		return false;
	if (plan.variables != variables && !checkPage(5, "Systemvariablen werden geändert."))
		return false;
	QMessageBox confirm(QMessageBox::Warning, "Änderungen bestätigen", {}, QMessageBox::Yes | QMessageBox::No, this);
	confirm.setTextFormat(Qt::PlainText);
	confirm.setText(
		warning +
		(simulation
			 ? "Änderungen der Simulation lokal speichern?"
			 : "Änderungen jetzt an die CCU übertragen?\nDiese Änderungen können nur durch Einspielen einer aktuellen Sicherung rückgängig gemacht werden."));
	QStringList summary = plan.changes.mid(0, 12);
	if (summary.size() < plan.changes.size())
		summary << QString("… und %1 weitere Änderungen. Vollständige Liste unter Details.")
					   .arg(plan.changes.size() - summary.size());
	confirm.setInformativeText(summary.join("\n"));
	confirm.setDefaultButton(QMessageBox::No);
	confirm.setEscapeButton(QMessageBox::No);
	confirm.setDetailedText(plan.changes.join("\n") + "\n\n" + plan.script);
	return confirm.exec() == QMessageBox::Yes;
}
