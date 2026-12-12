// SPDX-License-Identifier: GPL-3.0-or-later
#include "InstallationDialog.h"

namespace {
struct Room {
    QString state, mode, type, actors;
    double temperature, base, factor;
    int start, end, minimum;

    Room(const QString &value, double defaultBase)
    {
        const auto parts=value.split(';');
        state=parts.value(0);
        mode=parts.value(1);
        if (mode=="V") mode="S";
        type=parts.value(2);
        actors=value.section(';',6);
        const auto temperatures=parts.value(3).split('/');
        const auto times=parts.value(4).split('*');
        temperature=temperatures.value(0).toDouble();
        base=temperatures.value(1).isEmpty() ? defaultBase : temperatures[1].toDouble();
        start=times.value(0).toInt();
        factor=times.value(1).isEmpty() ? 1.0 : times[1].toDouble();
        minimum=times.value(2).isEmpty() ? 15 : times[2].toInt();
        end=parts.value(5).toInt();
    }

    QString encode(double defaultBase) const
    {
        QString temperatures=QString::number(temperature);
        if (base!=defaultBase) temperatures+="/"+QString::number(base);
        QString times=QString::number(start);
        if (factor!=1 || minimum!=15) times+="*";
        if (factor!=1) times+=QString::number(factor);
        if (minimum!=15) times+="*"+QString::number(minimum);
        return QStringList{state,mode,type,temperatures,times,QString::number(end),actors}.join(';');
    }
};

const QMap<QString,QString> targets{
    {"IP","SET_POINT_TEMPERATURE"},{"RT","SET_TEMPERATURE"},
    {"IT","SET_TEMPERATURE"},{"TC","SETPOINT"}
};

QStringList channels(const QString &text)
{
    QStringList result;
    for (const auto &part : text.split(';'))
        if (!part.trimmed().isEmpty()) result << part.trimmed();
    return result;
}

class RoomDialog : public QDialog {
public:
    RoomDialog(const QString &initialName, const Room &room, ScriptEngine *engine, QWidget *parent)
        : QDialog(parent), connection(engine)
    {
        setWindowTitle("Raum: "+initialName);
        auto *form=new QFormLayout(this);
        name.setMaxLength(64);
        name.setText(initialName);
        form->addRow("Name des Raumes",&name);
        mode.addItem("Heizen","H");
        mode.addItem("Schalten","S");
        mode.addItem("Heizen + Schalten","HS");
        mode.setCurrentIndex(mode.findData(room.mode));
        form->addRow("Modus",&mode);
        for (auto *spin : {&temperature,&base}) {
            spin->setRange(0,30);
            spin->setDecimals(1);
            spin->setSingleStep(0.1);
            spin->setSuffix(" °C");
        }
        temperature.setValue(room.temperature);
        base.setValue(room.base);
        form->addRow("Wohlfühltemperatur",&temperature);
        form->addRow("Abweichende Grundtemperatur",&base);
        for (auto *spin : {&start,&end,&minimum}) {
            spin->setRange(-960,960);
            spin->setSingleStep(5);
            spin->setSuffix(" min");
        }
        start.setValue(room.start);
        end.setValue(room.end);
        minimum.setRange(0,120);
        minimum.setValue(room.minimum);
        factor.setRange(0.25,5.0);
        factor.setDecimals(2);
        factor.setSingleStep(0.1);
        factor.setValue(room.factor);
        form->addRow("Vorzeitiger Heiz-/Schaltbeginn",&start);
        form->addRow("Vorzeitiges Heiz-/Schaltende",&end);
        form->addRow("Faktor Heizkurve",&factor);
        form->addRow("Minimale Vorheizzeit",&minimum);
        for (auto *combo : {&heater,&switches}) {
            combo->setEditable(true);
            combo->setInsertPolicy(QComboBox::NoInsert);
            combo->setMinimumWidth(310);
            combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        }
        form->addRow(&sourceLabel,&heater);
        form->addRow("Schaltobjekte / Variablen",&switches);
        type.addItem("IP – Homematic IP","IP");
        for (QString code : {"RT","TC","IT"}) type.addItem(code+" – Klassik-Thermostate",code);
        type.addItem("SW – Sonstige","SW");
        form->addRow("Gerätetyp",&type);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        auto *test=buttons->addButton("Test",QDialogButtonBox::ActionRole);
        test->setEnabled(connection!=nullptr);
        if (!connection) test->setToolTip("Für den Test ist eine CCU-Verbindung erforderlich.");
        connect(test,&QPushButton::clicked,this,&RoomDialog::testActors);
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        form->addRow(buttons);
        connect(&heater,&QComboBox::currentTextChanged,this,&RoomDialog::detectType);
        connect(&mode,&QComboBox::currentIndexChanged,this,&RoomDialog::updateMode);
        if (room.mode=="H") heater.setEditText(room.actors);
        if (room.mode=="S") switches.setEditText(room.actors);
        if (room.mode=="HS") {
            heater.setEditText(room.actors.section(';',0,0));
            switches.setEditText(room.actors.section(';',1));
        }
        type.setCurrentIndex(type.findData(room.type));
        connect(buttons,&QDialogButtonBox::accepted,this,[this] {
            if (validateActors()) accept();
        });
    }

