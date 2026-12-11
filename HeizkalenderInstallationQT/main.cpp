// SPDX-License-Identifier: GPL-3.0-or-later
#include "ScriptEngine.h"
#include "InstallationDialog.h"
#include "ConnectionProfiles.h"

class InstallationWindow : public InstallationDialog {
public:
    InstallationWindow()
    {
        setWindowTitle("HeizkalenderInstallationQT");
        auto *form = new QFormLayout;
        connectionLayout->insertLayout(0,form);
        prefix.setPlaceholderText("Leer für die Standardinstallation");
        host.setEditable(true);
        host.setInsertPolicy(QComboBox::NoInsert);
        host.setCompleter(nullptr);
        form->addRow("CCU-Host", &host);
        form->addRow("CloudMatic (HTTPS)", &secure);
        port.setRange(1,65535);
        port.setValue(8181);
        form->addRow("Port",&port);
        form->addRow("Benutzer",&user);
        password.setEchoMode(QLineEdit::Password);
        form->addRow("Passwort",&password);
        form->addRow("Präfix für Variablen und Programme", &prefix);
        form->addRow(&load,&simulate);
        options.directory = QCoreApplication::applicationDirPath();
        for (const auto &arg : QCoreApplication::arguments()) {
            if (arg.startsWith("-scripts:",Qt::CaseInsensitive) || arg.startsWith("-scripte:",Qt::CaseInsensitive))
                options.directory = arg.section(':',1);
            if (arg=="-force" || arg=="-updateerzwingen") options.force=true;
            if (arg=="-noupdate" || arg=="-keinupdate") options.skipPrograms=true;
        }
        for (auto *edit : {&prefix,&user,&password})
            connect(edit,&QLineEdit::textChanged,this,[this]{ reset(); });
        connect(&host,&QComboBox::currentTextChanged,this,[this]{ reset(); });
        connect(host.lineEdit(),&QLineEdit::textEdited,&password,&QLineEdit::clear);
        connect(&host,&QComboBox::activated,this,[this](int index){ selectProfile(index); });
        connect(&port,&QSpinBox::valueChanged,this,[this]{ reset(); });
        connect(&secure,&QCheckBox::toggled,this,[this](bool on){reset(); port.setValue(on ? 44381 : 8181);});
        connect(&simulate,&QPushButton::clicked,this,[this]{ beginSimulation(); });
        connect(&load,&QPushButton::clicked,this,[this]{ beginConnection(); });
        connect(&apply,&QPushButton::clicked,this,[this]{ if (review()) save(); });
        profiles=loadProfiles();
        populateHosts();
        if (!profiles.isEmpty()) selectProfile(0);
    }
private:
    void populateHosts()
    {
        QSignalBlocker blocker(&host);
        host.clear();
        for (const auto &p : profiles) {
            QString label=QString("%1://%2:%3").arg(p.secure ? "https" : "http", p.host).arg(p.port);
            if (!p.user.isEmpty()) label+=" · "+p.user;
            if (!p.prefix.isEmpty()) label+=" · "+p.prefix;
            host.addItem(label);
        }
        if (!profiles.isEmpty()) host.setEditText(profiles.first().host);
    }
    void selectProfile(int index)
    {
        if (index<0 || index>=profiles.size()) return;
        const auto &p=profiles.at(index);
        host.setEditText(p.host);
        secure.setChecked(p.secure);
        port.setValue(p.port);
        user.setText(p.user);
        password.setText(p.password());
        prefix.setText(p.prefix);
        reset();
    }
    void rememberConnection()
    {
        ConnectionProfile p{host.currentText().trimmed(),user.text(),prefix.text(),secure.isChecked(),port.value(),{}};
        const bool passwordSaved=p.setPassword(password.text());
        profiles.removeIf([&](const ConnectionProfile &other){return p.sameConnection(other);});
        profiles.prepend(p);
        if (profiles.size()>10) profiles.removeLast();
        populateHosts();
        if (!saveProfiles(profiles)) status.setText(status.text()+" · Verbindungsprofil konnte nicht gespeichert werden.");
        else if (!passwordSaved) status.setText(status.text()+" · Bitte das Passwort beim nächsten Start erneut eingeben.");
    }
    void reset()
    {
        if (connection) connection->deleteLater();
        connection = nullptr;
        localVars.clear();
        localPrograms.clear();
        closeInstallation();
        options.prefix=prefix.text();
        status.clear();
    }
    bool matches(const QString &name, bool program) const
    {
        return !name.isEmpty() && name.startsWith(program ? options.prefix : options.prefix+"HK");
    }
    Snapshot scoped(const Snapshot &source,bool program) const
    {
        Snapshot result;
        for (auto it=source.cbegin();it!=source.cend();++it)
            if (matches(it.key(),program)) result.insert(it.key(),it.value());
        return result;
    }
    void beginSimulation()
    {
        reset();
        QSettings settings(QSettings::defaultFormat(),QSettings::UserScope,"xMRi-Software","HeizkalenderInstallationQT");
        const auto stored = settings.value("Simulation/Snapshot").toByteArray();
        if (!stored.isEmpty()) {
            QDataStream reader(stored);
            reader.setVersion(QDataStream::Qt_6_0);
            reader >> localVars >> localPrograms;
            if (reader.status()!=QDataStream::Ok) {
                status.setText("Simulationsdaten können nicht gelesen werden.");
                return;
            }
        }
        openInstallation(scoped(localVars,false),scoped(localPrograms,true),true);
        status.setText("Simulation geöffnet");
    }
    void beginConnection()
    {
        reset();
        QUrl url;
        url.setScheme(secure.isChecked() ? "https" : "http");
        url.setHost(host.currentText().trimmed());
        url.setPort(port.value());
        url.setPath("/rega.exe");
        if (!url.isValid() || url.host().isEmpty()) {
            status.setText("Bitte einen gültigen CCU-Host eingeben.");
            return;
        }
        if (QString::fromLatin1(options.prefix.toLatin1())!=options.prefix) {
            status.setText("Das Präfix enthält Zeichen außerhalb des CCU-Zeichensatzes.");
            return;
        }
        setEnabled(false);
        connection = new ScriptEngine(url,user.text(),password.text(),this);
        readPage(0);
    }
    void readPage(int index)
    {
        const QStringList files = {":/SysVars.rega",":/Programs.rega",":/Devices.rega"};
        QFile file(files.at(index));
        if (!file.open(QIODevice::ReadOnly)) { failed(file.errorString()); return; }
        auto query = file.readAll();
        if (index<2) {
            auto filter = options.prefix.toLatin1();
            filter.replace("\\","\\\\").replace("\"","\\\"").replace("\r","\\r").replace("\n","\\n");
            query.replace("string vrp=\"\";", "string vrp=\"" + filter + "\";");
        }
        status.setText(QStringList{"Systemvariablen","Programme","Geräte"}.at(index)+" werden gelesen …");
        connection->execute(query,[this,index](QByteArray data,QString error) {
            if (!error.isEmpty()) { failed(error); return; }
            for (const auto &line : data.split('\n')) {
                if (line.isEmpty()) continue;
                auto values = line.split('\t');
                if (values.size() < (index==0 ? 8 : index==1 ? 5 : 6) || (index<2 && values[0].toInt()<=0)) {
                    failed("Unvollständiger Datensatz beim Einlesen der CCU.");
                    return;
                }
                if (index<2 && !matches(QString::fromLatin1(values.value(1)),index==1)) continue;
                if (index<2) {
                    auto decode=[](QByteArray &field) {
                        field.replace("%0D","\r").replace("%0A","\n").replace("%09","\t").replace("%25","%");
                    };
                    decode(values[2]);
                    decode(values[index==0 ? 3 : 4]);
                }
                QStringList row;
                for (const auto &value : values) row << QString::fromLatin1(value);
                if (index<2) {
                    (index==0 ? localVars : localPrograms).insert(row.value(1),row);
                } else {
                    int r=devices.rowCount();
                    devices.insertRow(r);
                    for (int c=0;c<devices.columnCount();++c) devices.setItem(r,c,new QTableWidgetItem(row.value(c)));
                }
            }
            if (index<2) { readPage(index+1); return; }
            setEnabled(true);
            openInstallation(localVars,localPrograms,false);
            status.setText(QString("CCU-Daten geladen · %1 Programme").arg(localPrograms.size()));
            rememberConnection();
        });
    }
    void failed(const QString &message)
    {
        reset();
        setEnabled(true);
        status.setText(message);
    }
    void save()
    {
        if (connection) {
            setEnabled(false);
            connection->execute(plan.script.toLatin1(),[this](QByteArray,QString error) {
                reset();
                setEnabled(true);
                status.setText(error.isEmpty() ? "Aktualisierung abgeschlossen. Bitte CCU-Daten neu laden." :
                    "Aktualisierung unterbrochen. Bitte CCU-Daten neu laden. " + error);
            });
            return;
        }
        int id=1;
        for (const auto *snapshot : {&localVars,&localPrograms})
            for (const auto &entry : *snapshot) id=qMax(id,entry.value(0).toInt()+1);
        auto merge = [&](Snapshot &all,Snapshot &changes,bool programs) {
            all.removeIf([&](auto it){return matches(it.key(),programs);});
            for (auto it=changes.begin();it!=changes.end();++it) {
                if (it.value()[0]=="0") it.value()[0]=QString::number(id++);
                all.insert(it.key(),it.value());
            }
        };
        merge(localVars,plan.variables,false);
        merge(localPrograms,plan.programs,true);
        QByteArray stored;
        QDataStream writer(&stored,QIODevice::WriteOnly);
        writer.setVersion(QDataStream::Qt_6_0);
        writer << localVars << localPrograms;
        QSettings settings(QSettings::defaultFormat(),QSettings::UserScope,"xMRi-Software","HeizkalenderInstallationQT");
        settings.setValue("Simulation/Snapshot",stored);
        settings.sync();
        if (settings.status()!=QSettings::NoError) { status.setText("Speichern fehlgeschlagen"); return; }
        beginSimulation();
        status.setText("Simulation gespeichert");
    }
    Snapshot localVars, localPrograms;
    ScriptEngine *connection=nullptr;
    QList<ConnectionProfile> profiles;
    QComboBox host;
    QLineEdit prefix, user, password;
    QCheckBox secure;
    QSpinBox port;
    QPushButton load{"CCU-Daten laden"}, simulate{"Simulation öffnen"};
};

int main(int argc,char **argv)
{
    QApplication app(argc,argv);
    InstallationWindow window;
    window.resize(1080,760);
    window.show();
    return app.exec();
}
