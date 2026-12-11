// SPDX-License-Identifier: GPL-3.0-or-later
#include "InstallationDialog.h"

static void columns(QTableWidget &table, QStringList titles, QList<int> widths)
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

static void appendRow(QTableWidget &table, const QStringList &values)
{
    int row = table.rowCount();
    table.insertRow(row);
    for (int i = 0; i < table.columnCount(); ++i)
        table.setItem(row, i, new QTableWidgetItem(values.value(i)));
}

static QString scriptMode(const QString &script)
{
    QString title = script.trimmed().section('\n', 0, 0).toLower();
    if (title.contains("churchdesk")) {
        if (title.contains("ical")) return "ChurchDeskiCal";
        if (title.contains("api")) return "ChurchDeskAPI";
        return {};
    }
    if (title.contains("churchtools")) return "ChurchTools";
    if (title.contains("google")) return "Google";
    if (title.contains("ical")) return "iCal";
    return {};
}

static QString installedMode(const QString &script, const Snapshot &variables, const QString &prefix)
{
    const QString mode=scriptMode(script);
    if (!mode.isEmpty()) return mode;
    auto has=[&](const QString &name){return variables.contains(prefix+name);};
    QStringList candidates;
    if (has("HK1-CT-Gemeindename") && has("HK1-CT-Token")) candidates << "ChurchTools";
    if (has("HK1-GK-API-Key") && has("HK1-GK-Kalender-ID")) candidates << "Google";
    if (has("HK1-ICS-Url")) candidates << "iCal";
    if (has("HK1-CD-OrganisationsId") && has("HK1-CD-Token")) return {};
    return candidates.size()==1 ? candidates.first() : QString();
}

