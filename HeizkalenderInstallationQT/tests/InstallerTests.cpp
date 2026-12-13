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
	CHECK(plan.script.contains(QString("dom.DeleteObject(%1)").arg(vars.value(temperature).m_id)));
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
		using InstallationDialog::connection;
	};
	Dialog dialog;
	ScriptEngine engine({}, {}, {}, nullptr);
	dialog.connection = &engine;
	dialog.options.directory = directory;
	dialog.options.mode = "ChurchTools";
	auto vars = variableDefaults(dialog.options);
	vars["HK1-R-Liste"].SetContent("1=Saal");
	vars["HK2-HKG-Liste"].SetContent("HKG-Raum-Saal");
	auto& room = vars["HKG-Raum-Saal"];
	room.InitNeuerRaum("HKG-Raum-Saal", "HKG-Raum-");
	room.SetContent("0;S;SW;20;0;30;Licht;Pumpe");
	dialog.openInstallation(vars, {}, true);
	CHECK(dialog.navigation.item(4)->flags().testFlag(Qt::ItemIsEnabled));
	dialog.navigation.setCurrentRow(4);
	QTableWidget* table = nullptr;
	for (auto* candidate : dialog.findChildren<QTableWidget*>())
		if (candidate->columnCount() == 9)
			table = candidate;
	CHECK(table && table->rowCount() == 1);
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
	CHECK(!dialog.navigation.item(3)->flags().testFlag(Qt::ItemIsEnabled));
	CHECK(!dialog.navigation.item(4)->flags().testFlag(Qt::ItemIsEnabled));
	auto check = [&](QString name, double low, double high, double step, int decimals)
	{
		auto* spin = dialog.findChild<QDoubleSpinBox*>(name);
		CHECK(spin && spin->minimum() == low && spin->maximum() == high);
		CHECK(spin->decimals() == decimals && spin->singleStep() == step);
		CHECK(spin->buttonSymbols() == QAbstractSpinBox::UpDownArrows);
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

int main(int argc, char** argv)
{
	QApplication app(argc, argv);
	try
	{
		TestData();
		TestSettings(app.arguments().value(1));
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
