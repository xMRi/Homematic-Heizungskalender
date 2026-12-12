// SPDX-License-Identifier: GPL-3.0-or-later
#include "ScriptEngine.h"
#include "InstallationDialog.h"
#include "ConnectionProfiles.h"

// Standarddialoge auch bei einem statischen Qt ohne Sprachpakete übersetzen.
class GermanButtons final : public QTranslator {
public:
    bool isEmpty() const override { return false; }
    QString translate(const char *context, const char *source, const char *, int) const override
    {
        const QByteArrayView scope(context);
        if (scope!="QPlatformTheme" && scope!="QDialogButtonBox" && scope!="QMessageBox"
            && scope!="QInputDialog" && scope!="QFileDialog") return {};
        static const QMap<QString,QString> labels{
            {"Cancel","Abbrechen"},{"Yes","Ja"},{"No","Nein"},{"Save","Speichern"},
            {"Close","Schließen"},{"Open","Öffnen"},{"Retry","Wiederholen"},
            {"Show Details...","Details anzeigen …"},{"Hide Details...","Details ausblenden …"},
            {"Choose","Auswählen"},{"Select Folder","Ordner auswählen"}
        };
        auto key=QString::fromUtf8(source);
        const bool shortcut=key.contains('&');
        auto label=labels.value(key.remove('&'));
        if (shortcut && !label.isEmpty()) label.prepend('&');
        return label;
    }
};

static QString startupDirectory()
{
    QString path=QDir(":/scripts").exists() ? QStringLiteral(":/scripts") : QCoreApplication::applicationDirPath();
    for (const auto &arg : QCoreApplication::arguments().mid(1)) {
        if (!arg.startsWith('-') && !arg.startsWith('/')) continue;
        const auto key=arg.mid(1).section(':',0,0).toLower();
        if (key=="scripts" || key=="skripte" || key=="scripte")
            path=arg.section(':',1).trimmed();
    }
    return path.isEmpty() ? QString() : QDir(path).absolutePath();
}