InstallationDialog::InstallationDialog()
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(&tabs);
    layout->addWidget(&status);
    layout->addWidget(&apply);
    auto page = [this](const QString &title) {
        auto *widget = new QWidget;
        tabs.addTab(widget, title);
        return new QVBoxLayout(widget);
    };
    connectionLayout = page("Verbinden");
    connectionLayout->addWidget(&calendarForm);
    credentials = new QFormLayout(&calendarForm);
    credentials->addRow(&modeStatus);
    mode.addItems({"ChurchTools","ChurchDeskAPI","ChurchDeskiCal","Google","iCal"});
    mode.setPlaceholderText("Bitte Kalendermodus auswählen");
    credentials->addRow("Kalendermodus (Skript 1)", &mode);
    auto field = [this](QFormLayout *form, QString name, QString label) {
        auto *edit = new QLineEdit;
        fields.insert(name, edit);
        form->addRow(label, edit);
        connect(edit, &QLineEdit::textEdited, this, [this,name](const QString &text) {
            auto it = desired.find(options.prefix + name);
            if (it != desired.end()) it.value()[2] = text;
            if (name.startsWith("HK1-")) { ++resourceRequest; resources.clear(); }
        });
    };
    field(credentials,"HK1-CT-Gemeindename","ChurchTools-Gemeindename");
    field(credentials,"HK1-CT-Token","ChurchTools-Token");
    field(credentials,"HK1-CD-OrganisationsId","ChurchDesk-Organisations-ID");
    field(credentials,"HK1-CD-Token","ChurchDesk-Token");
    field(credentials,"HK1-GK-API-Key","Google-API-Key");
    field(credentials,"HK1-GK-Kalender-ID","Google-Kalender-ID");
    field(credentials,"HK1-ICS-Url","iCal-URL");
    field(credentials,"HK1-R-Liste","Kalenderressourcen / Raumliste");
    credentials->addRow(&allTypes);
    credentials->addRow(&fetch);
    connect(&fetch,&QPushButton::clicked,this,&InstallationDialog::readResources);
    connectionLayout->addStretch();
    auto *programPage = page("Programme");
    columns(programList,{"Programmname","ID","Aktiv","Beschreibung","Skript"},{290,72,65,240,260});
    programPage->addWidget(&programList);
    auto *programForm = new QFormLayout;
    programPage->addLayout(programForm);
    auto *paths = new QHBoxLayout;
    paths->addWidget(&path);
    auto *browse = new QPushButton("Ordner wählen …");
    paths->addWidget(browse);
    programForm->addRow("Skriptverzeichnis",paths);
    connect(browse,&QPushButton::clicked,this,[this] {
        auto dir = QFileDialog::getExistingDirectory(this,"Skriptverzeichnis",path.text());
        if (!dir.isEmpty()) path.setText(dir);
    });
    programForm->addRow(&force, &skip);
    auto *settingsPage = page("Einstellungen");
    auto *settings = new QFormLayout;
    settingsPage->addLayout(settings);
    auto flag = [this,settings](QString name, QString label) {
        auto *box = new QCheckBox(label);
        flags.insert(name, box);
        settings->addRow(box);
        connect(box,&QCheckBox::clicked,this,[this,name](bool on) {
            desired[options.prefix+name][2] = on ? "true" : "false";
        });
    };
    flag("HK-Logging","Allgemeine Protokollierung");
    for (int i = 1; i <= 3; ++i)
        flag(QString("HK%1-Logging").arg(i),QString("Protokollierung für Skript %1").arg(i));
    flag("HK-LoggingHeizkurvenkontrolle","Protokollierung der Heizkurvenkontrolle");
    field(settings,"HK1-Vorlaufzeit","Zeithorizont der Terminabfrage (min)");
    flag("HK2-Hand-Grundtemp","Räume um 01:00 Uhr auf Grundtemperatur zurückstellen");
    flag("HK2-Hand-Temp","Manuelle Temperatur am Terminende beibehalten");
    field(settings,"HK2-Grundtemperatur","Grundtemperatur (°C)");
    field(settings,"HK2-A.Temp.Grenze","Außentemperaturgrenze (°C)");
    field(settings,"HK2-Kurvenanpassung","Kurvenanpassung");
    auto *points = new QHBoxLayout;
    for (QString temp : {"−10","−5","0","8","10","12","15","17,5"}) {
        auto *column = new QVBoxLayout;
        points->addLayout(column);
        column->addWidget(new QLabel(temp+" °C"));
        auto *edit = new QLineEdit;
        curve.append(edit);
        column->addWidget(edit);
        connect(edit,&QLineEdit::textEdited,this,[this] {
            QStringList values;
            for (auto *point : curve) values << point->text();
            desired[options.prefix+"HK2-Kurve"][2] = values.join(';');
        });
    }
    settings->addRow("Heizkurve (Vorlauf in min)",points);
    settingsPage->addStretch();
    auto *assignmentPage = page("Kalenderzuordnung");
    columns(assignments,{"Kalenderressource","Zugeordnete Räume"},{360,430});
    assignmentPage->addWidget(&assignments);
    auto *assign = new QPushButton("Zuordnung ändern …");
    assignmentPage->addWidget(assign);
    connect(assign,&QPushButton::clicked,this,&InstallationDialog::assignRooms);
    auto *roomPage = page("Räume");
    columns(roomList,{"Raumvariable","Wert","Beschreibung"},{300,350,240});
    roomPage->addWidget(&roomList);
    auto *add = new QPushButton("Raum anlegen …");
    roomPage->addWidget(add);
    connect(add,&QPushButton::clicked,this,&InstallationDialog::addRoom);
    columns(entries,{"Systemvariable","Wert","Beschreibung"},{320,230,380});
    page("Systemvariablen")->addWidget(&entries);
    for (auto *table : {&entries,&roomList}) {
        table->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
        connect(table,&QTableWidget::cellChanged,this,[this,table](int row,int column) {
            if (column == 1) desired[table->item(row,0)->text()][2] = table->item(row,1)->text();
        });
    }
    columns(devices,{"Gerätename","Typ","Kanal","Kanaltyp","Datenpunkt","Operationen"},{230,150,230,85,285,100});
    page("Geräte")->addWidget(&devices);
    connect(&mode,&QComboBox::currentIndexChanged,this,[this] {
        ++resourceRequest;
        resources.clear();
        reload();
    });
    connect(&tabs,&QTabWidget::currentChanged,this,[this] {
        if (calendarForm.isEnabled()) reload();
    });
    closeInstallation();
}

void InstallationDialog::closeInstallation()
{
    ++resourceRequest;
    resources.clear();
    variables.clear();
    programs.clear();
    desired.clear();
    calendarForm.setEnabled(false);
    calendarForm.hide();
    tabs.setCurrentIndex(0);
    for (int i = 1; i < tabs.count(); ++i) tabs.setTabEnabled(i,false);
    apply.setEnabled(false);
    for (auto *table : {&devices,&programList,&roomList,&entries,&assignments}) table->setRowCount(0);
}

void InstallationDialog::openInstallation(Snapshot vars, Snapshot progs, bool simulate)
{
    variables = std::move(vars);
    programs = std::move(progs);
    simulation = simulate;
    desired.clear();
    const QString key = options.prefix+"HK-Skript 1";
    const QString detected = installedMode(programs.value(key).value(4),variables,options.prefix);
    if (!detected.isEmpty()) modeStatus.setText("Erkannter Kalendermodus: " + detected);
    else if (!programs.contains(key) && variables.isEmpty()) modeStatus.setText("Neue Installation");
    else modeStatus.setText("Kalendermodus nicht eindeutig. Bitte Modus auswählen.");
    QSignalBlocker blocker(&mode);
    mode.setCurrentIndex(mode.findText(detected));
    path.setText(options.directory);
    force.setChecked(options.force);
    skip.setChecked(options.skipPrograms);
    calendarForm.show();
    calendarForm.setEnabled(true);
    for (int i = 1; i < tabs.count(); ++i) tabs.setTabEnabled(i,true);
    reload();
}

