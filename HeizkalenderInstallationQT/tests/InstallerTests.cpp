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
#ifdef Q_OS_LINUX
#include "ConnectionProfiles.h"
#endif
#include <stdexcept>

// Auch im Release-Build jede Bedingung prüfen und den ersten Fehler mit Zeilennummer ausgeben.
#define CHECK(expr)                                                                                                    \
	do                                                                                                                 \
	{                                                                                                                  \
		if (!(expr))                                                                                                   \
			throw std::runtime_error(std::to_string(__LINE__) + " " #expr);                                            \
	} while (false)

// ReGa-Ausgabe, Raumformate und das bisherige Speicherformat der Qt-Simulation prüfen.
static void TestData()
{
	CListSystemVariables vars;
	CHECK(vars.LoadFromString("42\tHK-Log\tA%09B%250A%0D%0A\tText\t20\t11\ttrue\tfalse\r\n"));
	auto const* log = vars.Find("HK-Log");
	CHECK(log && log->m_strContent == "A\tB%0A\r\n" && log->m_bProtocoll && !log->m_bVisible);
	CHECK(!vars.LoadFromString("unvollständig") && vars.Find("HK-Log"));
	CHECK(!vars.Find("hk-log"));

	CListPrograms programs;
	CHECK(programs.LoadFromString("17\tHK-Skript 1\tInfo\ttrue\t! ChurchTools%0A! Stand: 12.12.2026"));
	CHECK(programs.first().m_date == QDate(2026, 12, 12));
	CHECK(scriptMode(programs.first().m_strSkript) == "ChurchTools");
	CHECK(programs.first().m_strSkript == programs.first().m_strSkriptAlt);

	QMap<QString, QStringList> oldVars, oldPrograms;
	oldVars.insert("HK-Log", {"42", "HK-Log", "A\tB%0A\r\n", "Text", "20", "11", "true", "false"});
	oldPrograms.insert("HK-Skript 1", {"17", "HK-Skript 1", "Info", "true", "! ChurchTools\n! Stand: 12.12.2026"});
	QByteArray oldData, newData;
	QDataStream oldWriter(&oldData, QIODevice::WriteOnly), newWriter(&newData, QIODevice::WriteOnly);
	oldWriter.setVersion(QDataStream::Qt_6_0);
	newWriter.setVersion(QDataStream::Qt_6_0);
	oldWriter << oldVars << oldPrograms;
	newWriter << vars << programs;
	CHECK(newData == oldData);
	QDataStream reader(oldData);
	reader.setVersion(QDataStream::Qt_6_0);
	vars.clear();
	programs.clear();
	reader >> vars >> programs;
	CHECK(reader.status() == QDataStream::Ok && reader.atEnd());
	CHECK(vars.first().m_strContent == "A\tB%0A\r\n" && programs.first().m_id == 17);

	CListDevices devices;
	CHECK(devices.LoadFromString(
		"Gerät\tIP\tA\t17\tA.ACTUAL_TEMPERATURE\t5\nGerät\tIP\tA\t17\tA.SET_POINT_TEMPERATURE\t7\nTEMPVAR\tSensor\nSWITCHVAR\tLicht"));
	CHECK(devices.size() == 2 && devices.first().IsActualTemperature() && devices.last().IsSetPointTemperature());
	CHECK(devices.first().GetDataAsLine().endsWith("\tIP\tA\t17\tA.ACTUAL_TEMPERATURE"));
	CHECK(devices.first().CanRead() && !devices.first().CanWrite() && devices.last().CanWrite());
	CHECK(devices.temperatureVariables.contains("Sensor") && devices.switchVariables.contains("Licht"));

	SRaumDaten room;
	room.LoadFromString("Saal", "1;HS;SW;21.5/15;30**10;5;Sensor;A;B", 16);
	CHECK(room.m_dblFaktor == 1 && room.m_iVMininum == 10 && room.m_strAktor == "Sensor;A;B");
	CHECK(room.GetAsString(16) == "1;HS;SW;21.5/15;30**10;5;Sensor;A;B");
	room.m_dblTempG = 16;
	QString const inherited = room.GetAsString(16);
	CHECK(inherited == "1;HS;SW;21.5;30**10;5;Sensor;A;B");
	room.LoadFromString("Saal", inherited, 17);
	CHECK(room.m_dblTempG == 17 && room.m_dblTemp == 21.5);
	room.LoadFromString("Saal", "0;V;SW;20;0;30;Licht", 16);
	CHECK(room.m_strMode == "S" && room.m_dblTempG == 16 && room.m_iVMininum == 15);
}

// Kalender laden, manuell zuordnen und erneut laden. Dabei dürfen keine Raumwerte verloren gehen.
static void TestReadResources(QString const& directory, QString const& mode, QString const& prefix)
{
	InstallationOptions options;
	options.directory = directory;
	options.mode = mode;
	options.prefix = prefix;
	options.skipPrograms = true;
	auto vars = variableDefaults(options);
	auto const roomPrefix = prefix + "HKG-Raum-";
	auto const saal = roomPrefix + "GroßerSaal";
	auto const flur = roomPrefix + "Flur";
	auto const keller = roomPrefix + "Keller";
	auto const idList = prefix + "HK1-R-Liste";
	auto const groups = prefix + "HK2-HKG-Liste";
	vars[saal].InitNeuerRaum(saal, roomPrefix);
	vars[saal].m_id = 42;
	vars[saal].SetContent("1;H;IP;23;5;10;Thermostat");
	auto const existing = vars.value(saal);
	QMap<int, QString> const resources{{2, "Großer Saal"}, {10, "Flur"}, {11, "Keller"}};
	CHECK(ReadResources(resources, options, vars) == 2);
	CHECK(vars.value(saal) == existing);
	CHECK(vars.value(flur).m_bNew && vars.value(flur).m_strContent == "0;H;IP;20;0;30;Heizgruppe: Flur");
	CHECK(vars.value(idList).m_strContent == "2=GroßerSaal;10=Flur;11=Keller");
	CHECK(vars.value(groups).m_strContent == saal + ";" + flur + ";" + keller);
	CHECK(ReadResources(resources, options, vars) == 0);

	// Ein Seitenwechsel lädt die Vorgaben nach. Neue Räume müssen bis zum Speichern erhalten bleiben.
	UpdateSystemVariables(options, {}, vars);
	InstallationPlan plan;
	CHECK(buildInstallationPlan(options, {}, {}, vars, plan).isEmpty());
	CHECK(plan.script.contains("oSV.Name(" + regaString(flur) + ");"));
	vars[idList].SetContent("2=EigenerName;10;11=Keller");
	vars[groups].SetContent(saal + "+" + flur + ";;" + keller);
	CHECK(ReadResources({{2, "Umbenannt"}, {10, "Flur"}, {15, "Büro #1"}, {16, "Büro.1"}}, options, vars) == 1);
	auto const office = roomPrefix + "Büro1";
	CHECK(vars.value(idList).m_strContent == "2=EigenerName;10=Flur;15=Büro1;16=Büro1");
	CHECK(vars.value(groups).m_strContent == saal + "+" + flur + ";" + flur + ";" + office + ";" + office);
	CHECK(vars.contains(keller) && vars.value(saal) == existing);
	CHECK(!vars.contains(roomPrefix + "Umbenannt"));
}

// Alle fünf Varianten von Skript 1 mit den echten externen Dateien planen. Keine CCU ansprechen.
static void TestInstallation(QString const& directory, QString const& mode, QString const& prefix)
{
	InstallationOptions options;
	options.directory = directory;
	options.mode = mode;
	options.prefix = prefix;
	auto vars = variableDefaults(options);
	if (mode == "iCal" || mode == "Google")
		vars[prefix + "HK1-R-Liste"].SetContent("1=Saal");
	CHECK(vars.contains(prefix + "HK1-R-Liste"));
	CHECK(vars.contains(prefix + "HK1-CT-Token") == (mode == "ChurchTools"));
	CHECK(vars.contains(prefix + "HK1-CD-Token") == mode.startsWith("ChurchDesk"));
	auto const name = prefix + "HKG-Raum-Saal";
	vars[name].InitNeuerRaum(name, prefix + "HKG-Raum-");
	InstallationPlan fresh;
	auto const error = buildInstallationPlan(options, {}, {}, vars, fresh);
	if (!error.isEmpty())
		throw std::runtime_error(error.toStdString());
	CHECK(fresh.programs.size() == 6);
	auto const first = prefix + "HK-Skript 1";
	CHECK(scriptMode(fresh.programs.value(first).m_strSkript) == mode);
	CHECK(fresh.script.contains("oSV.ValueSubType(11);") && fresh.script.contains("oSV.AlSetBinaryCondition();"));
	CHECK(fresh.script.contains("oSV.ValueUnit(") && fresh.script.endsWith("dom.RTUpdate(0);\n"));

	auto programs = fresh.programs;
	int id = 100;
	for (auto& p : programs)
		p.m_id = id++;
	for (auto& v : vars)
		v.m_id = id++;
	InstallationPlan plan;
	CHECK(buildInstallationPlan(options, programs, vars, vars, plan).isEmpty());
	CHECK(plan.changes.isEmpty() && plan.script.isEmpty());
	CHECK(AnalyseLoadedData(options, vars, programs) == mode);

	// Einen alten Alarmnamen über die ursprüngliche ID umbenennen. Alarmzustand nicht überschreiben.
	auto const alarm = prefix + "HK-Alarm-Termineinlesen";
	auto const legacy = prefix + "HK1-Alarm-Termineinlesen";
	auto oldVars = vars;
	auto entry = oldVars.take(alarm);
	entry.m_strName = legacy;
	oldVars.insert(legacy, entry);
	auto migration = options;
	CHECK(AnalyseLoadedData(migration, oldVars, programs) == mode);
	CListSystemVariables migrated;
	UpdateSystemVariables(migration, oldVars, migrated);
	CHECK(migrated.value(alarm).m_id == entry.m_id && migrated.value(alarm).m_bModifiedName);
	CHECK(buildInstallationPlan(migration, programs, oldVars, migrated, plan).isEmpty());
	CHECK(plan.changes.size() == 1 && !plan.script.contains("oSV.State(") && !plan.script.contains("dom.DeleteObject"));

	auto desired = vars;
	desired[name].SetContent("0;H;IP;21;0;30;Heizgruppe: Saal");
	CHECK(buildInstallationPlan(options, programs, vars, desired, plan).isEmpty());
	CHECK(plan.changes.size() == 1 && plan.script.contains("string sRoomValue = oSV.State();"));
	CHECK(plan.script.contains("sRoomValue.StrValueByIndex(\";\",0)"));
	CHECK(!plan.script.contains("dom.DeleteObject"));

	// Ein Typwechsel erfordert den Austausch der Variablen. Der Inhalt bleibt erhalten.
	auto wrongType = vars;
	auto const temperature = prefix + "HK2-Grundtemperatur";
	wrongType[temperature].m_dataType = DataType::ivtString;
	CListSystemVariables corrected;
	UpdateSystemVariables(options, wrongType, corrected);
	CHECK(corrected.value(temperature).m_bNew &&
		  corrected.value(temperature).m_id == wrongType.value(temperature).m_id);
	CHECK(buildInstallationPlan(options, programs, wrongType, corrected, plan).isEmpty());
	CHECK(plan.script.contains(QString("string sIds = \"%1\";").arg(vars.value(temperature).m_id)));
	CHECK(plan.script.contains("dom.DeleteObject(sId);"));
	CHECK(plan.script.contains("oSV.ValueType(4);") && plan.variables.value(temperature).m_id == 0);
	auto mixed = corrected;
	mixed[name].SetContent("0;H;IP;22;0;30;Heizgruppe: Saal");
	CHECK(buildInstallationPlan(options, programs, wrongType, mixed, plan).isEmpty());
	CHECK(plan.script.indexOf("dom.DeleteObject") < plan.script.indexOf("dom.CreateObject"));
	CHECK(plan.script.indexOf("dom.CreateObject") < plan.script.indexOf("string sRoomValue"));

	// Beim Kalenderwechsel nur die bekannten Zugangsdaten entfernen.
	auto previous = vars;
	auto const custom = prefix + "HK1-CT-EigenesFeld";
	auto const obsolete = prefix + (mode == "iCal" ? "HK1-CT-Token" : "HK1-ICS-Url");
	for (auto const& key : {custom, obsolete})
		previous.insert(key,
						CDataSystemVariable({QString::number(id++), key, "Test", "", "20", "11", "false", "true"}));
	CHECK(buildInstallationPlan(options, programs, previous, vars, plan).isEmpty());
	CHECK(plan.changes.size() == 1 && plan.variables.contains(custom) && !plan.variables.contains(obsolete));

	// Programmänderungen ignorieren, auch wenn ein Programm neu angelegt werden müsste.
	options.skipPrograms = true;
	CHECK(buildInstallationPlan(options, {}, vars, vars, plan).isEmpty());
	CHECK(plan.programsSkipped && plan.script.isEmpty());
	options.skipPrograms = false;

	// Ein fremdes Feld mit ähnlichem Namen darf bei einem Wechsel der Kalenderquelle nicht verschwinden.
	CHECK(matchesCalendarMode("HK1-CT-EigenesFeld", "Google"));
	auto const idList = prefix + "HK1-R-Liste";
	auto const groupList = prefix + "HK2-HKG-Liste";
	auto const bad = prefix + "HKG-Raum-Sa al";
	auto const missing = prefix + "HKG-Raum-Flur";
	vars[idList].SetContent("10=Hinten;2=Vorne;3=Mitte");
	vars[groupList].SetContent(bad + ";" + missing + "+" + bad + ";");
	vars[bad].InitNeuerRaum(bad, prefix + "HKG-Raum-");
	vars[bad].m_id = id++;
	desired = vars;
	CHECK(!AnalyseRoomData(options, desired).isEmpty());
	CHECK(desired.contains(missing) && desired.value(name + "_1").m_id == vars.value(bad).m_id);
	CHECK(desired[idList].m_strContent == "2=Vorne;3=Mitte;10=Hinten");
	CHECK(desired[groupList].m_strContent == missing + "+" + name + "_1;;" + name + "_1");
	CHECK(AnalyseRoomData(options, desired).isEmpty());
	CHECK(buildInstallationPlan(options, programs, vars, desired, plan).isEmpty());
	CHECK(plan.script.contains(".Name(" + regaString(name + "_1") + ");"));
	CHECK(!plan.script.contains("dom.DeleteObject"));

	programs[first].SetScript("! unbekannt");
	CHECK(UpdatePrograms(options, programs).value(first).action == ProgramUpdate::Replace);
	programs[first].SetScript("! " + mode + "\n! Stand: 01.01.2099");
	QStringList newer;
	CHECK(UpdatePrograms(options, programs, &newer).value(first).action == ProgramUpdate::Ignore);
	CHECK(!newer.isEmpty());
	options.force = true;
	CHECK(UpdatePrograms(options, programs).value(first).action == ProgramUpdate::Update);
}

// Fehlende und ungültige Dateien müssen jeweils alphabetisch erscheinen.
static void TestScriptOrder()
{
	QTemporaryDir directory;
	CHECK(directory.isValid());
	auto const missing = readScriptPackage(directory.path()).error.section('\n', 3).split('\n');
	CHECK(missing.size() == 10);
	CHECK(missing.contains("HK-SystemProtokoll sichern.hsc"));
	auto expected = missing;
	expected.sort(Qt::CaseInsensitive);
	CHECK(missing == expected);
	for (auto const& name : missing)
	{
		QFile file(directory.filePath(name));
		CHECK(file.open(QIODevice::WriteOnly | QIODevice::NewOnly));
	}
	CHECK(readScriptPackage(directory.path()).error.section('\n', 3).split('\n') == expected);
}

// Der Test sendet keine Daten. Der erste Kanal antwortet unvollständig, der zweite ist eingeschaltet.
static QList<QByteArray> requests;

ScriptEngine::ScriptEngine(QUrl, QString, QString, QObject* parent) : QObject(parent)
{
}

void ScriptEngine::execute(QByteArray const& script, Completion complete)
{
	requests.append(script);
	complete(requests.size() == 1 ? QByteArray{} : QByteArray("true\n"), {});
}

// Den Raumdialog über den Dialogbutton aufrufen und die echten Bedienelemente prüfen.
static void TestRoomDialog(QString const& directory)
{
	struct Dialog : InstallationDialog
	{
		using InstallationDialog::openInstallation;
		using InstallationDialog::navigation;
		using InstallationDialog::options;
		using InstallationDialog::m_lstDevices;
		using InstallationDialog::connection;
	};
	Dialog dialog;
	ScriptEngine engine({}, {}, {}, nullptr);
	dialog.connection = &engine;
	dialog.options.directory = directory;
	dialog.options.mode = "ChurchTools";
	auto vars = variableDefaults(dialog.options);
	vars["HK1-R-Liste"].SetContent("1=Saal;2=Zentral;3=Archiv;Büro");
	vars["HK2-HKG-Liste"].SetContent("HKG-Raum-Saal");
	auto& room = vars["HKG-Raum-Saal"];
	room.InitNeuerRaum("HKG-Raum-Saal", "HKG-Raum-");
	room.SetContent("0;S;SW;20;0;30;Licht;Pumpe");
	dialog.openInstallation(vars, {}, true);
	CHECK(dialog.navigation.item(4)->flags().testFlag(Qt::ItemIsEnabled));
	// Die Anzeige nach Namen (ersatzweise ID) sortieren, die gespeicherte Zuordnung bleibt bei ID 1.
	QTableWidget* calendar = nullptr;
	for (auto* candidate : dialog.findChildren<QTableWidget*>())
		if (candidate->columnCount() == 3 && candidate->horizontalHeaderItem(0)->text() == "Id")
			calendar = candidate;
	CHECK(calendar && calendar->rowCount() == 4);
	CHECK(calendar->item(0, 0)->text() == "3");
	CHECK(calendar->item(1, 0)->text() == "Büro" && calendar->item(1, 1)->text().isEmpty());
	CHECK(calendar->item(2, 0)->text() == "1" && calendar->item(2, 2)->text() == "Saal");
	CHECK(calendar->item(3, 0)->text() == "2");
	dialog.navigation.setCurrentRow(4);
	QTableWidget* table = nullptr;
	for (auto* candidate : dialog.findChildren<QTableWidget*>())
		if (candidate->columnCount() == 9)
			table = candidate;
	CHECK(table && table->rowCount() == 1);
	CHECK(table->item(0, 4)->text() == dialog.locale().toString(1.0, 'f', 2));
	CHECK(table->item(0, 2)->text() == dialog.locale().toString(20.0, 'f', 1));
	table->setCurrentCell(0, 0);
	bool ranges = false;
	QString result;
	QTimer::singleShot(0, &dialog, [&]
	{
		auto* editor = qobject_cast<QDialog*>(QApplication::activeModalWidget());
		if (!editor)
			return;
		int temperatures = 0, times = 0, factors = 0, minima = 0;
		for (auto* spin : editor->findChildren<QDoubleSpinBox*>())
		{
			if (spin->minimum() == 0 && spin->maximum() == 30 && spin->singleStep() == 1 && spin->decimals() == 1)
				++temperatures;
			if (spin->minimum() == 0.25 && spin->maximum() == 5 && spin->singleStep() == 0.1 && spin->decimals() == 2)
				++factors;
		}
		for (auto* spin : editor->findChildren<QSpinBox*>())
		{
			if (spin->minimum() == -960 && spin->maximum() == 960 && spin->singleStep() == 5)
				++times;
			if (spin->minimum() == 0 && spin->maximum() == 120 && spin->singleStep() == 5)
				++minima;
		}
		ranges = temperatures == 2 && times == 2 && factors == 1 && minima == 1;
		int const width = editor->findChild<QSpinBox*>()->width();
		for (auto* spin : editor->findChildren<QAbstractSpinBox*>())
			ranges &= spin->buttonSymbols() == QAbstractSpinBox::UpDownArrows &&
					  spin->width() == width && spin->width() >= spin->sizeHint().width();
		for (auto* combo : editor->findChildren<QComboBox*>())
			ranges &= combo->width() == editor->findChild<QComboBox*>()->width() && combo->width() > width;
		for (auto* button : editor->findChildren<QPushButton*>())
			if (button->text() == "Test")
			{
				QTimer::singleShot(0, editor, [&result]
				{
					if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
					{
						result = box->text();
						box->accept();
					}
				});
				button->click();
				break;
			}
		editor->reject();
	});
	table->cellDoubleClicked(0, 0);
	CHECK(ranges && requests.size() == 2);
	CHECK(requests.first().contains("Licht") && requests.last().contains("Pumpe"));
	CHECK(result.contains("Unvollständige Testantwort") && result.contains("Schaltzustand: Ein"));

	// Bei HS eine manuelle Fehleingabe ablehnen und beide Temperaturen mit gültiger Quelle speichern.
	dialog.m_lstDevices.temperatureVariables << "Saaltemperatur";
	dialog.m_lstDevices.switchVariables << "Freigabe";
	bool rejectedSource = false, modesCorrect = false, reopened = false;
	double defaultBase = 0;
	QTimer::singleShot(0, &dialog, [&]
	{
		auto* editor = qobject_cast<QDialog*>(QApplication::activeModalWidget());
		if (!editor)
			return;
		auto* form = qobject_cast<QFormLayout*>(editor->layout());
		auto* mode = qobject_cast<QComboBox*>(form->itemAt(1, QFormLayout::FieldRole)->widget());
		auto* target = qobject_cast<QDoubleSpinBox*>(form->itemAt(2, QFormLayout::FieldRole)->widget());
		auto* base = qobject_cast<QDoubleSpinBox*>(form->itemAt(3, QFormLayout::FieldRole)->widget());
		defaultBase = base->value();
		modesCorrect = mode->currentData() == "S" && !target->isEnabled() && !base->isEnabled();
		mode->setCurrentIndex(mode->findData("H"));
		modesCorrect = modesCorrect && target->isEnabled() && base->isEnabled();
		mode->setCurrentIndex(mode->findData("HS"));
		modesCorrect = modesCorrect && target->isEnabled() && base->isEnabled();
		target->setValue(21.5);
		base->setValue(14.5);
		for (auto* combo : editor->findChildren<QComboBox*>())
		{
			if (combo->findText("Saaltemperatur") < 0)
				continue;
			combo->setEditText("Freigabe");
			QTimer::singleShot(0, editor, [&rejectedSource]
			{
				if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
				{
					rejectedSource = box->text().contains("Freigabe") && box->text().contains("Typ Zahl");
					box->accept();
				}
			});
			editor->accept();
			if (!editor->isVisible())
				return;
			combo->setEditText(" Saaltemperatur ");
			editor->accept();
			return;
		}
		editor->reject();
	});
	table->cellDoubleClicked(0, 0);
	CHECK(rejectedSource && modesCorrect);
	CHECK(table->item(0, 3)->text() == dialog.locale().toString(14.5, 'f', 1));
	CHECK(table->item(0, 1)->text() == "HS" && table->item(0, 7)->text() == "Saaltemperatur;Licht;Pumpe");
	QTimer::singleShot(0, &dialog, [&]
	{
		auto* editor = qobject_cast<QDialog*>(QApplication::activeModalWidget());
		if (!editor)
			return;
		auto* form = qobject_cast<QFormLayout*>(editor->layout());
		auto* target = qobject_cast<QDoubleSpinBox*>(form->itemAt(2, QFormLayout::FieldRole)->widget());
		auto* base = qobject_cast<QDoubleSpinBox*>(form->itemAt(3, QFormLayout::FieldRole)->widget());
		reopened = target->isEnabled() && target->value() == 21.5 && base->isEnabled() && base->value() == 14.5;
		base->setValue(defaultBase);
		editor->accept();
	});
	table->cellDoubleClicked(0, 0);
	CHECK(reopened);
	CHECK(table->item(0, 3)->text() == dialog.locale().toString(defaultBase, 'f', 1));
}

// Direkt von „Verbinden“ aus alle Änderungen prüfen und die Übertragung ablehnen.
static void TestReview(QString const& directory)
{
	struct Dialog : InstallationDialog
	{
		using InstallationDialog::navigation;
		using InstallationDialog::openInstallation;
		using InstallationDialog::options;
		using InstallationDialog::review;
	};
	Dialog dialog;
	dialog.options.directory = directory;
	dialog.options.mode = "ChurchTools";
	auto const defaults = variableDefaults(dialog.options);
	CListSystemVariables vars;
	for (auto const* key : {"HK1-CT-Gemeindename", "HK1-CT-Token"})
		vars.insert(key, defaults.value(key));
	dialog.openInstallation(vars, {}, true);
	QString title, summary, details;
	QTimer::singleShot(0, &dialog, [&]
	{
		if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
		{
			title = message->windowTitle();
			summary = message->informativeText();
			details = message->detailedText();
			message->reject();
		}
	});
	CHECK(!dialog.review());
	CHECK(dialog.navigation.currentRow() == 0 && title == "Änderungen bestätigen");
	CHECK(summary.contains("weitere Änderungen") && !summary.contains("Neuer Inhalt"));
	CHECK(details.contains("Programm anlegen: HK-Skript 1\nProgramm"));
	CHECK(details.contains("Variable anlegen: HK2-Grundtemperatur\n    Neuer Inhalt: " +
						   defaults.value("HK2-Grundtemperatur").m_strContent));
	CHECK(details.contains("Neuer Inhalt: (leer)"));
	CHECK(!details.contains("dom.") && !details.contains("oSV."));
}

// Ohne Eintrag mittig öffnen, danach die zuletzt gewählte Größe und Position übernehmen.
static void TestWindowGeometry()
{
	InstallationDialog first;
	first.restoreWindowGeometry({});
	auto const area = first.screen()->availableGeometry();
	CHECK((first.frameGeometry().center() - area.center()).manhattanLength() <= 2);
	auto const minimum = first.minimumSize();
	first.resize(1, 1);
	CHECK(first.size() == minimum);
	if (area.width() > minimum.width() + 160 && area.height() > minimum.height() + 160)
	{
		first.resize(minimum + QSize(60, 40));
		first.move(area.topLeft() + QPoint(40, 50));
		InstallationDialog next;
		next.restoreWindowGeometry(first.saveGeometry());
		CHECK(next.size() == first.size());
		CHECK((next.pos() - first.pos()).manhattanLength() <= 2);
	}
	first.setWindowState(Qt::WindowMaximized);
	InstallationDialog maximized;
	maximized.restoreWindowGeometry(first.saveGeometry());
	CHECK(maximized.isMaximized());
}

// Den echten Dialog einschließlich der Spinbuttons ohne Verbindung zur CCU prüfen.
static void TestSettings(QString const& directory)
{
	struct Dialog : InstallationDialog
	{
		using InstallationDialog::openInstallation;
		using InstallationDialog::navigation;
		using InstallationDialog::options;
	};
	Dialog dialog;
	dialog.options.directory = directory;
	dialog.restoreWindowGeometry({});
	QTimer::singleShot(0, &dialog, []
	{
		if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
			message->accept();
	});
	dialog.openInstallation({}, {}, true);
	for (int i = 1; i < dialog.navigation.count(); ++i)
		CHECK(!dialog.navigation.item(i)->flags().testFlag(Qt::ItemIsEnabled));
	dialog.options.mode = "ChurchTools";
	auto vars = variableDefaults(dialog.options);
	dialog.openInstallation(vars, {}, true);
	CHECK(dialog.navigation.item(2)->flags().testFlag(Qt::ItemIsEnabled));
	dialog.navigation.setCurrentRow(2);
	dialog.resize(dialog.minimumSize());
	// Auch bei der kleinsten erlaubten Größe müssen alle Gruppen vollständig hineinpassen.
	CHECK(!dialog.grab().isNull());
	auto* scroll = dialog.findChild<QScrollArea*>();
	CHECK(scroll);
	auto const available = dialog.screen()->availableGeometry().marginsRemoved(dialog.windowHandle()->frameMargins());
	if (dialog.width() < available.width() && dialog.height() < available.height())
	{
		CHECK(scroll->viewport()->width() >= scroll->widget()->sizeHint().width());
		CHECK(scroll->viewport()->height() >= scroll->widget()->sizeHint().height());
	}
#ifdef Q_OS_WIN
	// Auch bei sichtbarer Überschrift kann der Rahmen fehlen. Die linke Kante aller Gruppen prüfen.
	auto const groups = dialog.findChildren<QGroupBox*>();
	CHECK(groups.size() == 5);
	for (auto* group : groups)
	{
		auto const image = group->grab().toImage();
		int const y = image.height() / 2;
		CHECK(image.pixelColor(0, y) != image.pixelColor(qRound(4 * image.devicePixelRatio()), y));
	}
#endif
	int const width = dialog.findChild<QSpinBox*>("HK2-Kurve-0")->width();
	CHECK(!dialog.navigation.item(3)->flags().testFlag(Qt::ItemIsEnabled));
	CHECK(!dialog.navigation.item(4)->flags().testFlag(Qt::ItemIsEnabled));
	auto check = [&](QString name, double low, double high, double step, int decimals)
	{
		auto* spin = dialog.findChild<QDoubleSpinBox*>(name);
		CHECK(spin && spin->minimum() == low && spin->maximum() == high);
		CHECK(spin->decimals() == decimals && spin->singleStep() == step);
		CHECK(spin->buttonSymbols() == QAbstractSpinBox::UpDownArrows);
		CHECK(spin->width() == width && width >= spin->sizeHint().width());
		spin->setValue(low);
		spin->stepDown();
		CHECK(spin->value() == low);
		spin->stepUp();
		CHECK(qFuzzyCompare(spin->value(), low + step));
		spin->setValue(high);
		spin->stepUp();
		CHECK(spin->value() == high);
	};
	check("HK2-Grundtemperatur", 0, 30, 0.1, 1);
	auto* base = dialog.findChild<QDoubleSpinBox*>("HK2-Grundtemperatur");
	auto* input = base->findChild<QLineEdit*>();
	CHECK(input);
	input->selectAll();
	input->insert("19,5");
	base->interpretText();
	CHECK(base->value() == 19.5);
	check("HK2-A.Temp.Grenze", 0, 30, 0.1, 1);
	check("HK1-Vorlaufzeit", 0, 1380, 30, 0);
	check("HK2-Kurvenanpassung", 0.3, 1, 0.1, 1);
	for (int i = 0; i < 8; ++i)
	{
		auto* spin = dialog.findChild<QSpinBox*>("HK2-Kurve-" + QString::number(i));
		CHECK(spin && spin->minimum() == 0 && spin->maximum() == 1440 && spin->singleStep() == 1);
		CHECK(spin->buttonSymbols() == QAbstractSpinBox::UpDownArrows);
		CHECK(spin->width() == width && width >= spin->sizeHint().width());
	}
	CHECK(CheckSettings(vars, {}).isEmpty());
	for (auto const& key : {"HK2-Grundtemperatur", "HK2-A.Temp.Grenze"})
	{
		auto changed = vars;
		changed[key].SetContent("30.1");
		CHECK(!CheckSettings(changed, {}).isEmpty());
		changed[key].SetContent("-0.1");
		CHECK(!CheckSettings(changed, {}).isEmpty());
	}
	for (auto bad : {"1;2;3;4;5;6;7;8", "8;7;6;5;4;3;2;2", "1441;7;6;5;4;3;2;0",
					 "8;7;6;5;4;3;2;-1", "8;7;6;5;4;3;2", "8;7;6;5;4;3;2;a"})
	{
		auto changed = vars;
		changed["HK2-Kurve"].SetContent(bad);
		InstallationPlan plan;
		CHECK(!buildInstallationPlan(dialog.options, {}, {}, changed, plan).isEmpty() && plan.script.isEmpty());
	}
	vars["HK2-Kurve"].SetContent("1440;7;6;5;4;3;2;0");
	for (auto bad : {"1381", "30.5", "-1"})
	{
		vars["HK1-Vorlaufzeit"].SetContent(bad);
		CHECK(!CheckSettings(vars, {}).isEmpty());
	}
	vars["HK1-Vorlaufzeit"].SetContent("31");
	vars["HK2-Kurvenanpassung"].SetContent("0,3");
	CHECK(CheckSettings(vars, {}).isEmpty());
	CHECK(vars["HK2-Kurvenanpassung"].m_strContent == "0.300000");
	for (auto bad : {"0.2", "0.35", "1.1"})
	{
		vars["HK2-Kurvenanpassung"].SetContent(bad);
		CHECK(!CheckSettings(vars, {}).isEmpty());
	}
}

// Manuelle Ressourcen, Mehrdeutigkeiten und Updates ohne passende lokale Datei prüfen.
static void TestComparison(QString const& directory)
{
	InstallationOptions options;
	options.directory = directory;
	options.mode = "Google";
	options.prefix = "A-";
	auto vars = variableDefaults(options);
	auto const ids = "A-HK1-R-Liste";
	auto const groups = "A-HK2-HKG-Liste";
	for (auto bad : {"", "A;;B", "A;A", "=Raum", "A=", "A=B=C", "A=Ra um", "A+B"})
		CHECK(!ApplyResources(bad, options, vars).isEmpty() && vars[ids].m_strContent.isEmpty());
	vars[ids].SetContent("10=Hinten;2");
	vars[groups].SetContent("A-HKG-Raum-Saal;A-HKG-Raum-Flur");
	CHECK(ApplyResources("2;10=Hinten", options, vars).isEmpty());
	CHECK(vars.contains("A-HKG-Raum-Saal") && vars.contains("A-HKG-Raum-Flur"));
	CHECK(vars[ids].m_strContent == "10=Hinten;2");
	CHECK(ApplyResources("10=Neu;3", options, vars).isEmpty());
	CHECK(vars[ids].m_strContent == "3;10=Neu" && vars[groups].m_strContent == ";A-HKG-Raum-Saal");
	CHECK(vars.contains("A-HKG-Raum-Flur"));
	CHECK(GetGrundTemperatur({}, "A-") == 16);
	CHECK(CalendarConflicts(vars, "A-", "Google").isEmpty());
	CHECK(CalendarConflicts(vars, "A-", "ChurchTools").size() == 2);
	CListPrograms programs;
	CHECK(!programs.LoadFromString("1\tX\tP\ttrue\tA\n2\tX\tP\ttrue\tB"));
	CHECK(!vars.LoadFromString("1\tX\tA\tB\t20\t11\t0\t1\n2\tX\tA\tB\t20\t11\t0\t1"));
	CHECK(programs.LoadFromString("1\tA-Tool-Extern\tP\ttrue\t! Stand: 01.01.2099"));
	QStringList newer;
	CHECK(UpdatePrograms(options, programs, &newer).value("A-HK-Skript 1").action == ProgramUpdate::Ignore);
	CHECK(newer.size() == 1);
	options.force = true;
	CHECK(UpdatePrograms(options, programs).value("A-HK-Skript 1").action == ProgramUpdate::Install);
	options.force = false;
	options.prefix = "B-";
	UpdatePrograms(options, programs, &newer);
	CHECK(newer.isEmpty());
}

// Referenz aus CHeizkalenderInstallationApp::UpdateCCU (Work, 9f923c2).
// Bewusst den gesamten Text samt Leerzeichen, Tabulatoren und Trennzeilen vergleichen.
static void TestUpdateCCU(QString const& directory)
{
	InstallationOptions options;
	options.directory = directory;
	options.prefix = "A-";
	options.mode = "ChurchTools";
	options.skipPrograms = true;
	auto vars = variableDefaults(options);
	int id = 100;
	for (auto& v : vars)
	{
		v.m_id = id++;
		v.m_bNew = false;
	}
	QString const temperature = "A-HK2-Grundtemperatur";
	QString const factor = "A-HK2-Kurvenanpassung";
	QString const oldSource = "A-HK1-ICS-Url";
	QString const log = "A-HK1-Log";
	vars[temperature].m_id = 71;
	vars[factor].m_id = 31;
	vars[log].m_bVisible = true;
	auto desired = vars;
	desired[temperature].m_strDescription = "Test";
	desired[factor].SetContent("0,7");
	vars[temperature].m_dataType = DataType::ivtString;
	vars[oldSource] = CDataSystemVariable({"98", oldSource, "", "", "20", "11", "false", "true"});
	InstallationPlan plan;
	CHECK(buildInstallationPlan(options, {}, vars, desired, plan).isEmpty());
	QString const expected =
		"\n"
		"string sIds = \"98\\t71\";\n"
		"object oSV;\n"
		"string sId;\n"
		"foreach(sId,sIds) {\n"
		"\toSV = dom.GetObject (ID_SYSTEM_VARIABLES).Get(sId);\n"
		"\tif (oSV) {\n"
		"\t\tdom.DeleteObject(sId);\n"
		"\t}\n"
		"}\n"
		"\n"
		"object oSV = dom.CreateObject(OT_VARDP); \n"
		"dom.GetObject(ID_SYSTEM_VARIABLES).Add(oSV.ID()); \n"
		"oSV.Name(\"A-HK2-Grundtemperatur\"); \n"
		"oSV.ValueType(4); \n"
		"oSV.ValueSubType(0);\n"
		"oSV.DPInfo(\"Test\"); \n"
		"oSV.Visible(true); \n"
		"oSV.DPArchive(true);\n"
		"oSV.Internal(false);\n"
		"oSV.ValueUnit(\"°C\");\n"
		"oSV.ValueMin(-5);\n"
		"oSV.ValueMax(30);\n"
		"oSV.State(16.0);\n"
		"\n"
		"object oSV = dom.GetObject (ID_SYSTEM_VARIABLES).Get(31);\n"
		"oSV.State(0.700000);\n"
		"\n"
		"\n"
		"!//##########################################################\n"
		"\t\n"
		"object oSV = dom.GetObject (ID_SYSTEM_VARIABLES).Get(\"A-HK1-Log\");\n"
		"if (oSV) {\n"
		"  oSV.Visible(false);\n"
		"}\n"
		"!//--------------------\n"
		"\n"
		"!//##########################################################\n"
		"\n"
		"dom.RTUpdate(0);\n";
	CHECK(plan.script == expected);
	CHECK(!plan.variables.value(log).m_bVisible && !plan.variables.contains(oldSource));

	// Der alte Filter übersprang istGeneric. Beide Untertypen müssen denselben State-Aufruf liefern.
	vars = variableDefaults(options);
	vars[temperature].m_id = 25;
	for (auto subtype : {DataSubType::istGeneric, DataSubType::istInteger})
	{
		vars[temperature].m_dataSubType = subtype;
		desired = vars;
		desired[temperature].SetContent("19.5");
		CHECK(buildInstallationPlan(options, {}, vars, desired, plan).isEmpty());
		CHECK(plan.script.startsWith("\nobject oSV = dom.GetObject (ID_SYSTEM_VARIABLES).Get(25);\n"
									"oSV.State(19.500000);\n\n"));
		CHECK(!plan.script.contains("dom.DeleteObject"));
	}
	vars[temperature].m_id = 0;
	desired = vars;
	desired[temperature].SetContent("18");
	CHECK(buildInstallationPlan(options, {}, vars, desired, plan).isEmpty());
	CHECK(plan.script.contains("Get(\"A-HK2-Grundtemperatur\");\noSV.State(18.000000);"));
	CHECK(plan.details().contains("Variable aktualisieren: A-HK2-Grundtemperatur\n    Neuer Inhalt: 18.000000"));

	// Renamen und Ändern gehören in denselben Block. Den Status erst auf der CCU lesen.
	QString const oldRoom = "A-HKG-Raum-Alt", newRoom = "A-HKG-Raum-Neu";
	vars[oldRoom].InitNeuerRaum(oldRoom, "A-HKG-Raum-");
	vars[oldRoom].m_id = 12;
	desired = vars;
	auto room = desired.take(oldRoom);
	room.m_strName = newRoom;
	room.SetContent("0;H;IP;21;0;30;Saal");
	desired.insert(newRoom, room);
	options.roomChanges.insert(oldRoom, newRoom);
	CHECK(buildInstallationPlan(options, {}, vars, desired, plan).isEmpty());
	CHECK(plan.details().contains("Raum umbenennen: A-HKG-Raum-Alt → A-HKG-Raum-Neu\n    Neuer Inhalt: 0;H;IP;21;0;30;Saal"));
	CHECK(plan.script.startsWith("\nobject oSV = dom.GetObject (ID_SYSTEM_VARIABLES).Get(12);\n"
								 "oSV.Name(\"A-HKG-Raum-Neu\");\n"
								 "string sRoomValue = oSV.State();\n"
								 "oSV.State(sRoomValue.StrValueByIndex(\";\",0) # \";H;IP;21;0;30;Saal\");\n\n"));
}

#ifdef Q_OS_LINUX
// Nur in der isolierten Test-Sitzung mit eigenem Schlüsselbund ausführen.
static void TestLinuxProfiles()
{
	QTemporaryDir directory;
	CHECK(directory.isValid());
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
	ConnectionProfile first{"ccu.invalid", "Test", "A-", true, 44381, {}};
	auto second = first;
	second.prefix = "B-";
	CHECK(first.setPassword("Test-A") && second.setPassword("Test-B"));
	CHECK(!first.protectedPassword.contains("Test-A"));
	CHECK(saveProfiles({second, first}));
	auto const saved = loadProfiles();
	CHECK(saved.size() == 2 && saved[0].sameConnection(second) && saved[1].sameConnection(first));
	CHECK(saved[0].password() == "Test-B" && saved[1].password() == "Test-A");
	CHECK(saveProfiles({}));
	CHECK(first.password().isEmpty() && second.password().isEmpty());
}
#endif

int main(int argc, char** argv)
{
	QApplication app(argc, argv);
	try
	{
#ifdef Q_OS_WIN
		CHECK(QApplication::setStyle("Fusion"));
		CHECK(!QPixmap(":/installer/logo.png").isNull());
#if defined(QT_NO_IMAGEFORMAT_PNG) && QT_FEATURE_imageformat_png == 1
		// Beim Ziehen der Spaltengrenze erzeugt Qt aus diesen Bildern eine Windows-Cursormaske.
		for (auto const* name : {"splithcursor", "splitvcursor"})
			for (int size : {32, 48, 64})
			{
				QPixmap const cursor(QString(":/qt-project.org/windows/cursors/images/%1_%2.png").arg(name).arg(size));
				CHECK(!cursor.isNull() && !cursor.mask().isNull());
			}
#endif
		// Die Umwandlung in native Windows-Mauszeiger ohne sichtbares Testfenster auslösen.
		{
			QWindow window;
			window.create();
			window.setCursor(Qt::SplitHCursor);
			window.setCursor(Qt::SplitVCursor);
		}
#endif
		TestData();
		TestUpdateCCU(app.arguments().value(1));
		TestWindowGeometry();
#ifdef Q_OS_LINUX
		if (qEnvironmentVariableIntValue("HK_TEST_KEYCHAIN") == 1)
			TestLinuxProfiles();
#endif
		TestSettings(app.arguments().value(1));
		TestReview(app.arguments().value(1));
		TestRoomDialog(app.arguments().value(1));
		TestComparison(app.arguments().value(1));
		TestScriptOrder();
		CHECK(matchesProgram("Tool-X", "A-") && matchesProgram("A-Tool-X", "A-") && !matchesProgram("B-HK-X", "A-"));
		for (QString const& mode : QStringList{"ChurchTools", "ChurchDeskAPI", "ChurchDeskiCal", "Google", "iCal"})
			for (QString const& prefix : QStringList{"", "A-"})
			{
				TestInstallation(app.arguments().value(1), mode, prefix);
				if (mode.startsWith("Church"))
					TestReadResources(app.arguments().value(1), mode, prefix);
			}
	}
	catch (std::exception const& error)
	{
		fprintf(stderr, "%s\n", error.what());
		return 1;
	}
	return 0;
}
