#include "start_window.h"

#include "hackcad/hc_api.h"
#include "screen_part.h"
#include "settings_dialog.h"
#include "status_bar.h"
#include "viewport.h"

#include <QAction>
#include <QMenuBar>

StartWindow::StartWindow(Project &project, Settings &settings, QWidget *parent)
    : QMainWindow(parent), m_project(project), m_settings(settings), m_types(settings) {
    const QString appName = QString::fromUtf8(hc_app_name());
    setObjectName(QStringLiteral("startWindow"));
    setWindowTitle(appName);

    m_viewport = new Viewport(project, m_selection, this);
    setCentralWidget(m_viewport);
    m_viewport->setFocus();
    const auto navigate = [this] { m_viewport->setNavigation(m_settings.navigation()); };
    connect(&settings, &Settings::navigationChanged, this, navigate);
    navigate();
    resize(1280, 800);
    setStatusBar(new StatusBar(project, this));

    nameScreenPart(*menuBar(), QLatin1StringView("SCR-SHELL-02.E13"), tr("Menu bar"));
    // A menu is enabled by the code that puts the first item into it.
    const auto addMenu = [this](const QString &title, const char *objectName) {
        auto *menu = menuBar()->addMenu(title);
        menu->setObjectName(QLatin1StringView(objectName));
        menu->menuAction()->setEnabled(false);
        return menu;
    };
    auto *file = addMenu(tr("&File"), "fileMenu");
    file->menuAction()->setEnabled(true);
    auto *preferences = file->addAction(tr("&Settings…"), QKeySequence(Qt::CTRL | Qt::Key_Comma), this, &StartWindow::showSettings);
    preferences->setObjectName(QStringLiteral("fileSettings"));
    preferences->setMenuRole(QAction::PreferencesRole); // macOS puts it into the app's own menu
    auto *edit = addMenu(tr("&Edit"), "editMenu");
    edit->menuAction()->setEnabled(true);
    auto *view = addMenu(tr("&View"), "viewMenu");
    view->menuAction()->setEnabled(true);
    view->addActions(m_viewport->viewActions());
    addMenu(tr("&Insert"), "insertMenu");
    addMenu(tr("&Project"), "projectMenu");
    addMenu(tr("&Help"), "helpMenu");

    // Not QKeySequence::Redo, which is Ctrl+Y on Windows. Qt turns Ctrl into Cmd on macOS.
    m_undo = edit->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_Z), &project, &Project::undo);
    m_redo = edit->addAction(QString(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z), &project, &Project::redo);
    m_undo->setObjectName(QStringLiteral("editUndo"));
    m_redo->setObjectName(QStringLiteral("editRedo"));
    for (auto *action : QList<QAction *>{m_undo, m_redo} + m_viewport->viewActions())
        action->setMenuRole(QAction::NoRole); // or macOS may move it to another menu because of a word in its text
    connect(&project, &Project::changed, this, &StartWindow::showSteps);
    showSteps();
}

void StartWindow::showSettings() { SettingsDialog(m_settings, m_types, this).exec(); }

/** Names the steps in the Edit menu. */
void StartWindow::showSteps() {
    const auto name = [](const Project::Step &step) {
        auto what = step.name;
        what.replace(QLatin1Char('&'), QLatin1String("&&")); // a single one would underline the next letter
        if (step.command.startsWith(QLatin1String("create_")))
            return tr("Create %1").arg(what);
        if (step.command.startsWith(QLatin1String("edit_")))
            return tr("Edit %1").arg(what);
        if (step.command.startsWith(QLatin1String("rename_")))
            return tr("Rename %1").arg(what);
        if (step.command.startsWith(QLatin1String("delete_")))
            return tr("Delete %1").arg(what);
        if (step.command.startsWith(QLatin1String("set_")))
            return tr("Change %1").arg(what);
        return what;
    };
    const auto &undo = m_project.undoStep(), &redo = m_project.redoStep();
    m_undo->setText(undo ? tr("Undo %1").arg(name(*undo)) : tr("Undo"));
    m_redo->setText(redo ? tr("Redo %1").arg(name(*redo)) : tr("Redo"));
    m_undo->setEnabled(undo.has_value());
    m_redo->setEnabled(redo.has_value());
}