void InstallationDialog::reload()
{
    options.mode = mode.currentText();
    Snapshot next = variableDefaults(options);
    for (auto it = variables.cbegin(); it != variables.cend(); ++it)
        if (it.key().startsWith(options.prefix+"HK")) next[it.key()] = it.value();
    for (auto it = desired.cbegin(); it != desired.cend(); ++it)
        if (next.contains(it.key()) || it.key().startsWith(options.prefix+"HKG-Raum-")) next[it.key()] = it.value();
    desired = next;
    for (auto it = fields.cbegin(); it != fields.cend(); ++it) {
        auto value = desired.value(options.prefix+it.key()).value(2);
        it.value()->setText(value);
        if (credentials->indexOf(it.value()) >= 0) {
            const QString family = it.key().section('-',1,1);
            const bool visible = (family=="CT" && options.mode=="ChurchTools")
                || (family=="CD" && options.mode.startsWith("ChurchDesk"))
                || (family=="GK" && options.mode=="Google") || (family=="ICS" && options.mode=="iCal")
                || (family=="R" && !options.mode.isEmpty());
            credentials->setRowVisible(it.value(),visible);
        }
    }
    for (auto it = flags.cbegin(); it != flags.cend(); ++it) {
        auto value = desired.value(options.prefix+it.key()).value(2);
        it.value()->setChecked(value=="true" || value=="1");
    }
    const auto values = desired.value(options.prefix+"HK2-Kurve").value(2).split(';');
    for (int i=0;i<curve.size();++i) curve[i]->setText(values.value(i));
    credentials->setRowVisible(&allTypes,options.mode=="ChurchTools");
    credentials->setRowVisible(&fetch,options.mode.startsWith("Church"));
    apply.setEnabled(!options.mode.isEmpty());
    refreshTables();
}

void InstallationDialog::refreshTables()
{
    programList.setRowCount(0);
    for (const auto &p : std::as_const(programs))
        appendRow(programList,{p.value(1),p.value(0),p.value(3),p.value(2),p.value(4)});
    QSignalBlocker blockEntries(&entries), blockRooms(&roomList);
    entries.setRowCount(0);
    roomList.setRowCount(0);
    const Snapshot editable = variableDefaults(options);
    for (const auto &v : std::as_const(desired)) {
        const bool room = v.value(1).startsWith(options.prefix+"HKG-Raum-");
        auto appendVariable = [&](QTableWidget &table) {
            appendRow(table,{v.value(1),v.value(2),v.value(3)});
            int row = table.rowCount()-1;
            for (int col=0;col<3;++col)
                if (col!=1 || v.value(5)=="6" || (!room && !editable.contains(v.value(1))))
                    table.item(row,col)->setFlags(table.item(row,col)->flags() & ~Qt::ItemIsEditable);
        };
        appendVariable(entries);
        if (room) appendVariable(roomList);
    }
    assignments.setRowCount(0);
    auto ids = desired.value(options.prefix+"HK1-R-Liste").value(2).split(';');
    auto rooms = desired.value(options.prefix+"HK2-HKG-Liste").value(2).split(';');
    for (int i=0;i<ids.size();++i)
        if (!ids[i].isEmpty()) appendRow(assignments,{ids[i],rooms.value(i)});
    QSet<QString> assigned;
    for (const auto &id : ids) assigned.insert(id.section('=',0,0));
    for (const auto &resource : resources)
        if (!assigned.contains(resource.section(" — ",0,0))) appendRow(assignments,{resource,{}});
}

