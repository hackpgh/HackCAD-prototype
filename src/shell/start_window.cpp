#include "start_window.h"

#include "hackcad/hc_api.h"
#include "screen_part.h"
#include "status_bar.h"

#include <QAction>
#include <QLabel>
#include <QMenuBar>

StartWindow::StartWindow(Project &project, QWidget *parent) : QMainWindow(parent), m_project(project) {
    const QString appName = QString::fromUtf8(hc_app_name());
    setObjectName(QStringLiteral("startWindow"));
    setWindowTitle(appName);

    auto *name = new QLabel(appName, this);
    name->setObjectName(QStringLiteral("appName"));
    name->setAccessibleName(appName);
    setCentralWidget(name);
    resize(640, 400);
    setStatusBar(new StatusBar(project, this));

    nameScreenPart(*menuBar(), QLatin1StringView("SCR-SHELL-02.E13"), tr("Menu bar"));
    // A menu is enabled by the code that puts the first item into it.
    const auto addMenu = [this](const QString &title, const char *objectName) {
        auto *menu = menuBar()->addMenu(title);
        menu->setObjectName(QLatin1StringView(objectName));
        menu->menuAction()->setEnabled(false);
        return menu;
    };
    addMenu(tr("&File"), "fileMenu");
    auto *edit = addMenu(tr("&Edit"), "editMenu");
    edit->menuAction()->setEnabled(true);
    addMenu(tr("&View"), "viewMenu");
    addMenu(tr("&Insert"), "insertMenu");
    addMenu(tr("&Project"), "projectMenu");
    addMenu(tr("&Help"), "helpMenu");

    // Not QKeySequence::Redo, which is Ctrl+Y on Windows. Qt turns Ctrl into Cmd on macOS.
    m_undo = edit->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_Z), &project, &Project::undo);
    m_redo = edit->addAction(QString(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z), &project, &Project::redo);
    m_undo->setObjectName(QStringLiteral("editUndo"));
    m_redo->setObjectName(QStringLiteral("editRedo"));
    for (auto *action : {m_undo, m_redo})
        action->setMenuRole(QAction::NoRole); // or macOS may move it to another menu because of a word in its text
    connect(&project, &Project::changed, this, &StartWindow::showSteps);
    showSteps();
}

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
        return what;
    };
    const auto &undo = m_project.undoStep(), &redo = m_project.redoStep();
    m_undo->setText(undo ? tr("Undo %1").arg(name(*undo)) : tr("Undo"));
    m_redo->setText(redo ? tr("Redo %1").arg(name(*redo)) : tr("Redo"));
    m_undo->setEnabled(undo.has_value());
    m_redo->setEnabled(redo.has_value());
}