    void loadChoices(const QTableWidget &devices, QStringList sensors, QStringList outputs)
    {
        for (int i=0;i<devices.rowCount();++i) {
            const QString channel=devices.item(i,2)->text();
            const int kind=devices.item(i,3)->text().toInt();
            const QString dp=devices.item(i,4)->text().section('.',-1);
            if (kind==17 || kind==22) {
                if (dp=="ACTUAL_TEMPERATURE" || dp=="TEMPERATURE") sensors << channel;
                if (dp=="SET_POINT_TEMPERATURE") heaters[channel]="IP";
                if (dp=="SET_TEMPERATURE") heaters[channel]="RT";
                if (dp=="SETPOINT") heaters[channel]="TC";
            } else if (dp=="STATE" && (devices.item(i,5)->text().toInt() & 2)) {
                outputs << channel;
            }
        }
        sensors.removeDuplicates();
        sensors.sort();
        sources=sensors;
        outputs.removeDuplicates();
        outputs.sort();
        fill(switches,outputs);
        const auto originalType=type.currentIndex();
        updateMode();
        if (originalType>=0) type.setCurrentIndex(originalType);
    }

    void accept() override
    {
        const auto text=name.text().trimmed();
        if (text.isEmpty() || (text!=originalName && text.contains(QRegularExpression(R"([\s;+='".#:\\])")))) {
            QMessageBox::warning(this,"Raum","Bitte einen Namen ohne Leerzeichen und Trennzeichen eingeben.");
            return;
        }
        if (reserved.contains(text)) {
            QMessageBox::warning(this,"Raum","Dieser Raumname ist bereits vergeben.");
            return;
        }
        if (mode.currentIndex()<0 || type.currentIndex()<0) {
            QMessageBox::warning(this,"Raum","Bitte Modus und Gerätetyp wählen.");
            return;
        }
        QDialog::accept();
    }

    Room edited(Room room) const
    {
        room.mode=mode.currentData().toString();
        room.type=type.currentData().toString();
        room.temperature=temperature.value();
        room.base=base.value();
        room.start=start.value();
        room.end=end.value();
        room.minimum=minimum.value();
        room.factor=factor.value();
        room.actors=room.mode=="S" ? switches.currentText() : heater.currentText();
        if (room.mode=="HS" && !switches.currentText().isEmpty()) room.actors+=";"+switches.currentText();
        return room;
    }

    QLineEdit name;
    QString originalName;
    QSet<QString> reserved;

private:
    static void fill(QComboBox &combo,const QStringList &names)
    {
        QSignalBlocker blocker(&combo);
        auto current=combo.currentText();
        combo.clear();
        combo.addItems(names);
        combo.setCurrentIndex(combo.findText(current));
        combo.setEditText(current);
    }

    void detectType()
    {
        if (mode.currentData()!="H") return;
        auto code=heaters.value(heater.currentText());
        if (!code.isEmpty()) type.setCurrentIndex(type.findData(code));
    }

    void updateMode()
    {
        const bool heating=mode.currentData()=="H";
        const bool combined=mode.currentData()=="HS";
        heater.setEnabled(heating || combined);
        switches.setEnabled(!heating);
        temperature.setEnabled(heating || combined);
        factor.setEnabled(heating || combined);
        base.setEnabled(heating);
        type.setEnabled(heating);
        sourceLabel.setText(combined ? "Temperaturquelle" : "Thermostat-Aktor / Kanal");
        fill(heater,combined ? sources : heaters.keys());
        if (!heating) type.setCurrentIndex(type.findData("SW"));
        else {
            if (type.currentData()=="SW") type.setCurrentIndex(0);
            detectType();
        }
    }

    bool validateActors()
    {
        if (mode.currentData()!="HS") return true;
        const QString source=heater.currentText().trimmed();
        if (source.contains(';') || (!source.isEmpty() && channels(switches.currentText()).contains(source))) {
            QMessageBox::warning(this,"Raum","Die Temperaturquelle muss ein einzelner Kanal oder eine Variable sein und darf nicht zugleich als Schaltobjekt dienen.");
            return false;
        }
        return true;
    }

    void testActors();
    ScriptEngine *connection;
    QComboBox mode, type, heater, switches;
    QLabel sourceLabel;
    QDoubleSpinBox temperature, base, factor;
    QSpinBox start, end, minimum;
    QMap<QString,QString> heaters;
    QStringList sources;
};

void RoomDialog::testActors()
{
    if (!connection || !validateActors()) return;
    const auto selectedMode=mode.currentData().toString();
    const auto heat=heater.isEnabled() ? channels(heater.currentText()) : QStringList{};
    const auto outputs=switches.isEnabled() ? channels(switches.currentText()) : QStringList{};
    if (heat.isEmpty() && outputs.isEmpty()) {
        QMessageBox::information(this,"Test","Bitte einen Kanal oder eine Variable auswählen.");
        return;
    }
    QString query;
    auto appendTests=[&](const QStringList &names,const QString &resource) {
        QFile file(resource);
        if (!file.open(QIODevice::ReadOnly)) return false;
        auto code=QString::fromUtf8(file.readAll()).replace("\r\n","\n");
        code.replace("%MODE%",selectedMode);
        code.replace("%TARGET%",selectedMode=="H" ? targets.value(type.currentData().toString()) : QString());
        for (const auto &channel : names)
            query+=QString(code).replace("%CHANNEL%",regaString(channel))+"\n";
        return true;
    };
    if (!appendTests(heat,":/TestHeating.hsc") || !appendTests(outputs,":/TestSwitch.hsc")) {
        QMessageBox::warning(this,"Test","Testskript konnte nicht geladen werden.");
        return;
    }
    if (query!=QString::fromLatin1(query.toLatin1())) {
        QMessageBox::warning(this,"Test","Ein Kanalname enthält Zeichen außerhalb des CCU-Zeichensatzes.");
        return;
    }
    setEnabled(false);
    connection->execute(query.toLatin1(),[dialog=QPointer<RoomDialog>(this),heat,outputs,selectedMode](QByteArray data,QString error) {
        if (!dialog) return;
        dialog->setEnabled(true);
        auto lines=QString::fromLatin1(data).split('\n');
        if (lines.last().isEmpty()) lines.removeLast();
        if (!error.isEmpty() || lines.size()!=heat.size()*2+outputs.size()) {
            QMessageBox::warning(dialog,"Test",error.isEmpty() ? "Unvollständige Testantwort der CCU." : error);
            return;
        }
        QStringList results;
        int line=0;
        for (const auto &channel : heat) {
            const auto target=lines.at(line++);
            const auto actual=lines.at(line++);
            QString message=channel;
            if (selectedMode=="H") message+="\nZieltemperatur: "+target;
            else if (!target.isEmpty()) message+="\n"+target;
            if (!actual.isEmpty()) message+="\nIsttemperatur: "+actual;
            results << message;
        }
        for (const auto &channel : outputs) {
            auto state=lines.at(line++);
            if (state=="true" || state=="1") state="Ein";
            else if (state=="false" || state=="0") state="Aus";
            results << channel+"\nSchaltzustand: "+state;
        }
        QMessageBox message(QMessageBox::Information,"Raum testen",{},QMessageBox::Ok,dialog);
        message.setTextFormat(Qt::PlainText);
        message.setText(results.join("\n\n").replace("Fehler#","Fehler"));
        message.exec();
    });
}
} // namespace

void InstallationDialog::appendRoom(const QStringList &variable,const QString &info)
{
    const Room room(variable[2],desired.value(options.prefix+"HK2-Grundtemperatur").value(2).toDouble());
    const QString name=variable[1].mid((options.prefix+"HKG-Raum-").size());
    const QStringList values{name,room.mode,locale().toString(room.temperature,'f',1),
        locale().toString(room.base,'f',1),locale().toString(room.factor,'f',2),
        QString::number(room.start),QString::number(room.end),room.actors,info};
    const int row=roomList.rowCount();
    roomList.insertRow(row);
    for (int col=0;col<values.size();++col) {
        auto *item=new QTableWidgetItem(values[col]);
        if (col>=2 && col<=6) item->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
        item->setToolTip(values[col]);
        roomList.setItem(row,col,item);
    }
}

void InstallationDialog::changeRoomReferences(const QString &oldKey,const QString &newKey)
{
    const auto original=options.roomChanges.key(oldKey,oldKey);
    if (variables.contains(original)) {
        if (original==newKey) options.roomChanges.remove(original);
        else options.roomChanges[original]=newKey;
    }
    auto &list=desired[options.prefix+"HK2-HKG-Liste"][2];
    auto groups=list.split(';');
    for (auto &group : groups) {
        auto keys=group.split('+');
        if (newKey.isEmpty()) keys.removeAll(oldKey);
        else for (auto &key : keys) if (key==oldKey) key=newKey;
        group=keys.join('+');
    }
    list=groups.join(';');
    desired.remove(oldKey);
}

void InstallationDialog::removeRoom()
{
    const int row=roomList.currentRow();
    if (row<0) return;
    const QString name=roomList.item(row,0)->text();
    if (QMessageBox::question(this,"Raum löschen","Raum „"+name+"“ und seine Zuordnungen entfernen?",
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
    changeRoomReferences(options.prefix+"HKG-Raum-"+name,{});
    refreshTables();
}

void InstallationDialog::editRoom(int row)
{
    const QString prefix=options.prefix+"HKG-Raum-";
    const bool create=row<0;
    QString initialName=create ? "NeuerRaum" : roomList.item(row,0)->text();
    if (create) {
        for (int n=1;desired.contains(prefix+initialName) || variables.contains(prefix+initialName);++n)
            initialName="NeuerRaum_"+QString::number(n);
    }
    const auto key=prefix+initialName;
    auto variable=desired.value(key);
    if (create) variable={"0",key,"0;H;IP;20;0;30;Heizgruppe: "+initialName,
                         "Raumbeschreibung für HK-Skript 2+3","20","11","true","true"};
    const double defaultBase=desired.value(options.prefix+"HK2-Grundtemperatur").value(2).toDouble();
    const Room room(variable.value(2),defaultBase);
    RoomDialog dialog(initialName,room,connection,this);
    dialog.originalName=initialName;
    const auto originalKey=options.roomChanges.key(key,key);
    QStringList sensors=temperatureVariables;
    QStringList outputs=switchVariables;
    const auto defaults=variableDefaults(options);
    for (const auto &v : std::as_const(desired)) {
        if (v[1].startsWith(prefix) && v[1]!=key) dialog.reserved.insert(v[1].mid(prefix.size()));
        if (v[4]=="4" && v[5]=="0") sensors << v[1];
        if (v[4]=="2" && v[5]=="2" && !defaults.contains(v[1])) outputs << v[1];
    }
    for (auto it=options.roomChanges.cbegin();it!=options.roomChanges.cend();++it)
        if (it.key()!=originalKey) dialog.reserved.insert(it.key().mid(prefix.size()));
    outputs.removeIf([&](const QString &name){return defaults.contains(name);});
    dialog.loadChoices(devices,sensors,outputs);
    if (dialog.exec()!=QDialog::Accepted) return;
    const auto name=dialog.name.text().trimmed();
    const auto newKey=prefix+name;
    auto changed=dialog.edited(room);
    if (create && changed.actors=="Heizgruppe: "+initialName) changed.actors="Heizgruppe: "+name;
    if (!create && newKey!=key) changeRoomReferences(key,newKey);
    variable[1]=newKey;
    const QString encoded=changed.encode(defaultBase);
    if (create || encoded!=room.encode(defaultBase)) variable[2]=encoded;
    desired.insert(newKey,variable);
    refreshTables();
    for (int i=0;i<roomList.rowCount();++i)
        if (roomList.item(i,0)->text()==name) roomList.selectRow(i);
}
