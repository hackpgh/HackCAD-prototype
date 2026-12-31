#include "post_desk.h"

#include "cam_simulation.h"
#include "project.h"
#include "project_files.h"
#include "settings.h"
#include "setup_sheet_dialog.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QDir>

#include <functional>
#include <utility>

using namespace Qt::StringLiterals;

PostDesk::PostDesk(const ModeHost &host, std::function<QJsonArray()> machines, CamSimulation &run, QObject *parent) : QObject(parent), m_host(host), m_machines(std::move(machines)), m_run(run) {}

PostDesk::~PostDesk() {
    delete m_dialog.data(); // the window may be deleting them already
    delete m_sheet.data();
}

bool PostDesk::isRunning() const { return (m_dialog && m_dialog->isBusy()) || (m_sheet && m_sheet->isBusy()); }

SetupSheetDialog *PostDesk::sheet() const { return m_sheet; }

CamPost::Question PostDesk::question(const QString &job) const {
    return {.request = {{u"job"_s, job}, {u"machines"_s, m_machines()}}, .simulation = m_run.job() == job ? m_run.simulation() : nullptr};
}

/** The folder of the space for such files when it is there, else where the project is. */
// trace: R-CAM-024.C21
QString PostDesk::folder() const {
    const auto &space = m_host.settings.spaceFolder();
    if (!space.isEmpty()) {
        if (const QDir files(QDir(space).filePath(u"cnc"_s)); files.exists())
            return files.path();
        if (QDir(space).exists())
            return space;
    }
    return ProjectFiles::folderOf(m_host.project, m_host.settings);
}

// trace: DLG-CAM-03.I1
void PostDesk::open(const CamJob &job, const QJsonObject &machine) {
    delete m_dialog.data();
    const auto way = machine["fileMode"_L1].toString() == "bit"_L1 ? tr("one file for each bit") : tr("one file for each setup, with a pause for each bit");
    m_dialog = new PostDialog(m_host.project, m_host.settings,
                              {.job = job, .project = m_host.project.name(), .folder = folder(), .way = machine.isEmpty() ? tr("this machine is not there") : way, .before = m_posted.value(job.id),
                               .question = [this, id = job.id] { return question(id); }},
                              m_work, m_host.viewport.window());
    m_dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_dialog, &PostDialog::fixWanted, this, &PostDesk::fixWanted);
    connect(m_dialog, &PostDialog::posted, this, [this, id = job.id](const PostedFiles &files) { remember(id, files); });
    connect(m_dialog, &PostDialog::sheetWanted, this, [this, job] { showSheet(job); });
    m_dialog->open();
}

// trace: SCR-CAM-04.I1
void PostDesk::showSheet(const CamJob &job) {
    delete m_sheet.data();
    m_sheet = new SetupSheetDialog(m_host.project, {.job = job, .project = m_host.project.name(), .saved = m_posted.value(job.id), .question = question(job.id)},
                                   m_dialog ? static_cast<QWidget *>(m_dialog.data()) : m_host.viewport.window());
    m_sheet->setAttribute(Qt::WA_DeleteOnClose);
    m_sheet->open();
}

void PostDesk::check() {
    if (m_dialog)
        m_dialog->check();
}

void PostDesk::projectStarted() {
    delete m_dialog.data();
    delete m_sheet.data();
    m_posted.clear();
    const auto kept = m_host.settings.posted(m_host.project.path());
    for (auto one = kept.begin(); one != kept.end(); ++one)
        m_posted.insert(one.key(), PostedFiles::from(one.value().toObject()));
}

// trace: R-CAM-023.C14
void PostDesk::remember(const QString &job, const PostedFiles &files) {
    m_posted.insert(job, files);
    QJsonObject kept;
    for (const auto &[id, one] : m_posted.asKeyValueRange())
        kept.insert(id, one.json());
    m_host.settings.setPosted(m_host.project.path(), kept);
    emit changed();
}

QJsonObject PostDesk::posted() const {
    QJsonObject keys;
    for (const auto &[job, files] : m_posted.asKeyValueRange())
        keys.insert(job, files.key);
    return keys;
}

QJsonObject PostDesk::simulated() const {
    if (!m_run.simulation() || !m_run.result().isComplete)
        return {};
    return {{m_run.job(), m_run.result().key}};
}
