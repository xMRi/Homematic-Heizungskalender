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

// Für die Kalenderliste wie im Original Ziffernfolgen als Zahlen vergleichen.
class ResourceItem : public QTableWidgetItem
{
public:
	using QTableWidgetItem::QTableWidgetItem;

	bool operator<(QTableWidgetItem const& other) const override
	{
		static COMPARE_LOGICAL const less;
		auto const value = [](QTableWidgetItem const& item)
		{
			auto const data = item.data(Qt::UserRole);
			return data.isValid() ? data.toString().replace('+', ';') : item.text();
		};
		return less(value(*this), value(other));
	}
};

// Erst beim Überfahren der Zelle messen. So werden auch geänderte Spaltenbreiten berücksichtigt.
class CellToolTipDelegate : public QStyledItemDelegate
{
public:
	using QStyledItemDelegate::QStyledItemDelegate;

	bool helpEvent(QHelpEvent* event, QAbstractItemView* view, QStyleOptionViewItem const& option,
				   QModelIndex const& index) override
	{
		// Eigene Hinweise wie die Fehlerbeschreibung eines Skripts haben Vorrang.
		if (event->type() != QEvent::ToolTip || index.data(Qt::ToolTipRole).isValid())
			return QStyledItemDelegate::helpEvent(event, view, option, index);

		auto const text = index.data().toString();
		if (sizeHint(option, index).width() > option.rect.width() || text.contains('\n'))
			QToolTip::showText(event->globalPos(), Qt::convertFromPlainText(text), view->viewport(), option.rect);
		else
			QToolTip::hideText();
		return true;
	}
};