void InstallationDialog::readResources()
{
    bool ct = options.mode=="ChurchTools";
    auto org = fields.value(ct ? "HK1-CT-Gemeindename" : "HK1-CD-OrganisationsId")->text();
    auto token = fields.value(ct ? "HK1-CT-Token" : "HK1-CD-Token")->text();
    if (org.isEmpty() || token.isEmpty()) {
        status.setText("Bitte Organisation und Token angeben.");
        return;
    }
    const int request = ++resourceRequest;
    auto done = [this,request](QMap<int,QString> result,QString error) {
        if (request!=resourceRequest) return;
        resources.clear();
        for (auto it=result.cbegin();it!=result.cend();++it)
            resources << QString("%1 — %2").arg(it.key()).arg(it.value());
        refreshTables();
        status.setText(error.isEmpty() ? QString("%1 Ressourcen geladen. Siehe Kalenderzuordnung.").arg(resources.size()) : error);
    };
    if (ct) calendar.readChurchTools(org,token,allTypes.isChecked(),done);
    else calendar.readChurchDesk(org,token,done);
}
void InstallationDialog::addRoom()
{
    bool ok;
    const auto name = QInputDialog::getText(this,"Raum anlegen","Raumname",QLineEdit::Normal,{},&ok).trimmed();
    if (!ok || name.isEmpty()) return;
    if (name.contains(QRegularExpression("[;=+\\r\\n\\t]"))) {
        QMessageBox::warning(this,"Raumname","Der Name enthält ein Trennzeichen.");
        return;
    }
    const auto key = options.prefix+"HKG-Raum-"+name;
    if (desired.contains(key) || variables.contains(key)) {
        QMessageBox::warning(this,"Raumname","Dieser Raum existiert bereits.");
        return;
    }
    desired[key] = {"0",key,"0;H;IP;20;0;30;Heizgruppe: "+name,"Raumbeschreibung für HK-Skript 2+3","20","11","true","true"};
    reload();
}

void InstallationDialog::assignRooms()
{
    const auto calendarKey = options.prefix+"HK1-R-Liste", roomKey = options.prefix+"HK2-HKG-Liste";
    if (!desired.contains(calendarKey) || !desired.contains(roomKey)) return;
    QDialog dialog(this);
    dialog.setWindowTitle("Kalenderzuordnung");
    auto *form = new QFormLayout(&dialog);
    auto ids = desired[calendarKey][2].split(';');
    auto assigned = desired[roomKey][2].split(';');
    for (const auto &resource : resources) {
        const auto id = resource.section(" — ",0,0);
        if (std::none_of(ids.begin(),ids.end(),[&](const QString &s){return s.section('=',0,0)==id;}))
            ids << id + "=" + resource.section(" — ",1);
    }
    QPlainTextEdit editor;
    QStringList rows;
    for (int i=0;i<ids.size();++i)
        if (!ids[i].isEmpty()) rows << ids[i] + "\t" + assigned.value(i);
    editor.setPlainText(rows.join('\n'));
    form->addRow("Je Zeile: Kalender-ID=Name, Tabulator, Raumvariablen mit + verbunden", &editor);
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    form->addRow(&buttons);
    connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    dialog.resize(780,450);
    if (dialog.exec()!=QDialog::Accepted) return;
    ids.clear(); assigned.clear();
    for (const auto &line : editor.toPlainText().split('\n',Qt::SkipEmptyParts)) {
        const auto cells = line.split('\t');
        if (cells.size()>2 || cells.first().isEmpty() || line.contains(';')) {
            QMessageBox::warning(this,"Zuordnung","Ungültige Kalenderzuordnung: "+line);
            return;
        }
        for (const auto &room : cells.value(1).split('+',Qt::SkipEmptyParts))
            if (!room.startsWith(options.prefix+"HKG-Raum-") || !desired.contains(room)) {
                QMessageBox::warning(this,"Zuordnung","Unbekannter Raum: "+room);
                return;
            }
        ids << cells[0]; assigned << cells.value(1);
    }
    desired[calendarKey][2] = ids.join(';');
    desired[roomKey][2] = assigned.join(';');
    reload();
}

bool InstallationDialog::review()
{
    options.directory = path.text();
    options.skipPrograms = skip.isChecked();
    options.force = force.isChecked();
    const auto installed = programs.value(options.prefix+"HK-Skript 1");
    if (options.skipPrograms && !options.force && !installed.isEmpty()
        && installedMode(installed.value(4),variables,options.prefix) != options.mode) {
        QMessageBox::warning(this,"Installationsplan","Für den Moduswechsel bitte das Programmupdate aktivieren.");
        return false;
    }
    auto error = buildInstallationPlan(options,programs,variables,desired,plan);
    if (!error.isEmpty()) { QMessageBox::warning(this,"Installationsplan",error); return false; }
    if (plan.changes.isEmpty()) { QMessageBox::information(this,"Installationsplan","Keine Änderungen."); return false; }
    QMessageBox confirm(QMessageBox::Question,"Änderungen prüfen",plan.changes.join("\n"),QMessageBox::Ok|QMessageBox::Cancel,this);
    confirm.setInformativeText(simulation ? "Simulation lokal speichern?" : "Diese Änderungen auf der verbundenen CCU ausführen?");
    confirm.setDefaultButton(QMessageBox::Cancel);
    confirm.setDetailedText(plan.script);
    return confirm.exec() == QMessageBox::Ok;
}



