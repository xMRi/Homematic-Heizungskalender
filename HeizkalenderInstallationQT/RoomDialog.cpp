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
	// Eine Raumvariable enthält alle Einstellungen als Text. Für Liste und Dialog in einzelne Felder zerlegen.
	struct Room
	{
		QString state, mode, type, actors;
		double temperature, base, factor;
		int start, end, minimum;

		// Ältere Räume können den Modus V enthalten. Fehlende Zusatzwerte durch die üblichen Vorgaben ergänzen.
		Room(QString const& value, double defaultBase)
		{
			auto const parts = value.split(';');
			state = parts.value(0);
			mode = parts.value(1);
			if (mode == "V")
				mode = "S";
			type = parts.value(2);
			// Ab dem siebten Feld gehört der gesamte Rest zum Aktor, auch bei mehreren Kanälen.
			actors = value.section(';', 6);
			auto const temperatures = parts.value(3).split('/');
			auto const times = parts.value(4).split('*');
			temperature = temperatures.value(0).toDouble();
			base = temperatures.value(1).isEmpty() ? defaultBase : temperatures[1].toDouble();
			start = times.value(0).toInt();
			factor = times.value(1).isEmpty() ? 1.0 : times[1].toDouble();
			minimum = times.value(2).isEmpty() ? 15 : times[2].toInt();
			end = parts.value(5).toInt();
		}

		// Den Raumwert für die Heizkalender-Skripte zusammensetzen. Standardwerte dürfen entfallen.
		QString encode(double defaultBase) const
		{
			QString temperatures = QString::number(temperature);
			if (base != defaultBase)
				temperatures += "/" + QString::number(base);
			QString times = QString::number(start);
			// Bei abweichender Mindestzeit den Platz für den Faktor auch dann freihalten, wenn er 1 ist.
			if (factor != 1 || minimum != 15)
				times += "*";
			if (factor != 1)
				times += QString::number(factor);
			if (minimum != 15)
				times += "*" + QString::number(minimum);
			return QStringList{state, mode, type, temperatures, times, QString::number(end), actors}.join(';');
		}
	};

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
		RoomDialog(QString const& initialName, Room const& room, ScriptEngine* engine, QWidget* parent)
			: QDialog(parent), connection(engine)
		{
			setWindowTitle("Raum: " + initialName);
			auto* form = new QFormLayout(this);
			name.setMaxLength(64);
			name.setText(initialName);
			form->addRow("Name des Raumes", &name);
			mode.addItem("Heizen", "H");
			mode.addItem("Schalten", "S");
			mode.addItem("Heizen + Schalten", "HS");
			mode.setCurrentIndex(mode.findData(room.mode));
			form->addRow("Modus", &mode);
			for (auto* spin : {&temperature, &base})
			{
				spin->setRange(0, 30);
				spin->setDecimals(1);
				spin->setSingleStep(0.1);
				spin->setSuffix(" °C");
			}
			temperature.setValue(room.temperature);
			base.setValue(room.base);
			form->addRow("Wohlfühltemperatur", &temperature);
			form->addRow("Abweichende Grundtemperatur", &base);
			for (auto* spin : {&start, &end, &minimum})
			{
				spin->setRange(-960, 960);
				spin->setSingleStep(5);
				spin->setSuffix(" min");
			}
			start.setValue(room.start);
			end.setValue(room.end);
			minimum.setRange(0, 120);
			minimum.setValue(room.minimum);
			factor.setRange(0.25, 5.0);
			factor.setDecimals(2);
			factor.setSingleStep(0.1);
			factor.setValue(room.factor);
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
			if (room.mode == "H")
				heater.setEditText(room.actors);
			if (room.mode == "S")
				switches.setEditText(room.actors);
			if (room.mode == "HS")
			{
				heater.setEditText(room.actors.section(';', 0, 0));
				switches.setEditText(room.actors.section(';', 1));
			}
			type.setCurrentIndex(type.findData(room.type));
			connect(buttons, &QDialogButtonBox::accepted, this, [this]
			{
				if (validateActors())
					accept();
			});
		}

		// Aus Datenpunkten und Systemvariablen die Auswahl für Thermostate, Temperaturquellen und Schalter aufbauen.
		void loadChoices(QTableWidget const& devices, QStringList sensors, QStringList outputs)
		{
			for (int i = 0; i < devices.rowCount(); ++i)
			{
				QString const channel = devices.item(i, 2)->text();
				int const kind = devices.item(i, 3)->text().toInt();
				QString const dp = devices.item(i, 4)->text().section('.', -1);
				if (kind == 17 || kind == 22)
				{
					if (dp == "ACTUAL_TEMPERATURE" || dp == "TEMPERATURE")
						sensors << channel;
					if (dp == "SET_POINT_TEMPERATURE")
						heaters[channel] = "IP";
					if (dp == "SET_TEMPERATURE")
						heaters[channel] = "RT";
					if (dp == "SETPOINT")
						heaters[channel] = "TC";
				}
				else if (dp == "STATE" && (devices.item(i, 5)->text().toInt() & 2))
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
			if (text.isEmpty() || (text != originalName && text.contains(QRegularExpression(R"([\s;+='".#:\\])"))))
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
			QDialog::accept();
		}

		// Die Eingaben in eine Kopie des Raums übernehmen. Bei HS steht die Temperaturquelle vor den Schaltobjekten.
		Room edited(Room room) const
		{
			room.mode = mode.currentData().toString();
			room.type = type.currentData().toString();
			room.temperature = temperature.value();
			room.base = base.value();
			room.start = start.value();
			room.end = end.value();
			room.minimum = minimum.value();
			room.factor = factor.value();
			room.actors = room.mode == "S" ? switches.currentText() : heater.currentText();
			if (room.mode == "HS" && !switches.currentText().isEmpty())
				room.actors += ";" + switches.currentText();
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
			heater.setEnabled(heating || combined);
			switches.setEnabled(!heating);
			temperature.setEnabled(heating || combined);
			factor.setEnabled(heating || combined);
			base.setEnabled(heating);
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

		// Bei Heizen und Schalten darf die einzelne Temperaturquelle nicht zugleich Schaltobjekt sein.
		bool validateActors()
		{
			if (mode.currentData() != "HS")
				return true;
			QString const source = heater.currentText().trimmed();
			if (source.contains(';') || (!source.isEmpty() && channels(switches.currentText()).contains(source)))
			{
				QMessageBox::warning(
					this, "Raum",
					"Die Temperaturquelle muss ein einzelner Kanal oder eine Variable sein und darf nicht zugleich als Schaltobjekt dienen.");
				return false;
			}
			return true;
		}

		void testActors();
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
		QString query;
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
				query += QString(code).replace("%CHANNEL%", regaString(channel)) + "\n";
			return true;
		};
		if (!appendTests(heat, ":/TestHeating.hsc") || !appendTests(outputs, ":/TestSwitch.hsc"))
		{
			QMessageBox::warning(this, "Test", "Testskript konnte nicht geladen werden.");
			return;
		}
		if (query != QString::fromLatin1(query.toLatin1()))
		{
			QMessageBox::warning(this, "Test", "Ein Kanalname enthält Zeichen außerhalb des CCU-Zeichensatzes.");
			return;
		}
		setEnabled(false);
		connection->execute(query.toLatin1(), [dialog = QPointer<RoomDialog>(this), heat, outputs,
											   selectedMode](QByteArray data, QString error)
		{
			if (!dialog)
				return;
			dialog->setEnabled(true);
			auto lines = QString::fromLatin1(data).split('\n');
			if (lines.last().isEmpty())
				lines.removeLast();
			if (!error.isEmpty() || lines.size() != heat.size() * 2 + outputs.size())
			{
				QMessageBox::warning(dialog, "Test", error.isEmpty() ? "Unvollständige Testantwort der CCU." : error);
				return;
			}
			QStringList results;
			int line = 0;
			for (auto const& channel : heat)
			{
				auto const target = lines.at(line++);
				auto const actual = lines.at(line++);
				QString message = channel;
				if (selectedMode == "H")
					message += "\nZieltemperatur: " + target;
				else if (!target.isEmpty())
					message += "\n" + target;
				if (!actual.isEmpty())
					message += "\nIsttemperatur: " + actual;
				results << message;
			}
			for (auto const& channel : outputs)
			{
				auto state = lines.at(line++);
				if (state == "true" || state == "1")
					state = "Ein";
				else if (state == "false" || state == "0")
					state = "Aus";
				results << channel + "\nSchaltzustand: " + state;
			}
			QMessageBox message(QMessageBox::Information, "Raum testen", {}, QMessageBox::Ok, dialog);
			message.setTextFormat(Qt::PlainText);
			message.setText(results.join("\n\n").replace("Fehler#", "Fehler"));
			message.exec();
		});
	}
} // namespace

// Die Raumvariable für die Übersicht aufschlüsseln und die Zahlen im lokalen Format darstellen.
void InstallationDialog::appendRoom(QStringList const& variable, QString const& info)
{
	Room const room(variable[2], desired.value(options.prefix + "HK2-Grundtemperatur").value(2).toDouble());
	QString const name = variable[1].mid((options.prefix + "HKG-Raum-").size());
	QStringList const values{name,
							 room.mode,
							 locale().toString(room.temperature, 'f', 1),
							 locale().toString(room.base, 'f', 1),
							 locale().toString(room.factor, 'f', 2),
							 QString::number(room.start),
							 QString::number(room.end),
							 room.actors,
							 info};
	int const row = roomList.rowCount();
	roomList.insertRow(row);
	for (int col = 0; col < values.size(); ++col)
	{
		auto* item = new QTableWidgetItem(values[col]);
		if (col >= 2 && col <= 6)
			item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
		item->setToolTip(values[col]);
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
	auto& list = desired[options.prefix + "HK2-HKG-Liste"][2];
	auto groups = list.split(';');
	for (auto& group : groups)
	{
		auto keys = group.split('+');
		if (newKey.isEmpty())
			keys.removeAll(oldKey);
		else
			for (auto& key : keys)
				if (key == oldKey)
					key = newKey;
		group = keys.join('+');
	}
	list = groups.join(';');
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
		for (int n = 1; desired.contains(prefix + initialName) || variables.contains(prefix + initialName); ++n)
			initialName = "NeuerRaum_" + QString::number(n);
	}
	auto const key = prefix + initialName;
	auto variable = desired.value(key);
	if (create)
		variable = {"0",
					key,
					"0;H;IP;20;0;30;Heizgruppe: " + initialName,
					"Raumbeschreibung für HK-Skript 2+3",
					"20",
					"11",
					"true",
					"true"};
	double const defaultBase = desired.value(options.prefix + "HK2-Grundtemperatur").value(2).toDouble();
	Room const room(variable.value(2), defaultBase);
	RoomDialog dialog(initialName, room, connection, this);
	dialog.originalName = initialName;
	auto const originalKey = options.roomChanges.key(key, key);
	QStringList sensors = temperatureVariables;
	QStringList outputs = switchVariables;
	auto const defaults = variableDefaults(options);
	for (auto const& v : std::as_const(desired))
	{
		if (v[1].startsWith(prefix) && v[1] != key)
			dialog.reserved.insert(v[1].mid(prefix.size()));
		if (v[4] == "4" && v[5] == "0")
			sensors << v[1];
		if (v[4] == "2" && v[5] == "2" && !defaults.contains(v[1]))
			outputs << v[1];
	}
	for (auto it = options.roomChanges.cbegin(); it != options.roomChanges.cend(); ++it)
		if (it.key() != originalKey)
			dialog.reserved.insert(it.key().mid(prefix.size()));
	outputs.removeIf([&](QString const& name) { return defaults.contains(name); });
	dialog.loadChoices(devices, sensors, outputs);
	if (dialog.exec() != QDialog::Accepted)
		return;
	auto const name = dialog.name.text().trimmed();
	auto const newKey = prefix + name;
	auto changed = dialog.edited(room);
	if (create && changed.actors == "Heizgruppe: " + initialName)
		changed.actors = "Heizgruppe: " + name;
	if (!create && newKey != key)
		changeRoomReferences(key, newKey);
	variable[1] = newKey;
	// Beide Fassungen gleich formatieren. Bei gleichen Einstellungen den ursprünglichen CCU-Text behalten.
	QString const encoded = changed.encode(defaultBase);
	if (create || encoded != room.encode(defaultBase))
		variable[2] = encoded;
	desired.insert(newKey, variable);
	refreshTables();
	for (int i = 0; i < roomList.rowCount(); ++i)
		if (roomList.item(i, 0)->text() == name)
			roomList.selectRow(i);
}