// Die Spalten für eine schreibgeschützte Liste mit zeilenweiser Auswahl einrichten.
static void columns(QTableWidget& table, QStringList titles, QList<int> widths)
{
	table.setItemDelegate(new CellToolTipDelegate(&table));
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

// Wie CEditDouble akzeptiert das Feld Dezimalkomma und Dezimalpunkt.
class DecimalSpinBox : public QDoubleSpinBox
{
public:
	QValidator::State validate(QString& text, int& pos) const override
	{
		text.replace(',', '.');
		return QDoubleSpinBox::validate(text, pos);
	}
};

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
	connect(&navigation, &QListWidget::currentRowChanged, this, [this](int index)
	{
		if (calendarForm.isEnabled() && pages.currentIndex() == 0 && index > 0 &&
			(options.mode == "Google" || options.mode == "iCal"))
		{
			auto const error = CheckResources(desired.value(options.prefix + "HK1-R-Liste").m_strContent);
			if (!error.isEmpty())
			{
				QSignalBlocker blocker(&navigation);
				navigation.setCurrentRow(0);
				QMessageBox::warning(this, "Kalenderressourcen", error);
				return;
			}
		}
		if (calendarForm.isEnabled() && pages.currentIndex() == 2 && index != 2)
		{
			auto const error = CheckSettings(desired, options.prefix);
			if (!error.isEmpty())
			{
				QSignalBlocker blocker(&navigation);
				navigation.setCurrentRow(2);
				QMessageBox::warning(this, "Einstellungen", error);
				return;
			}
		}
		pages.setCurrentIndex(index);
	});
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
				it->SetContent(text.trimmed());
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
	credentials->addRow(&fetch);
	connect(&fetch, &QPushButton::clicked, this, &InstallationDialog::readResources);
	connectionLayout->addStretch();
	auto* programPage = page("Programme");
	columns(programList, {"Name", "Datum akt.", "Datum neu", "Info"}, {300, 112, 112, 290});
	programPage->addWidget(&programList);
	auto* programForm = new QFormLayout;
	programPage->addLayout(programForm);
	programForm->addRow(&force, &skip);
	auto* compare = new QPushButton("&Änderungen …");
	programForm->addRow(compare);
	compare->setEnabled(false);
	programList.setSelectionMode(QAbstractItemView::SingleSelection);
	connect(&programList, &QTableWidget::itemSelectionChanged, this, [this, compare]
	{
		auto const row = programList.currentRow();
		auto const* item = programList.item(row, 0);
		compare->setEnabled(item && item->isSelected() && item->data(Qt::UserRole).isValid());
	});
	connect(compare, &QPushButton::clicked, this, &InstallationDialog::OnBnClickedBtWinmerge);
	connect(&programList, &QTableWidget::cellDoubleClicked, this, &InstallationDialog::OnBnClickedBtWinmerge);
	connect(&force, &QCheckBox::clicked, this, &InstallationDialog::refreshPrograms);
	connect(&skip, &QCheckBox::clicked, this, &InstallationDialog::refreshPrograms);
	auto* settingsPage = page("Einstellungen");
	settingsScroll = new QScrollArea;
	settingsScroll->setWidgetResizable(true);
	settingsScroll->setFrameShape(QFrame::NoFrame);
	settingsPage->addWidget(settingsScroll);
	auto* panel = new QWidget;
	settingsScroll->setWidget(panel);
#ifdef Q_OS_WIN
	// Den Gruppenrahmen unabhängig von den Bildressourcen des Fusion-Stils zeichnen.
	panel->setStyleSheet(
		"QGroupBox { border: 1px solid palette(mid); border-radius: 4px; margin-top: 0.7em; }"
		"QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left;"
		" left: 8px; padding: 0 4px; background-color: palette(window); }");
#endif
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
				[this, name](bool on) { desired[options.prefix + name].SetContent(BoolToString(on)); });
	};
	flag("HK-Logging", "Allgemeine Protokollierung");
	for (int i = 1; i <= 3; ++i)
		flag(QString("HK%1-Logging").arg(i), QString("Protokollierung für Skript %1").arg(i));
	flag("HK-LoggingHeizkurvenkontrolle", "Protokollierung der Heizkurvenkontrolle");
	// Dieselben Grenzen werden auch beim Erzeugen des ReGa-Skripts geprüft.
	QList<QWidget*> labels;
	auto number = [this, &settings, &labels](QString name, QString label, SettingRange range)
	{
		auto* spin = new DecimalSpinBox;
		spin->setObjectName(name);
		spin->setLocale(QLocale::c());
		spin->setDecimals(range.decimals);
		spin->setRange(range.minimum, range.maximum);
		spin->setSingleStep(range.step);
		spin->setKeyboardTracking(false);
		connect(spin, &QDoubleSpinBox::editingFinished, this, [this, name, spin]
		{
			if (calendarForm.isEnabled())
				desired[options.prefix + name].SetContent(QString::number(spin->value()));
		});
		numbers.insert(name, spin);
		settings->addRow(label, spin);
		labels.append(settings->labelForField(spin));
		connect(spin, &QDoubleSpinBox::valueChanged, this, [this, name](double value)
		{
			desired[options.prefix + name].SetContent(QString::number(value));
		});
	};
	settings = group("Termineinstellungen");
	number("HK1-Vorlaufzeit", "Zeithorizont der Terminabfrage (min)", horizonRange);
	settings = group("Rückstellungsverhalten");
	flag("HK2-Hand-Grundtemp", "Räume um 01:00 Uhr auf Grundtemperatur zurückstellen");
	flag("HK2-Hand-Temp", "Manuelle Temperatur am Terminende beibehalten");
	settings = group("Temperatureinstellungen");
	number("HK2-Grundtemperatur", "Grundtemperatur (°C)", temperatureRange);
	number("HK2-A.Temp.Grenze", "Außentemperaturgrenze (°C)", temperatureRange);
	settings = group("Heizkurve und Vorlaufzeiten (min) nach Außentemperatur");
	number("HK2-Kurvenanpassung", "Kurvenanpassung", adjustmentRange);
	auto* points = new QHBoxLayout;
	for (QString temp : {"−10", "−5", "0", "8", "10", "12", "15", "17,5"})
	{
		auto* column = new QVBoxLayout;
		points->addLayout(column);
		auto* caption = new QLabel(temp + " °C");
		caption->setAlignment(Qt::AlignCenter);
		column->addWidget(caption);
		auto* edit = new QSpinBox;
		edit->setObjectName("HK2-Kurve-" + QString::number(curve.size()));
		edit->setRange(int(curveRange.minimum), int(curveRange.maximum));
		edit->setSingleStep(int(curveRange.step));
		edit->setKeyboardTracking(false);
		curve.append(edit);
		column->addWidget(edit);
		auto updateCurve = [this]
		{
			QStringList values;
			for (auto* point : curve)
				values << QString::number(point->value());
			desired[options.prefix + "HK2-Kurve"].SetContent(values.join(';'));
		};
		connect(edit, &QSpinBox::valueChanged, this, updateCurve);
		connect(edit, &QSpinBox::editingFinished, this, updateCurve);
	}
	points->addStretch();
	settings->addRow(points);
	// Die vier Einzelwerte stehen gruppenübergreifend in derselben Spalte.
	// Alle acht Stützstellen der Heizkurve erhalten dieselbe Breite wie die Einzelwerte.
	int labelWidth = 0;
	for (auto* label : labels)
		labelWidth = qMax(labelWidth, label->sizeHint().width());
	for (auto* label : labels)
		label->setMinimumWidth(labelWidth);
	int numberWidth = curve.first()->sizeHint().width();
	for (auto* spin : std::as_const(numbers))
		numberWidth = qMax(numberWidth, spin->sizeHint().width());
	for (auto* spin : std::as_const(numbers))
		spin->setFixedWidth(numberWidth);
	for (auto* spin : std::as_const(curve))
		spin->setFixedWidth(numberWidth);
	groups->addStretch();
	auto* assignmentPage = page("Kalenderzuordnung");
	columns(assignments, {"Id", "Name", "Zugeordnete Räume"}, {95, 245, 380});
	assignments.horizontalHeader()->setSectionsClickable(true);
	connect(assignments.horizontalHeader(), &QHeaderView::sectionClicked, this,
			[this](int column) { assignments.sortItems(column, Qt::AscendingOrder); });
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
	columns(roomList, {"Name", "S/H/HS", "Temp.", "Grund.", "Faktor", "Einsch.", "Aussch.", "Heizgr.", "Info"},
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
			if (!desired.value(rooms).m_strContent.isEmpty() || !desired.value(groups).m_strContent.isEmpty())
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
			for (auto const& consequence : consequences)
			{
				if (QMessageBox::warning(this, "Kalendermodus wechseln",
										 consequence + "\n\nKalendermodus wirklich wechseln?",
										 QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
				{
					// Die abgebrochene Auswahl ohne erneute Rückfrage zurücksetzen.
					QSignalBlocker blocker(&mode);
					mode.setCurrentText(previous);
					return;
				}
			}
			for (auto const& key : {rooms, groups})
				if (desired.contains(key))
					desired[key].ClearContent();
		}
		++resourceRequest;
		reload();
		warnDowngrade();
	});
	navigation.setFixedWidth(navigation.sizeHintForColumn(0) + 40);
	connect(&pages, &QStackedWidget::currentChanged, this, [this]
	{
		if (calendarForm.isEnabled())
			reload();
	});
	closeInstallation();
}

