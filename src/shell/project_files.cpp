#include "project_files.h"

#include "project_name.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QStandardPaths>

namespace {

const QString SUFFIX = QStringLiteral("hackcad");

/** The file types in the dialogs of the system. */
QString filter() { return ProjectFiles::tr("HackCAD projects (*.%1)").arg(SUFFIX); }

} // namespace

ProjectFiles::ProjectFiles(Project &project, Settings &settings, const ProjectTypes &types, QWidget &window)
    : QObject(&window), m_project(project), m_settings(settings), m_types(types), m_window(window) {
    askWhereToSave = [this](const QString &suggested) {
        QFileDialog dialog(&m_window, tr("Save as…"), QFileInfo(suggested).path(), filter());
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setDefaultSuffix(SUFFIX); // before the question whether to replace a file
        dialog.selectFile(QFileInfo(suggested).fileName());
        return dialog.exec() == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
    };
    askWhatToOpen = [this](const QString &folder) { return QFileDialog::getOpenFileName(&m_window, tr("Open"), folder, filter()); };
    connect(&types, &ProjectTypes::changed, this, [this] {
        if (m_typeToNotice)
            noticeType();
    });
}

/** Where files are looked for first: beside the project, or the last one. */
QString ProjectFiles::folderOf(const Project &project, const Settings &settings) {
    if (!project.path().isEmpty())
        return QFileInfo(project.path()).path();
    if (!settings.recent().isEmpty())
        if (const auto last = QFileInfo(settings.recent().first().path).path(); QFileInfo(last).isDir())
            return last;
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

QString ProjectFiles::suggestedPath(const Project &project, const Settings &settings, const QString &last, const QString &part, const QString &ending) {
    auto name = part.isEmpty() ? project.name() : project.name() + QStringLiteral(" - ") + part;
    for (const auto bad : {u'/', u'\\', u':', u'*', u'?', u'"', u'<', u'>', u'|'})
        name.replace(bad, u'-');
    return QDir(QFileInfo(last).isDir() ? last : folderOf(project, settings)).filePath(name + u'.' + ending);
}

QString ProjectFiles::withEnding(const QString &path, const QString &ending) {
    return path.isEmpty() || !QFileInfo(path).suffix().isEmpty() ? path : path + u'.' + ending;
}

/** Asks with one or two buttons and Cancel, which Esc presses. Project names may look like HTML, so all is plain text. */
ProjectFiles::Answer ProjectFiles::ask(const char *name, const QString &text, const QString &more, const QString &first,
                                       const QString &second) {
    const QScopedValueRollback asking(m_asking, true);
    QMessageBox question(QMessageBox::Warning, QString::fromUtf8(hc_app_name()), text, QMessageBox::NoButton, &m_window);
    question.setObjectName(QLatin1StringView(name));
    question.setTextFormat(Qt::PlainText);
    question.setInformativeText(more);
    auto *yes = question.addButton(first, QMessageBox::AcceptRole);
    auto *no = second.isEmpty() ? nullptr : question.addButton(second, QMessageBox::DestructiveRole);
    auto *cancel = question.addButton(QMessageBox::Cancel);
    question.setDefaultButton(yes);
    question.setEscapeButton(cancel);
    question.exec();
    if (question.clickedButton() == yes)
        return Answer::First;
    return no && question.clickedButton() == no ? Answer::Second : Answer::Cancel;
}

bool ProjectFiles::mayClose() {
    if (m_asking)
        return false; // a question is open, and its answer decides
    if (!m_project.saveState().unsaved)
        return true;
    switch (ask("saveQuestion", tr("Save changes to %1?").arg(nameOr(m_project.name())), {}, tr("Save"), tr("Don't save"))) {
    case Answer::First: return save();
    case Answer::Second: return true;
    case Answer::Cancel: break;
    }
    return false;
}

bool ProjectFiles::save() {
    if (m_project.isClosed())
        return false;
    if (m_project.path().isEmpty() || m_project.isReadOnly())
        return saveAs();
    if (saveTo(m_project.path()))
        return true;
    const auto problem = tr("Can't save: %1").arg(m_project.problem());
    return ask("saveProblem", problem, tr("Your changes are still here"), tr("Save as…")) == Answer::First && saveAs();
}

bool ProjectFiles::saveAs() {
    if (m_project.isClosed())
        return false;
    const auto name = nameOr(m_project.name()) + QLatin1Char('.') + SUFFIX;
    auto suggested = QDir(folderOf(m_project, m_settings)).filePath(name);
    for (;;) {
        QString path;
        {
            const QScopedValueRollback asking(m_asking, true);
            path = askWhereToSave(suggested);
        }
        if (path.isEmpty())
            return false;
        if (QFileInfo(path).suffix().compare(SUFFIX, Qt::CaseInsensitive) != 0) {
            path += QLatin1Char('.') + SUFFIX;
            if (QFileInfo::exists(path)) { // the dialog asked about the other name, not whether to replace this one
                suggested = path;
                continue;
            }
        }
        if (saveTo(path))
            return true;
        if (ask("saveProblem", tr("Can't save: %1").arg(m_project.problem()), tr("Your changes are still here"), tr("Save as…")) !=
            Answer::First)
            return false;
        suggested = path;
    }
}

/** Saves to a file and puts it first in the list of the last projects. */
bool ProjectFiles::saveTo(const QString &path) {
    if (!m_project.save(path))
        return false;
    emit saved(path); // first, so that the row in the list has the picture that is kept now
    m_settings.addRecent(path);
    return true;
}

bool ProjectFiles::saveNew() {
    const QFileInfo wanted(suggestedPath(m_project, m_settings, {}, {}, SUFFIX));
    auto path = wanted.filePath();
    for (int number = 2; QFileInfo::exists(path); ++number)
        path = QDir(wanted.path()).filePath(QStringLiteral("%1 %2.%3").arg(wanted.completeBaseName()).arg(number).arg(wanted.suffix()));
    return saveTo(path);
}

bool ProjectFiles::create(const Project::Start &start, const QString &starter) {
    if (!mayClose())
        return false;
    if (m_project.create(start, m_types.profiles(), starter))
        return true;
    emit openingFailed(m_project.problem());
    return false;
}

bool ProjectFiles::openSample(const QString &path, const QString &name) {
    emit openingFailed({});
    if (!mayClose())
        return false;
    if (m_project.openSample(path, name))
        return true;
    emit openingFailed(m_project.problem());
    return false;
}

bool ProjectFiles::locate(const QString &missing) {
    QString path;
    {
        const QScopedValueRollback asking(m_asking, true);
        path = askWhatToOpen(folderOf(m_project, m_settings));
    }
    if (path.isEmpty())
        return false;
    m_settings.replaceRecent(missing, path);
    return open(path);
}

bool ProjectFiles::chooseAndOpen() {
    QString path;
    {
        const QScopedValueRollback asking(m_asking, true);
        path = askWhatToOpen(folderOf(m_project, m_settings));
    }
    return !path.isEmpty() && open(path);
}

bool ProjectFiles::open(const QString &path) {
    emit openingFailed({});
    if (!mayClose())
        return false;
    bool opened = m_project.open(path);
    if (const auto app = m_project.newerApp(); !opened && !app.isEmpty()) {
        const auto text = tr("Made with HackCAD %1. You can open it; parts this version doesn't know are kept but not shown").arg(app);
        if (ask("newerQuestion", text, {}, tr("Open")) != Answer::First)
            return false;
        opened = m_project.openNewer(path);
    }
    if (!opened) {
        emit openingFailed(m_project.problem()); // "bracket.hackcad can't be opened: …"
        return false;
    }
    m_settings.addRecent(path);
    return true;
}

bool ProjectFiles::close() {
    if (m_project.isClosed())
        return true;
    if (!mayClose())
        return false;
    m_project.close();
    return true;
}

void ProjectFiles::noticeType() {
    m_typeToNotice = m_types.isReading();
    if (m_typeToNotice || m_project.isClosed())
        return;
    const auto type = m_project.type(), used = m_project.usedType(m_types.profiles());
    if (type == used)
        return;
    auto *notice = new QMessageBox(QMessageBox::Information, QString::fromUtf8(hc_app_name()),
                                   tr("%1 opens as %2").arg(nameOr(m_project.name()), m_types.nameOf(used)), QMessageBox::Ok, &m_window);
    notice->setObjectName(QStringLiteral("typeNotice"));
    notice->setTextFormat(Qt::PlainText);
    notice->setInformativeText(tr("Its project type \"%1\" isn't on this computer. The project keeps that type when you save it").arg(type));
    notice->setAttribute(Qt::WA_DeleteOnClose);
    notice->open(); // nothing waits for an answer
}
