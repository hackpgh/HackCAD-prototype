#include "height_work.h"

#include "file_saving.h"
#include "project.h"
#include "project_files.h"
#include "viewport.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>

#include <utility>

using namespace Qt::StringLiterals;

HeightWork::HeightWork(const ModeHost &host, QObject *parent)
    : QObject(parent), m_over(host.viewport), m_work(systemWork(host)), m_reader(host.project, u"height_map"_s, [this](const QJsonObject &map) { take(map); }) {}

HeightWork::~HeightWork() { delete m_dialog.data(); } // the window may be deleting it already

HeightDialog::Work HeightWork::systemWork(const ModeHost &host) {
    auto &project = host.project;
    auto &settings = host.settings;
    return {.save =
                [&project, &settings](QWidget &over, const QString &name, const QByteArray &file) {
                    const auto ask = [](QWidget &above, const QString &suggested) {
                        return QFileDialog::getSaveFileName(&above, tr("Save the probe file"), suggested, tr("G-code (*.%1)").arg(QFileInfo(suggested).suffix()));
                    };
                    const auto saved = FileSaving::save(over, project, settings, ask, tr("height map", "part of a file name"), [&file] { return file; }, QFileInfo(name).suffix());
                    return !saved.problem.isEmpty() ? saved.problem : saved.path.isEmpty() ? QString() : tr("Saved as %1").arg(QFileInfo(saved.path).fileName());
                },
            .open =
                [&project, &settings](QWidget &over) {
                    return QFileDialog::getOpenFileName(&over, tr("Load the results"), ProjectFiles::folderOf(project, settings), tr("Lists of points (*.txt *.csv *.ngc *.nc *.tap *.log);;All files (*)"));
                }};
}

void HeightWork::begin(const QJsonObject &machine) {
    close();
    m_machine = machine;
}

void HeightWork::setSetup(const QString &setup) {
    if (setup == m_setup)
        return;
    m_setup = setup;
    m_map = {};
    m_isBehind = false;
    ask();
}

void HeightWork::close() {
    m_reader.cancel();
    m_setup.clear();
    m_map = {};
    m_opens = m_isBehind = false;
    if (m_dialog)
        m_dialog->close();
    emit mapRead({});
}

void HeightWork::ask() {
    if (!m_setup.isEmpty())
        m_reader.read({{u"setup"_s, m_setup}, {u"machines"_s, m_machine.isEmpty() ? QJsonArray() : QJsonArray{m_machine}}});
}

void HeightWork::take(const QJsonObject &map) {
    if (m_setup.isEmpty() || map.contains("stopped"_L1) || map["setup"_L1].toString() != m_setup)
        return;
    m_map = map;
    m_isBehind = false;
    emit mapRead(map);
    if (!map["on"_L1].toBool()) {
        if (m_dialog)
            m_dialog->close();
        return;
    }
    if (std::exchange(m_opens, false))
        return present();
    if (m_dialog && m_dialog->isVisible())
        m_dialog->showMap(map);
}

void HeightWork::turn(bool isOn) {
    m_isFromDialog = false;
    m_opens = isOn;
    emit wanted(u"change_height_map"_s, {{u"setup"_s, m_setup}, {u"on"_s, isOn}});
}

void HeightWork::openDialog() {
    if (m_map.isEmpty())
        return;
    present();
    if (m_isBehind || isReading()) // as after another grid, when the dialog was closed before the answer
        m_dialog->wait();
}

void HeightWork::present() {
    if (!m_dialog) {
        m_dialog = new HeightDialog({.save =
                                         [this](QWidget &over, const QString &name, const QByteArray &file) {
                                             return isReading() ? tr("The points are being worked out again. Save the file once they are shown.") : m_work.save(over, name, file);
                                         },
                                     .open = [this](QWidget &over) { return m_work.open(over); }},
                                    m_over.window());
        connect(m_dialog, &HeightDialog::wanted, this, [this](const QString &command, const QJsonObject &args) {
            m_isFromDialog = true;
            m_isBehind = command == "change_height_map"_L1;
            emit wanted(command, args);
            m_isFromDialog = false;
        });
    }
    m_dialog->begin(m_setup, m_machine);
    m_dialog->showMap(m_map);
    m_dialog->show();
    m_dialog->raise();
    m_dialog->activateWindow();
}

bool HeightWork::refuse(const QString &reason) {
    m_opens = m_isBehind = false;
    if (!m_isFromDialog || !m_dialog) {
        emit mapRead(m_map); // the choice goes back to what the job has
        return false;
    }
    m_dialog->refuse(reason);
    return true;
}