// Bei unklarem CCU-Stand bleibt der Entwurf einsehbar, bis die Verbindung getrennt wird.
void InstallationDialog::lockAfterFailedUpdate()
{
	++resourceRequest;
	apply.setEnabled(false);
	calendarForm.setEnabled(false);
	for (int i = 1; i < pages.count(); ++i)
		pages.widget(i)->setEnabled(false);
}

// Erst nach dem Aufbau aller Seiten messen. Die Scrollfläche allein meldet als
// Mindestgröße nur den Platz für ihre Bildlaufleisten, nicht für die fünf Gruppen.
void InstallationDialog::restoreWindowGeometry(QByteArray const& geometry)
{
	ensurePolished();
	bool const restored = restoreGeometry(geometry);
	create();
	settingsScroll->setMinimumSize(settingsScroll->widget()->sizeHint());
	layout()->activate();
	auto const required = minimumSizeHint();
	settingsScroll->setMinimumSize(0, 0);

	// Bei kleinen Bildschirmen müssen Titelleiste und Schaltflächen erreichbar bleiben.
	// In diesem Fall darf die Einstellungsseite weiterhin scrollen.
	auto adjustMinimum = [this, required](QScreen* screen)
	{
		if (!screen)
			return;
		auto const available = screen->availableGeometry().marginsRemoved(windowHandle()->frameMargins());
		setMinimumSize(required.boundedTo(available.size()));
	};
	connect(windowHandle(), &QWindow::screenChanged, this, adjustMinimum);
	adjustMinimum(screen());
	if (!isMaximized() && !isFullScreen())
	{
		auto const area = screen()->availableGeometry();
		auto const available = area.marginsRemoved(windowHandle()->frameMargins()).size();
		resize((restored ? size() : QSize(1080, 760)).expandedTo(minimumSize()).boundedTo(available));
		if (!restored || !area.contains(frameGeometry()))
			move(pos() + area.center() - frameGeometry().center());
	}
}

