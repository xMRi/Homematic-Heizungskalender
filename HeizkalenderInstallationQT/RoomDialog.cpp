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

namespace
{
	QMap<QString, QString> const targets{
		{"IP", "SET_POINT_TEMPERATURE"}, {"RT", "SET_TEMPERATURE"}, {"IT", "SET_TEMPERATURE"}, {"TC", "SETPOINT"}};

	// Die durch Semikolon getrennten Kanalnamen für Prüfung und Test einzeln bereitstellen.
	QStringList channels(QString const& text)
	{
		QStringList result;
		for (auto const& part : text.split(';'))
			if (!part.trimmed().isEmpty())
				result << part.trimmed();
		return result;
	}

	// Entspricht CRaumDlg. Die Eingaben bleiben bis zur Bestätigung im Dialog.
	class RoomDialog : public QDialog
	{
	public:
		// Eingabefelder aus dem Raumwert belegen und die Aktoren je nach Betriebsart auf die Felder verteilen.
		RoomDialog(QString const& initialName, SRaumDaten const& room, ScriptEngine* engine, QWidget* parent)
			: QDialog(parent), connection(engine)
		{
			setWindowTitle("Raum: " + initialName);
			auto* form = new QFormLayout(this);
			name.setMaxLength(64);
			name.setValidator(new QRegularExpressionValidator(QRegularExpression(R"([^ ;+='"#.:]*)"), &name));
			name.setText(initialName);
			form->addRow("Name des Raumes", &name);
			mode.addItem("Heizen", "H");
			mode.addItem("Schalten", "S");
			mode.addItem("Heizen + Schalten", "HS");
			mode.setCurrentIndex(mode.findData(room.m_strMode));
			form->addRow("Modus", &mode);
			for (auto* spin : {&temperature, &base})
			{
				spin->setRange(0, 30);
				spin->setDecimals(1);
				spin->setSingleStep(1);
				spin->setSuffix(" °C");
			}
			temperature.setValue(room.m_dblTemp);
			base.setValue(room.m_dblTempG);
			form->addRow("Wohlfühltemperatur", &temperature);
			form->addRow("Abweichende Grundtemperatur", &base);
			for (auto* spin : {&start, &end, &minimum})
			{
				spin->setRange(-960, 960);
				spin->setSingleStep(5);
				spin->setSuffix(" min");
			}
			start.setValue(room.m_iVBegin);
			end.setValue(room.m_iVEnde);
			minimum.setRange(0, 120);
			minimum.setValue(room.m_iVMininum);
			factor.setRange(0.25, 5.0);
			factor.setDecimals(2);
			factor.setSingleStep(0.1);
			factor.setValue(room.m_dblFaktor);
			form->addRow("Vorzeitiger Heiz-/Schaltbeginn", &start);
			form->addRow("Vorzeitiges Heiz-/Schaltende", &end);
			form->addRow("Faktor Heizkurve", &factor);
			form->addRow("Minimale Vorheizzeit", &minimum);
			for (auto* combo : {&heater, &switches})
			{
				combo->setEditable(true);
				combo->setInsertPolicy(QComboBox::NoInsert);
				combo->setMinimumWidth(310);
				combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
			}
			form->addRow(&sourceLabel, &heater);
			form->addRow("Schaltobjekte / Variablen", &switches);
			type.addItem("IP – Homematic IP", "IP");
			for (QString code : {"RT", "TC", "IT"})
				type.addItem(code + " – Klassik-Thermostate", code);
			type.addItem("SW – Sonstige", "SW");
			form->addRow("Gerätetyp", &type);
			// Wie in IDD_ROOM eine breite Spalte für Namen und Listen und eine schmale für Zahlen.
			form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
			auto const spins = findChildren<QAbstractSpinBox*>();
			int width = 0;
			for (auto* spin : spins)
				width = qMax(width, spin->sizeHint().width());
			for (auto* spin : spins)
				spin->setFixedWidth(width);
			auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
			auto* test = buttons->addButton("Test", QDialogButtonBox::ActionRole);
			test->setEnabled(connection != nullptr);
			if (!connection)
				test->setToolTip("Für den Test ist eine CCU-Verbindung erforderlich.");
			connect(test, &QPushButton::clicked, this, &RoomDialog::testActors);
			connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
			form->addRow(buttons);
			connect(&heater, &QComboBox::currentTextChanged, this, &RoomDialog::detectType);
			connect(&mode, &QComboBox::currentIndexChanged, this, &RoomDialog::updateMode);
			if (room.m_strMode == "H")
				heater.setEditText(room.m_strAktor);
			if (room.m_strMode == "S")
				switches.setEditText(room.m_strAktor);
			if (room.m_strMode == "HS")
			{
				heater.setEditText(room.m_strAktor.section(';', 0, 0));
				switches.setEditText(room.m_strAktor.section(';', 1));
			}
			type.setCurrentIndex(type.findData(room.m_strDevTyp));
			connect(buttons, &QDialogButtonBox::accepted, this, &RoomDialog::accept);
		}

		// Aus Datenpunkten und Systemvariablen die Auswahl für Thermostate, Temperaturquellen und Schalter aufbauen.
		void loadChoices(CListDevices const& devices, QStringList sensors, QStringList outputs)
		{
			for (auto const& device : devices)
			{
				auto const& channel = device.m_strName;
				auto const dp = device.GetDataPointName();
				if (device.ChannelTypeHeizung())
				{
					if (device.IsActualTemperature())
						sensors << channel;
					// Der Sollwert-Datenpunkt bestimmt den Gerätetyp für das Heizskript.
					if (dp == "SET_POINT_TEMPERATURE")
						heaters[channel] = "IP";
					if (dp == "SET_TEMPERATURE")
						heaters[channel] = "RT";
					if (dp == "SETPOINT")
						heaters[channel] = "TC";
				}
				else if (device.IsState() && device.CanWrite())
				{
					outputs << channel;
				}
			}
			sensors.removeDuplicates();
			sensors.sort();
			sources = sensors;
			outputs.removeDuplicates();
			outputs.sort();
			fill(switches, outputs);
			auto const originalType = type.currentIndex();
			updateMode();
			if (originalType >= 0)
				type.setCurrentIndex(originalType);
		}

		// Vor dem Schließen den Raumnamen, die Betriebsart und den Gerätetyp prüfen.
		void accept() override
		{
			auto const text = name.text().trimmed();
			if (text.isEmpty() || (text != originalName && CleanupNameForRoom(text) != text))
			{
				QMessageBox::warning(this, "Raum", "Bitte einen Namen ohne Leerzeichen und Trennzeichen eingeben.");
				return;
			}
			if (reserved.contains(text))
			{
				QMessageBox::warning(this, "Raum", "Dieser Raumname ist bereits vergeben.");
				return;
			}
			if (mode.currentIndex() < 0 || type.currentIndex() < 0)
			{
				QMessageBox::warning(this, "Raum", "Bitte Modus und Gerätetyp wählen.");
				return;
			}
			if (validateActors())
				QDialog::accept();
		}

		// Die Eingaben in eine Kopie des Raums übernehmen. Bei HS steht die Temperaturquelle vor den Schaltobjekten.
		SRaumDaten edited(SRaumDaten room) const
		{
			room.m_strMode = mode.currentData().toString();
			room.m_strDevTyp = type.currentData().toString();
			room.m_dblTemp = temperature.value();
			room.m_dblTempG = base.value();
			room.m_iVBegin = start.value();
			room.m_iVEnde = end.value();
			room.m_iVMininum = minimum.value();
			room.m_dblFaktor = factor.value();
			room.m_strAktor = room.m_strMode == "S" ? switches.currentText() : heater.currentText();
			if (room.m_strMode == "HS" && !switches.currentText().isEmpty())
				room.m_strAktor += ";" + switches.currentText();
			return room;
		}

		QLineEdit name;
		QString originalName;
		QSet<QString> reserved;

	private:
		// Die Auswahlliste ersetzen und dabei auch einen frei eingegebenen Kanalnamen behalten.
		static void fill(QComboBox& combo, QStringList const& names)
		{
			QSignalBlocker blocker(&combo);
			auto current = combo.currentText();
			combo.clear();
			combo.addItems(names);
			combo.setCurrentIndex(combo.findText(current));
			combo.setEditText(current);
		}

		// Beim Heizen den Gerätetyp aus dem Sollwert-Datenpunkt des gewählten Thermostats ableiten.
		void detectType()
		{
			if (mode.currentData() != "H")
				return;
			auto code = heaters.value(heater.currentText());
			if (!code.isEmpty())
				type.setCurrentIndex(type.findData(code));
		}

		// Je nach Betriebsart die passenden Felder freigeben und die Auswahl der Temperaturquelle anpassen.
		void updateMode()
		{
			bool const heating = mode.currentData() == "H";
			bool const combined = mode.currentData() == "HS";
			bool const preheating = heating || combined;
			heater.setEnabled(preheating);
			switches.setEnabled(!heating);
			// Skript 2 verwendet Wohlfühl- und Grundtemperatur auch bei HS für die Vorheizzeit.
			temperature.setEnabled(preheating);
			base.setEnabled(preheating);
			factor.setEnabled(preheating);
			type.setEnabled(heating);
			sourceLabel.setText(combined ? "Temperaturquelle" : "Thermostat-Aktor / Kanal");
			fill(heater, combined ? sources : heaters.keys());
			if (!heating)
				type.setCurrentIndex(type.findData("SW"));
			else
			{
				if (type.currentData() == "SW")
					type.setCurrentIndex(0);
				detectType();
			}
		}

		// Freie Eingaben gegen die geladenen Temperaturquellen prüfen.
		bool validateActors()
		{
			if (mode.currentData() != "HS")
				return true;
			QString const source = heater.currentText().trimmed();
			if (!source.isEmpty() && !sources.contains(source))
			{
				QMessageBox::warning(this, "Raum",
					QString("Die Temperaturquelle „%1“ ist in der aktuellen Auswahl nicht vorhanden. "
							"Wählen Sie einen Temperatursensor oder eine CCU-Systemvariable vom Typ Zahl.").arg(source));
				return false;
			}
			if (source.contains(';') || (!source.isEmpty() && channels(switches.currentText()).contains(source)))
			{
				QMessageBox::warning(
					this, "Raum",
					"Die Temperaturquelle muss ein einzelner Kanal oder eine Variable sein und darf nicht zugleich als Schaltobjekt dienen.");
				return false;
			}
			heater.setEditText(source);
			return true;
		}

		void testActors();
		struct ChannelTest
		{
			QString channel, query;
			bool heating;
		};
		QList<ChannelTest> pending;
		QStringList results;
		void testNext();
		ScriptEngine* connection;
		QComboBox mode, type, heater, switches;
		QLabel sourceLabel;
		QDoubleSpinBox temperature, base, factor;
		QSpinBox start, end, minimum;
		QMap<QString, QString> heaters;
		QStringList sources;
	};

	// Die ausgewählten Kanäle auf der CCU abfragen und die zurückgegebenen Werte je Kanal anzeigen.
	void RoomDialog::testActors()
	{
		if (!connection || !validateActors())
			return;
		auto const selectedMode = mode.currentData().toString();
		auto const heat = heater.isEnabled() ? channels(heater.currentText()) : QStringList{};
		auto const outputs = switches.isEnabled() ? channels(switches.currentText()) : QStringList{};
		if (heat.isEmpty() && outputs.isEmpty())
		{
			QMessageBox::information(this, "Test", "Bitte einen Kanal oder eine Variable auswählen.");
			return;
		}
		pending.clear();
		results.clear();
		// Für jeden Kanal eine Kopie der Testvorlage mit Betriebsart und passendem Datenpunkt ergänzen.
		auto appendTests = [&](QStringList const& names, QString const& resource)
		{
			QFile file(resource);
			if (!file.open(QIODevice::ReadOnly))
				return false;
			auto code = QString::fromUtf8(file.readAll()).replace("\r\n", "\n");
			code.replace("%MODE%", selectedMode);
			code.replace("%TARGET%", selectedMode == "H" ? targets.value(type.currentData().toString()) : QString());
			for (auto const& channel : names)
				pending.append(ChannelTest{channel, QString(code).replace("%CHANNEL%", regaString(channel)), resource == ":/TestHeating.hsc"});
			return true;
		};
		if (!appendTests(heat, ":/TestHeating.hsc") || !appendTests(outputs, ":/TestSwitch.hsc"))
		{
			QMessageBox::warning(this, "Test", "Testskript konnte nicht geladen werden.");
			return;
		}
		setEnabled(false);
		testNext();
	}

	// Jeden Kanal einzeln abfragen, damit eine fehlende Antwort die übrigen Ergebnisse nicht verdeckt.
	void RoomDialog::testNext()
	{
		while (!pending.isEmpty() && pending.first().query != QString::fromLatin1(pending.first().query.toLatin1()))
			results << pending.takeFirst().channel + "\nUngültiger CCU-Zeichensatz.";
		if (pending.isEmpty())
		{
			setEnabled(true);
			QMessageBox message(QMessageBox::Information, "Raum testen", {}, QMessageBox::Ok, this);
			message.setTextFormat(Qt::PlainText);
			message.setText(results.join("\n\n").replace("Fehler#", "Fehler"));
			message.exec();
			return;
		}
		auto const test = pending.takeFirst();
		connection->execute(test.query.toLatin1(), [dialog = QPointer<RoomDialog>(this), test](QByteArray data, QString error)
		{
			if (!dialog)
				return;
			auto lines = QString::fromLatin1(data).split('\n');
			if (lines.last().isEmpty())
				lines.removeLast();
			QString message = test.channel;
			if (!error.isEmpty())
				message += "\n" + error;
			else if (lines.size() != (test.heating ? 2 : 1))
				message += "\nUnvollständige Testantwort der CCU.";
			else if (test.heating)
			{
				if (dialog->mode.currentData() == "H")
					message += "\nZieltemperatur: " + lines.first();
				else if (!lines.first().isEmpty())
					message += "\n" + lines.first();
				if (!lines.last().isEmpty())
					message += "\nIsttemperatur: " + lines.last();
			}
			else
			{
				auto state = lines.first();
				if (state == "true" || state == "1")
					state = "Ein";
				else if (state == "false" || state == "0")
					state = "Aus";
				message += "\nSchaltzustand: " + state;
			}
			dialog->results << message;
			dialog->testNext();
		});
	}
} // namespace

// Die Raumvariable für die Übersicht aufschlüsseln und die Zahlen im lokalen Format darstellen.
void InstallationDialog::appendRoom(CDataSystemVariable const& variable, QString const& info)
{
	SRaumDaten room;
	room.LoadFromString(variable.m_strName, variable.m_strContent,
						GetGrundTemperatur(desired, options.prefix));
	QString const name = variable.m_strName.mid((options.prefix + "HKG-Raum-").size());
	QStringList const values{name,
							 room.m_strMode,
							 locale().toString(room.m_dblTemp, 'f', 1),
							 locale().toString(room.m_dblTempG, 'f', 1),
							 locale().toString(room.m_dblFaktor, 'f', 2),
							 QString::number(room.m_iVBegin),
							 QString::number(room.m_iVEnde),
							 room.m_strAktor,
							 info};
	int const row = roomList.rowCount();
	roomList.insertRow(row);
	for (int col = 0; col < values.size(); ++col)
	{
		auto* item = new QTableWidgetItem(values[col]);
		if (col >= 2 && col <= 6)
			item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
		roomList.setItem(row, col, item);
	}
}

// Bei mehreren Umbenennungen den ursprünglichen CCU-Namen behalten und alle Kalenderzuordnungen nachführen.
void InstallationDialog::changeRoomReferences(QString const& oldKey, QString const& newKey)
{
	auto const original = options.roomChanges.key(oldKey, oldKey);
	if (variables.contains(original))
	{
		if (original == newKey)
			options.roomChanges.remove(original);
		else
			options.roomChanges[original] = newKey;
	}
	auto rooms = LoadRoomMapFromSysVars(desired, options.prefix);
	bool changed = false;
	for (auto& pair : rooms)
	{
		auto& keys = pair.second.m_lstRaeume;
		if (!keys.contains(oldKey))
			continue;
		changed = true;
		keys.removeAll(oldKey);
		if (!newKey.isEmpty())
			keys.append(newKey);
	}
	if (changed)
		SaveRoomMapToSysVars(rooms, desired, options.prefix);
	desired.remove(oldKey);
}

// Den Raum nach Rückfrage aus dem Entwurf entfernen. Das Löschen auf der CCU erfolgt beim Speichern.
void InstallationDialog::removeRoom()
{
	int const row = roomList.currentRow();
	if (row < 0)
		return;
	QString const name = roomList.item(row, 0)->text();
	if (QMessageBox::question(this, "Raum löschen", "Raum „" + name + "“ und seine Zuordnungen entfernen?",
							  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
		return;
	changeRoomReferences(options.prefix + "HKG-Raum-" + name, {});
	refreshTables();
}

// Eine negative Zeilennummer legt einen Raum an. Sonst den ausgewählten Raum bearbeiten.
void InstallationDialog::editRoom(int row)
{
	QString const prefix = options.prefix + "HKG-Raum-";
	bool const create = row < 0;
	QString initialName = create ? "NeuerRaum" : roomList.item(row, 0)->text();
	if (create)
	{
		for (int n = 1; desired.contains(prefix + initialName) || !options.roomChanges.value(prefix + initialName).isEmpty(); ++n)
			initialName = "NeuerRaum_" + QString::number(n);
	}
	auto const key = prefix + initialName;
	auto variable = desired.value(key);
	if (create)
		variable.InitNeuerRaum(key, prefix);
	double const defaultBase = GetGrundTemperatur(desired, options.prefix);
	SRaumDaten room;
	room.LoadFromString(key, variable.m_strContent, defaultBase);
	RoomDialog dialog(initialName, room, connection, this);
	dialog.originalName = initialName;
	auto const originalKey = options.roomChanges.key(key, key);
	QStringList sensors = m_lstDevices.temperatureVariables;
	QStringList outputs = m_lstDevices.switchVariables;
	auto const defaults = variableDefaults(options);
	for (auto const& v : std::as_const(desired))
	{
		if (v.m_strName.startsWith(prefix) && v.m_strName != key)
			dialog.reserved.insert(v.m_strName.mid(prefix.size()));
		if (v.m_dataType == DataType::ivtFloat && v.m_dataSubType == DataSubType::istGeneric)
			sensors << v.m_strName;
		if (v.m_dataType == DataType::ivtBinary && v.m_dataSubType == DataSubType::istBool &&
			!defaults.contains(v.m_strName))
			outputs << v.m_strName;
	}
	for (auto it = options.roomChanges.cbegin(); it != options.roomChanges.cend(); ++it)
		if (it.key() != originalKey && !it.value().isEmpty())
			dialog.reserved.insert(it.key().mid(prefix.size()));
	outputs.removeIf([&](QString const& name) { return defaults.contains(name); });
	dialog.loadChoices(m_lstDevices, sensors, outputs);
	if (dialog.exec() != QDialog::Accepted)
		return;
	auto const name = dialog.name.text().trimmed();
	auto const newKey = prefix + name;
	auto changed = dialog.edited(room);
	// Ein vor dem Speichern erneut angelegter Raum kann seine ursprüngliche ID behalten.
	if (create && options.roomChanges.contains(newKey) && options.roomChanges.value(newKey).isEmpty())
	{
		options.roomChanges.remove(newKey);
		variable = variables.value(newKey);
		changed.m_strStatus = variable.m_strContent.section(';', 0, 0);
	}
	if (create && changed.m_strAktor == "Heizgruppe: " + initialName)
		changed.m_strAktor = "Heizgruppe: " + name;
	if (!create && newKey != key)
		changeRoomReferences(key, newKey);
	variable.m_strName = newKey;
	// Beide Fassungen gleich formatieren. Bei gleichen Einstellungen den ursprünglichen CCU-Text behalten.
	QString const encoded = changed.GetAsString(defaultBase);
	if (create || encoded != room.GetAsString(defaultBase))
		variable.SetContent(encoded);
	// Bei einer manuellen Umbenennung schreibt das Original auch die Raumeinstellungen.
	if (!create && newKey != key)
		variable.m_bModified = true;
	desired.insert(newKey, variable);
	refreshTables();
	for (int i = 0; i < roomList.rowCount(); ++i)
		if (roomList.item(i, 0)->text() == name)
			roomList.selectRow(i);
}