class InstallationWindow : public InstallationDialog {
public:
    InstallationWindow()
    {
        setWindowTitle("HeizkalenderInstallationQT");
        auto *connectionRow = new QHBoxLayout;
        connectionLayout->insertLayout(0, connectionRow);
        auto *form = new QFormLayout;
        connectionRow->addLayout(form, 1);
        auto *logo = new QLabel;
        logo->setPixmap(QPixmap(":/installer/logo.png"));
        connectionRow->addWidget(logo, 0, Qt::AlignTop | Qt::AlignRight);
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
        auto *paths = new QHBoxLayout;
        paths->addWidget(&path);
        paths->addWidget(&browse);
        form->addRow("Skriptverzeichnis",paths);
        connect(&browse,&QPushButton::clicked,this,[this] {
            const auto start = path.text()==":/scripts" ? QCoreApplication::applicationDirPath() : path.text();
            const auto dir = QFileDialog::getExistingDirectory(this,"Skriptverzeichnis",start);
            if (!dir.isEmpty()) path.setText(dir);
        });
        form->addRow(&load);
        options.directory = startupDirectory();
        for (const auto &arg : QCoreApplication::arguments().mid(1)) {
            if (!arg.startsWith('-') && !arg.startsWith('/')) continue;
            const auto key=arg.mid(1).section(':',0,0).toLower();
            if (key=="force" || key=="updateerzwingen") options.force=true;
            if (key=="noupdate" || key=="keinupdate") options.skipPrograms=true;
            if (key=="simulation") simulationMode=true;
            if (key=="export") exportPrograms=true;
        }
        auto *version=new QLabel;
        auto font=version->font();
        font.setBold(true);
        version->setFont(font);
        connectionLayout->addWidget(version);
        auto updateVersion=[this,version] {
            const auto stand=readScriptPackage(path.text()).newest;
            version->setText(QString("Version %1 - Softwarestand vom: %2")
                .arg(QCoreApplication::applicationVersion().section('.',0,2),
                     stand.isValid() ? stand.toString("dd.MM.yyyy") : "nicht ermittelbar"));
        };
        path.setText(options.directory);
        updateVersion();
        connect(&path,&QLineEdit::editingFinished,this,updateVersion);
        connect(&browse,&QPushButton::clicked,this,updateVersion);
        connect(&load,&QPushButton::clicked,this,updateVersion);
        for (auto *edit : {&prefix,&user,&password})
            connect(edit,&QLineEdit::textChanged,this,[this]{ reset(); });
        connect(&host,&QComboBox::currentTextChanged,this,[this]{ reset(); });
        connect(host.lineEdit(),&QLineEdit::textEdited,&password,&QLineEdit::clear);
        connect(&host,&QComboBox::activated,this,[this](int index){ selectProfile(index); });
        connect(&port,&QSpinBox::valueChanged,this,[this]{ reset(); });
        connect(&secure,&QCheckBox::toggled,this,[this](bool on){reset(); port.setValue(on ? 44381 : 8181);});
        connect(&apply,&QPushButton::clicked,this,[this]{ if (review()) save(); });
        if (simulationMode) {
            setWindowTitle("HeizkalenderInstallationQT – Simulation");
            for (int i=0;i<5;++i) form->setRowVisible(i,false);
            load.setText("Simulation neu laden");
            connect(&load,&QPushButton::clicked,this,[this] {
                if (!confirmDiscard()) return;
                if (!prefix.isEnabled()) reset();
                else beginSimulation();
            });
            beginSimulation();
            return;
        }
        connect(&load,&QPushButton::clicked,this,[this] {
            if (connection) {
                if (confirmDiscard()) reset();
            } else beginConnection();
        });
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
    void setConnected(bool active)
    {
        for (QWidget *widget : QList<QWidget *>{&host,&user,&password,&prefix,&secure,&port})
            widget->setEnabled(!active);
        load.setText(active ? (connection ? "Verbindung trennen" : "Simulation schließen")
                            : (simulationMode ? "Simulation neu laden" : "Verbinden mit der CCU"));
    }
    void reset()
    {
        if (connection) connection->deleteLater();
        connection = nullptr;
        setConnected(false);
        localVars.clear();
        localPrograms.clear();
        closeInstallation();
        options.prefix=prefix.text();
        status.clear();
    }
    bool selectDirectory()
    {
        QDir directory(path.text().trimmed());
        const auto package=readScriptPackage(path.text());
        if (!package.error.isEmpty()) {
            QMessageBox::critical(this,"Skripte prüfen",package.error);
            path.setFocus();
            return false;
        }
        options.directory=directory.absolutePath();
        return true;
    }
    bool matches(const QString &name, bool program) const
    {
        return program ? matchesProgram(name,options.prefix) : name.startsWith(options.prefix+"HK");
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
        if (!selectDirectory()) return;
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
        setConnected(true);
        status.setText("Simulation geöffnet");
    }
    void beginConnection()
    {
        reset();
        if (!selectDirectory()) return;
        QUrl url;
        url.setScheme(secure.isChecked() ? "https" : "http");
        const QString address=host.currentText().trimmed();
        if (address.contains("://")) {
            const QUrl input(address);
            if (!input.isValid() || (input.scheme()!="http" && input.scheme()!="https")
                || !input.userInfo().isEmpty() || input.hasQuery() || input.hasFragment()
                || (!input.path().isEmpty() && input.path()!="/" && input.path()!="/rega.exe")) {
                status.setText("Bitte CCU-Host oder HTTP(S)-Adresse mit optionalem Port angeben.");
                return;
            }
            secure.setChecked(input.scheme()=="https");
            if (input.port()>0) port.setValue(input.port());
            host.setEditText(input.host());
            url.setScheme(input.scheme());
        }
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
        const QStringList files = {":/SysVars.hsc",":/Programs.hsc",":/Devices.hsc"};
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
                if (index==2 && values.size()==2 && (values[0]=="TEMPVAR" || values[0]=="SWITCHVAR")) {
                    auto &names = values[0]=="TEMPVAR" ? temperatureVariables : switchVariables;
                    names.append(QString::fromLatin1(values[1]));
                    continue;
                }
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
            setConnected(true);
            if (exportPrograms) exportScripts();
        });
    }
    void exportScripts()
    {
        QTemporaryDir directory(QDir::tempPath()+"/HeizkalenderInstallationQT-XXXXXX");
        if (!directory.isValid()) {
            status.setText("Exportverzeichnis konnte nicht erstellt werden.");
            return;
        }
        for (const auto &program : std::as_const(localPrograms)) {
            if (program.value(4).isEmpty()) continue;
            QString name=program.value(1);
            name.replace(QRegularExpression(R"([\\/:*?"<>|\x00-\x1f])"),"_");
            QFile file(directory.filePath("Program_"+program.value(0)+"_"+name.left(120)+".hsc"));
            const auto data=program.value(4).toLatin1();
            if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly) || file.write(data)!=data.size() || !file.flush()) {
                status.setText("Programmexport fehlgeschlagen: "+file.errorString());
                return;
            }
        }
        directory.setAutoRemove(false);
        status.setText(status.text()+" · Export: "+QDir::toNativeSeparators(directory.path()));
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
                if (error.isEmpty()) QMessageBox::information(this,"CCU aktualisiert",status.text());
                else QMessageBox::critical(this,"CCU-Aktualisierung fehlgeschlagen",status.text());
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
    QList<ConnectionProfile> profiles;
    QComboBox host;
    QLineEdit prefix, user, password;
    QCheckBox secure;
    QSpinBox port;
    bool exportPrograms=false, simulationMode=false;
    QPushButton load{"Verbinden mit der CCU"};
};

int main(int argc,char **argv)
{
    QApplication app(argc,argv);
    app.setApplicationVersion(HK_VERSION);
    GermanButtons buttons;
    app.installTranslator(&buttons);
    QTranslator german;
    if (german.load("qtbase_de",QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&german);
    app.setWindowIcon(QIcon(":/installer/HeizkalenderInstallation.ico"));
    const auto package=readScriptPackage(startupDirectory());
    if (!package.error.isEmpty()) {
        QMessageBox::critical(nullptr,"Heizkalender – Skripte prüfen",package.error);
        return EXIT_FAILURE;
    }
    QSettings settings(QSettings::defaultFormat(),QSettings::UserScope,"xMRi-Software","HeizkalenderInstallationQT");
    if (settings.value("General/ShowWarning",true).toBool()) {
        QMessageBox notice(QMessageBox::Information,"Heizkalender-Installation",
            "Dieses Programm wird als Freeware zur Verfügung gestellt. Die Nutzung erfolgt auf eigene Verantwortung. "
            "Eine Gewährleistung sowie eine Haftung für direkte oder indirekte Schäden sind ausgeschlossen.\n\n"
            "Bitte erstellen Sie vor Änderungen eine aktuelle Sicherung der CCU.",QMessageBox::Ok);
        auto *hide=new QCheckBox("Warnung nicht erneut anzeigen");
        notice.setCheckBox(hide);
        notice.exec();
        if (hide->isChecked()) settings.setValue("General/ShowWarning",false);
    }
    InstallationWindow window;
    window.resize(1080,760);
    window.show();
    return app.exec();
}