// CCU und Kalender teilen sich wie in IDD_PAGE_CONNECT die Spalte links vom Logo.
// Auch ausgeblendete Beschriftungen berücksichtigen, damit beim Moduswechsel nichts springt.
void InstallationDialog::alignConnectionFields(QFormLayout* form, QVBoxLayout* column)
{
	connectionLayout->removeWidget(&calendarForm);
	column->addWidget(&calendarForm);
	credentials->setContentsMargins(0, 0, 0, 0);
	QList<QWidget*> labels;
	int width = 0;
	for (auto* layout : {form, credentials})
	{
		layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
		for (int row = 0; row < layout->rowCount(); ++row)
		{
			auto* item = layout->itemAt(row, QFormLayout::LabelRole);
			if (item && item->widget())
			{
				labels.append(item->widget());
				width = qMax(width, item->widget()->sizeHint().width());
			}
		}
	}
	for (auto* label : labels)
		label->setMinimumWidth(width);
}

// Die Sitzung aufräumen und bis zur nächsten Verbindung nur die erste Seite freigeben.
void InstallationDialog::closeInstallation()
{
	++resourceRequest;
	m_lstDevices = CListDevices{};
	options.roomChanges.clear();
	options.renamedVariables.clear();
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
void InstallationDialog::openInstallation(CListSystemVariables vars, CListPrograms progs, bool simulate)
{
	// Den ursprünglichen CCU-Stand für den späteren Vergleich aufheben.
	// Alle Eingaben und automatischen Korrekturen betreffen nur die Arbeitskopie desired.
	variables = std::move(vars);
	programs = std::move(progs);
	simulation = simulate;
	desired.clear();
	auto const detected = AnalyseLoadedData(options, variables, programs);
	if (!detected.isEmpty())
		modeStatus.setText("Erkannter Kalendermodus: " + detected);
	else if (!programs.contains(options.prefix + "HK-Skript 1") && variables.isEmpty())
		modeStatus.setText("Neue Installation");
	else
		modeStatus.setText("Kalendermodus nicht eindeutig. Bitte Modus auswählen.");
	// Die Modusauswahl würde reload() auslösen, bevor alle Einstellungen übernommen sind.
	QSignalBlocker blocker(&mode);
	mode.setCurrentIndex(mode.findText(detected));
	path.setText(options.directory);
	path.setEnabled(false);
	browse.setEnabled(false);
	force.setChecked(options.force);
	skip.setChecked(options.skipPrograms);
	for (int i = 1; i < pages.count(); ++i)
		pages.widget(i)->setEnabled(true);
	calendarForm.show();
	calendarForm.setEnabled(true);
	reload();
	initialValues = desired;
	if (detected.isEmpty())
		QMessageBox::information(this, "Kalendermodus", modeStatus.text() +
			(variables.isEmpty() ? "\nBitte den Modus für Skript 1 wählen." : ""));
	else
	{
		auto const conflicts = CalendarConflicts(variables, options.prefix, detected);
		if (!conflicts.isEmpty())
			QMessageBox::warning(this, "Widersprüchliche Kalenderdaten",
				"Erkannter Modus: " + detected + "\nBeim Speichern werden diese fremden Kalenderzugänge gelöscht:\n" +
				conflicts.join('\n') + "\nBitte den Modus prüfen.");
	}
	warnDowngrade();
	auto const corrections = AnalyseRoomData(options, desired);
	if (!corrections.isEmpty())
	{
		refreshTables();
		QMessageBox::warning(
			this, "Raumzuordnung prüfen",
			"Folgende Änderungen sind für das Speichern vorgemerkt. Bitte prüfen Sie die Räume und Zuordnungen.\n\n" +
				corrections.join('\n'));
	}
}

// Frühzeitig melden, wenn die CCU neuere Skripte als der gewählte Ordner enthält.
void InstallationDialog::warnDowngrade()
{
	QStringList newer;
	UpdatePrograms(options, programs, &newer);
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
	UpdateSystemVariables(options, variables, desired);
	for (auto it = fields.cbegin(); it != fields.cend(); ++it)
	{
		auto value = desired.value(options.prefix + it.key()).m_strContent;
		it.value()->setText(value);
		if (credentials->indexOf(it.value()) >= 0)
		{
			// Das Kürzel im Variablennamen bestimmt, welche Zugangsdaten der Kalender benötigt.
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
		auto value = desired.value(options.prefix + it.key()).m_strContent;
		it.value()->setChecked(value.compare("true", Qt::CaseInsensitive) == 0 || value == "1");
	}
	for (auto it = numbers.cbegin(); it != numbers.cend(); ++it)
	{
		QSignalBlocker blocker(it.value());
		it.value()->setValue(desired.value(options.prefix + it.key()).m_strContent.toDouble());
	}
	// Die Stützpunkte stehen gemeinsam in einer Systemvariablen. Erst nach dem Laden
	// aller Felder dürfen Änderungen die gesamte Kurve zurückschreiben.
	auto const values = desired.value(options.prefix + "HK2-Kurve").m_strContent.split(';');
	for (int i = 0; i < curve.size(); ++i)
	{
		QSignalBlocker blocker(curve[i]);
		curve[i]->setValue(values.value(i).toInt());
	}
	credentials->setRowVisible(&fetch, !options.mode.isEmpty());
	fetch.setText(options.mode.startsWith("Church") ? "Ressourcen laden" : "Ressourcenliste bearbeiten …");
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
	auto const updates = UpdatePrograms(preview, programs, &newer, &error);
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
		if (!update.error.isEmpty())
			programList.item(programList.rowCount() - 1, 3)->setToolTip(update.error);
		if (!update.code.isEmpty() && programs.contains(it.key()))
			programList.item(programList.rowCount() - 1, 0)->setData(Qt::UserRole, update.code);
	}
}

// Wie CPagePrograms den neuen Stand links und den gelesenen Stand rechts schreibgeschützt öffnen.
void InstallationDialog::OnBnClickedBtWinmerge()
{
	auto const* item = programList.item(programList.currentRow(), 0);
	if (!item || !item->data(Qt::UserRole).isValid())
		return;
	auto const name = item->text();
	auto const* program = programs.Find(name);
	if (!program)
		return;
	QString executable;
#ifdef Q_OS_WIN
	QSettings const registration(
		"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\WinMerge.exe",
		QSettings::Registry64Format);
	executable = registration.value(".").toString();
	if (!QFileInfo(executable).isFile())
		executable = qEnvironmentVariable("ProgramFiles") + "/WinMerge/WinMergeU.exe";
#elif defined(Q_OS_LINUX)
	executable = QStandardPaths::findExecutable("meld");
#endif
	if (!QFileInfo(executable).isFile())
	{
#ifdef Q_OS_LINUX
		QMessageBox::information(this, "Skriptvergleich", "Für den Skriptvergleich bitte Meld installieren.");
#else
		QMessageBox::information(this, "Skriptvergleich", "WinMerge wurde nicht gefunden.");
#endif
		return;
	}

	// Keine CCU-Namen als Dateipfade verwenden. Jeder Vergleich erhält ein eigenes Verzeichnis.
	QTemporaryDir directory(QDir::temp().filePath("HeizkalenderInstallationQT-XXXXXX"));
	auto const write = [](QString const& path, QString text)
	{
		QFile file(path);
		auto const data = text.replace("\r\n", "\n").replace("\n", "\r\n").toUtf8();
		return file.open(QIODevice::WriteOnly | QIODevice::NewOnly) && file.write(data) == data.size() && file.flush();
	};
	auto code = item->data(Qt::UserRole).toString();
	code.replace("string vrp=\"\";", "string vrp=" + regaString(options.prefix) + ";");
	auto const left = directory.filePath("New.hsc");
	auto const right = directory.filePath("Old.hsc");
	if (!directory.isValid() || !write(left, code) || !write(right, program->m_strSkriptAlt))
	{
		QMessageBox::warning(this, "Skriptvergleich", "Die Vergleichsdateien konnten nicht erstellt werden.");
		return;
	}
#ifdef Q_OS_LINUX
	QStringList const arguments{"--label", "Neue Version: " + name, "--label", "Alte Version: " + name, left, right};
#else
	QStringList const arguments{"/e", "/u", "/wl", "/wr", "/dl", "Neue Version: " + name, "/dr",
								"Alte Version: " + name, QDir::toNativeSeparators(left), QDir::toNativeSeparators(right)};
#endif
	if (!QProcess::startDetached(executable, arguments))
	{
		QMessageBox::warning(this, "Skriptvergleich", "Vergleichsprogramm konnte nicht gestartet werden.");
		return;
	}
	directory.setAutoRemove(false);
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
	switch (value.m_dataType)
	{
	case DataType::ivtString:
		type = "String";
		break;
	case DataType::ivtFloat:
		type = "Float";
		break;
	case DataType::ivtBinary:
		type = value.m_dataSubType == DataSubType::istAlarm ? "Alarm" : "Boolean";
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
	addField("ID", QString::number(value.m_id));
	addField("Typ", type);
	addField("Name", name);
	addField("Beschreibung", value.m_strDescription);
	addField("Neuer Inhalt", info == "Wird gelöscht" ? QString{} : value.m_strContent);
	addField("Alter Inhalt",
			 variables.value(options.renamedVariables.key(name, options.roomChanges.key(name, name))).m_strContent);
	addField("Status", info.isEmpty() ? "Unverändert" : info);
	addField("Protokolliert", BoolToString(value.m_bProtocoll));
	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
	form->addRow(buttons);
	connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	dialog.resize(600, dialog.sizeHint().height());
	dialog.exec();
}

// Ohne Modus oder Ressourcenliste bleiben die abhängigen Seiten gesperrt.
void InstallationDialog::updateNavigation()
{
	bool const ready = calendarForm.isEnabled() && !options.mode.isEmpty();
	bool const rooms = !desired.value(options.prefix + "HK1-R-Liste").m_strContent.isEmpty();
	for (int i = 1; i < navigation.count(); ++i)
	{
		bool const enabled = ready && (rooms || (i != 3 && i != 4));
		navigation.item(i)->setFlags(enabled ? Qt::ItemIsEnabled | Qt::ItemIsSelectable : Qt::NoItemFlags);
	}
	apply.setEnabled(ready);
}

// Die drei Listen aus den aktuellen Daten neu aufbauen.
void InstallationDialog::refreshTables()
{
	if (pages.currentIndex() == 3 && desired.value(options.prefix + "HK1-R-Liste").m_strContent.isEmpty())
		navigation.setCurrentRow(0);
	updateNavigation();
	if (programList.isVisibleTo(&pages))
		refreshPrograms();
	entries.setRowCount(0);
	roomList.setRowCount(0);
	for (auto const& v : std::as_const(desired))
	{
		auto const name = v.m_strName;
		auto const base = name.mid(options.prefix.size());
		if (!matchesCalendarMode(base, options.mode))
		{
			if (variables.contains(name))
				appendRow(entries, {name, {}, "Wird gelöscht"});
			continue;
		}
		QString info;
		// Bei umbenannten Räumen steht im CCU-Bestand noch der alte Name.
		// Ein Typwechsel erfordert dagegen das Löschen und Neuanlegen der Variablen.
		if (v.m_bModifiedName || options.roomChanges.values().contains(name))
			info = "Umbenannt";
		else if (!variables.contains(options.roomChanges.key(name, name)))
			info = "Neu";
		else if (variables.contains(name) && !variables.value(name).SameType(v))
			info = "Neu anlegen";
		else if (variables.value(name) != v)
			info = "Geändert";
		appendRow(entries, {name, v.m_strContent, info});
		for (int col = 0; col < entries.columnCount(); ++col)
		{
			auto* item = entries.item(entries.rowCount() - 1, col);
			item->setFlags(item->flags() & ~Qt::ItemIsEditable);
		}
		if (base.startsWith("HKG-Raum-"))
			appendRoom(v, info);
	}
	assignments.setRowCount(0);
	auto const rooms = LoadRoomMapFromSysVars(desired, options.prefix);
	auto const prefix = options.prefix + "HKG-Raum-";
	for (auto const& [id, entry] : rooms)
	{
		auto labels = entry.m_lstRaeume;
		for (auto& label : labels)
			if (label.startsWith(prefix))
				label.remove(0, prefix.size());
		int const row = assignments.rowCount();
		assignments.insertRow(row);
		assignments.setItem(row, 0, new ResourceItem(id));
		assignments.setItem(row, 1, new ResourceItem(entry.m_strResourceName));
		// Den Ersatzschlüssel nur zum Sortieren verwenden. Ein fehlender Name bleibt beim Speichern leer.
		if (entry.m_strResourceName.trimmed().isEmpty())
			assignments.item(row, 1)->setData(Qt::UserRole, id);
		assignments.setItem(row, 2, new ResourceItem(labels.join("; ")));
		// Die Anzeige ohne Präfix genügt dem Benutzer. Zum Speichern brauchen wir die vollständigen Namen.
		assignments.item(row, 2)->setData(Qt::UserRole, entry.m_lstRaeume.join('+'));
	}
	assignments.sortItems(1, Qt::AscendingOrder);
}

// Die Antwort beider Kalenderdienste über denselben Raumabgleich verarbeiten.
void InstallationDialog::readResources()
{
	bool ct = options.mode == "ChurchTools";
	if (options.mode == "Google" || options.mode == "iCal")
	{
		auto const before = desired;
		QString list = desired.value(options.prefix + "HK1-R-Liste").m_strContent;
		for (;;)
		{
			bool ok;
			list = QInputDialog::getMultiLineText(this, "Kalenderressourcen",
				"Eine Ressource pro Zeile (ID oder ID=Name). Entfernte IDs verlieren ihre Zuordnung.",
				QString(list).replace(';', '\n'), &ok).trimmed().replace('\n', ';');
			if (!ok)
				return;
			auto const error = ApplyResources(list, options, desired);
			if (error.isEmpty())
				break;
			QMessageBox::warning(this, "Kalenderressourcen", error);
		}
		showResourceResult(before, int(desired.size() - before.size()));
		return;
	}
	auto org = fields.value(ct ? "HK1-CT-Gemeindename" : "HK1-CD-OrganisationsId")->text().trimmed();
	auto token = fields.value(ct ? "HK1-CT-Token" : "HK1-CD-Token")->text().trimmed();
	if (org.isEmpty() || token.isEmpty())
	{
		status.setText("Bitte Organisation und Token angeben.");
		return;
	}
	if ((!desired.value(options.prefix + "HK1-R-Liste").m_strContent.isEmpty() ||
		 !desired.value(options.prefix + "HK2-HKG-Liste").m_strContent.isEmpty()) &&
		QMessageBox::question(this, "Kalenderressourcen aktualisieren",
							  "Zuordnungen für weiterhin gelieferte Ressourcen bleiben erhalten. "
							  "Entfallene Zuordnungen werden entfernt, die Räume bleiben bestehen. "
							  "Fehlende Räume und Zuordnungen werden angelegt. Fortfahren?",
							  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
		return;
	int const request = ++resourceRequest;
	auto done = [this, request](QMap<int, QString> result, QString error)
	{
		// Nach einem neuen Abruf oder dem Trennen der Verbindung ist die alte Antwort hinfällig.
		if (request != resourceRequest)
			return;
		if (!error.isEmpty())
		{
			status.setText(error);
			return;
		}
		if (result.isEmpty() && !desired.value(options.prefix + "HK1-R-Liste").m_strContent.isEmpty() &&
			QMessageBox::question(this, "Keine Ressourcen",
				"Die Abfrage lieferte keine Ressourcen. Alle bisherigen Zuordnungen entfernen?",
				QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
			return;
		auto const before = desired;
		int const created = ReadResources(result, options, desired);
		showResourceResult(before, created);
	};
	if (ct)
	{
		auto const answer = QMessageBox::question(this, "ChurchTools", "Alle Ressourcentypen einlesen? Mit Nein werden nur Räume geladen.",
			QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::No);
		if (answer != QMessageBox::Cancel)
			calendar.readChurchTools(org, token, answer == QMessageBox::Yes, done);
	}
	else
		calendar.readChurchDesk(org, token, done);
}

// Die eingelesenen Räume anzeigen und das Ergebnis melden.
void InstallationDialog::showResourceResult(CListSystemVariables const& before, int created)
{
	refreshTables();
	status.setText((desired == before ? QString("Raumliste unverändert.") : QString("Raumliste aktualisiert.")) +
				   QString(" Neue Räume: %1.").arg(created));
}

// Leere Einträge in der Mitte erhalten die Zuordnung aller nachfolgenden Ressourcen.
void InstallationDialog::saveAssignments()
{
	CMapRaumListe rooms;
	auto const selected = assignments.currentRow();
	// Nach dem Neuaufbau kann dieselbe Ressource in einer anderen Zeile stehen.
	auto const selectedId = selected >= 0 ? assignments.item(selected, 0)->text() : QString{};
	for (int row = 0; row < assignments.rowCount(); ++row)
	{
		auto& entry = rooms[assignments.item(row, 0)->text()];
		entry.m_strResourceName = assignments.item(row, 1)->text();
		entry.m_lstRaeume = assignments.item(row, 2)->data(Qt::UserRole).toString().split('+', Qt::SkipEmptyParts);
	}
	SaveRoomMapToSysVars(rooms, desired, options.prefix);
	refreshTables();
	for (int row = 0; row < assignments.rowCount(); ++row)
		if (assignments.item(row, 0)->text() == selectedId)
			assignments.selectRow(row);
}

// Eine manuell eingegebene Ressourcen-ID auf Trennzeichen und doppelte Vergabe prüfen und einfügen.
void InstallationDialog::addResource()
{
	auto const id = QInputDialog::getText(this, "Kalenderressource", "ID oder ID=Name").trimmed();
	if (id.isEmpty())
		return;
	if (!CheckResources(id).isEmpty() || id.contains(';'))
	{
		QMessageBox::warning(this, "Kalenderressource", "Ungültige Ressourcen-ID.");
		return;
	}
	for (int i = 0; i < assignments.rowCount(); ++i)
	{
		if (assignments.item(i, 0)->text() == id.section('=', 0, 0))
		{
			assignments.selectRow(i);
			return;
		}
	}
	appendRow(assignments, {id.section('=', 0, 0), id.section('=', 1), {}});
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
	list->setItemDelegate(new CellToolTipDelegate(list));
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
	if (calendarForm.isHidden())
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

// Den Plan neu berechnen, auf Konflikte hinweisen und die Änderungen bestätigen lassen.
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
	if (plan.programsSkipped && !installed.m_strName.isEmpty() &&
		installedMode(installed.m_strSkript, variables, options.prefix) != options.mode)
	{
		QMessageBox::warning(this, "Installationsplan", warning + "Der Moduswechsel erfordert ein Programmupdate.");
		return false;
	}
	// Ohne Änderungen endet der Dialog wie im Original.
	if (plan.changes.isEmpty())
	{
		QMessageBox::information(this, "Installationsplan", warning + "Keine Änderungen.");
		closeInstallation();
		close();
		return false;
	}

	QMessageBox confirm(QMessageBox::Warning, "Änderungen bestätigen", {}, QMessageBox::Yes | QMessageBox::No, this);
	confirm.setTextFormat(Qt::PlainText);
	confirm.setText(
		warning +
		(simulation
			 ? "Änderungen der Simulation lokal speichern?"
			 : "Änderungen jetzt an die CCU übertragen?\nDiese Änderungen können nur durch Einspielen einer aktuellen Sicherung rückgängig gemacht werden."));
	QStringList summary;
	for (auto const& change : std::as_const(plan.changes))
	{
		if (summary.size() == 12)
			break;
		summary << change.action;
	}
	if (summary.size() < plan.changes.size())
		summary << QString("… und %1 weitere Änderungen. Vollständige Liste unter Details.")
					   .arg(plan.changes.size() - summary.size());
	confirm.setInformativeText(summary.join("\n"));
	confirm.setDefaultButton(QMessageBox::No);
	confirm.setEscapeButton(QMessageBox::No);
	confirm.setDetailedText(plan.details());
	return confirm.exec() == QMessageBox::Yes;
}
