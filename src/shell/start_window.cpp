#include "start_window.h"

#include "board_mode.h"
#include "ground_grid.h"
#include "hackcad/hc_api.h"
#include "interface_scale.h"
#include "project_name.h"
#include "report_details.h"
#include "report_dialog.h"
#include "sample_gallery.h"
#include "sample_publish_dialog.h"
#include "screen_part.h"
#include "settings_dialog.h"
#include "start_recent.h"
#include "start_screen.h"
#include "status_bar.h"
#include "tester_reports.h"
#include "tutorial_start.h"
#include "viewport.h"
#include "view_corner.h"
#include "workspace_frame.h"
#include "workspace_mode.h"

#include <QAction>
#include <QCloseEvent>
#include <QDateTime>
#include <QIcon>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMenuBar>
#include <QMenu>
#include <QMessageBox>
#include <QPixmap>
#include <QScreen>
#include <QStackedWidget>

#include <algorithm>
#include <utility>

StartWindow::StartWindow(Project &project, Settings &settings, QWidget *parent)
    : QMainWindow(parent), m_project(project), m_settings(settings), m_types(settings), m_tools(project, m_types, m_selection),
      m_files(project, settings, m_types, *this), m_pages(new QStackedWidget(this)) {
    setObjectName(QStringLiteral("startWindow"));
    setCentralWidget(m_pages);
    m_start = new StartScreen(m_types, settings, m_pages);
    m_pages->addWidget(m_start);
    m_frame = new WorkspaceFrame(project, settings, m_types, m_selection, m_tools, m_pages);
    m_pages->addWidget(m_frame);
    m_status = new StatusBar(project, &m_selection, this);
    setStatusBar(m_status);
    for (const auto *mode : m_frame->modes().all())
        if (auto *part = mode->statusPart())
            m_status->addPart(*part);
    const auto navigate = [this] { viewport().setNavigation(m_settings.navigation()); };
    connect(&settings, &Settings::navigationChanged, this, navigate);
    navigate();
    const auto showCorner = [this] { viewport().corner().show(m_settings.cornerWidget()); };
    connect(&settings, &Settings::cornerWidgetChanged, this, showCorner);
    connect(&viewport().corner(), &ViewCorner::switched, &settings, &Settings::setCornerWidget);
    showCorner();

    connect(m_start, &StartScreen::createWanted, this, [this](const Project::Start &start) { m_files.create(start); });
    connect(m_start, &StartScreen::openWanted, &m_files, &ProjectFiles::chooseAndOpen);
    connect(m_start, &StartScreen::recentWanted, this, [this](const QString &path) { m_files.open(path); });
    connect(m_start, &StartScreen::templateWanted, this, [this](const Project::Start &start, const QString &id) { m_files.create(start, id); });
    connect(m_start, &StartScreen::locateWanted, this, [this](const QString &path) { m_files.locate(path); });
    connect(m_start, &StartScreen::sampleWanted, this,
            [this](const QString &file, const QString &starter, const QString &title, const QString &type) {
                if (file.isEmpty())
                    m_files.create({.type = type, .name = title, .units = {}, .toolSets = {}}, starter);
                else
                    m_files.openSample(file, title); // a new project without a file: the sample is never written (R-LIB-011 C5)
            });
    connect(&m_files, &ProjectFiles::saved, this, [this](const QString &path) { // the picture of its row in the list (R-APP-015 C1)
        keepThumbnail(m_settings.thumbnailFolder(), QFileInfo(path).canonicalFilePath(), viewport().wholePicture());
    });
    connect(&m_files, &ProjectFiles::openingFailed, this, &StartWindow::showOpeningProblem);

    makeMenus();
    addActions(m_frame->keys());
    connect(&project, &Project::opened, this, [this] {
        showProject();
        if (!m_project.isClosed()) // later, as the one who opened it has not finished
            QMetaObject::invokeMethod(&m_files, &ProjectFiles::noticeType, Qt::QueuedConnection);
    });
    connect(&project, &Project::changed, this, &StartWindow::showProject);
    connect(&project, &Project::nameChanged, this, &StartWindow::showTitle);
    showProject();
    restorePlace();
}

StartWindow::~StartWindow() {
    hide();
    delete m_frame;
}

Viewport &StartWindow::viewport() { return m_frame->viewport(); }

void StartWindow::makeMenus() {
    nameScreenPart(*menuBar(), QLatin1StringView("SCR-SHELL-02.E13"), tr("Menu bar"));
    // A menu is enabled by the code that puts the first item into it.
    const auto addMenu = [this](const QString &title, const char *objectName) {
        auto *menu = menuBar()->addMenu(title);
        menu->setObjectName(QLatin1StringView(objectName));
        menu->menuAction()->setEnabled(false);
        return menu;
    };
    auto *file = addMenu(tr("&File"), "fileMenu");
    auto *edit = addMenu(tr("&Edit"), "editMenu");
    auto *view = addMenu(tr("&View"), "viewMenu");
    m_insert = addMenu(tr("&Insert"), "insertMenu");
    auto *projectMenu = addMenu(tr("&Project"), "projectMenu");
    auto *help = m_help = addMenu(tr("&Help"), "helpMenu");
    for (auto *menu : {file, edit, view, projectMenu, help})
        menu->menuAction()->setEnabled(true);

    const auto add = [](QMenu *menu, const QString &text, const QKeySequence &keys, const char *name, auto *receiver, auto slot) {
        auto *action = menu->addAction(text, keys, receiver, slot);
        action->setObjectName(QLatin1StringView(name));
        action->setMenuRole(QAction::NoRole); // or macOS may move it to another menu because of a word in its text
        return action;
    };
    add(file, tr("&New…"), Qt::CTRL | Qt::Key_N, "fileNew", &m_files, &ProjectFiles::close); // the start screen asks what
    add(file, tr("&Open…"), Qt::CTRL | Qt::Key_O, "fileOpen", &m_files, &ProjectFiles::chooseAndOpen);
    m_recentMenu = file->addMenu(tr("Open &recent"));
    m_recentMenu->setObjectName(QStringLiteral("fileRecent"));
    connect(&m_settings, &Settings::recentChanged, this, &StartWindow::showRecentMenu);
    connect(&m_start->recentLooks(), &RecentLooks::changed, this, &StartWindow::showRecentMenu);
    connect(file, &QMenu::aboutToShow, this, &StartWindow::showRecentMenu); // "Today" may be yesterday by now
    showRecentMenu();
    file->addSeparator();
    m_projectActions << add(file, tr("&Save"), Qt::CTRL | Qt::Key_S, "fileSave", &m_files, &ProjectFiles::save)
                     << add(file, tr("Save &as…"), Qt::CTRL | Qt::SHIFT | Qt::Key_S, "fileSaveAs", &m_files, &ProjectFiles::saveAs)
                     << add(file, tr("&Close project"), {}, "fileClose", &m_files, &ProjectFiles::close);
    file->addSeparator();
    add(file, tr("Se&ttings…"), Qt::CTRL | Qt::Key_Comma, "fileSettings", this, &StartWindow::showSettings)
        ->setMenuRole(QAction::PreferencesRole); // macOS puts it into the app's own menu

    // Not QKeySequence::Redo, which is Ctrl+Y on Windows. Qt turns Ctrl into Cmd on macOS.
    m_undo = add(edit, QString(), Qt::CTRL | Qt::Key_Z, "editUndo", &m_project, &Project::undo);
    m_redo = add(edit, QString(), Qt::CTRL | Qt::SHIFT | Qt::Key_Z, "editRedo", &m_project, &Project::redo);
    connect(&m_project, &Project::changed, this, &StartWindow::showSteps);
    showSteps();

    view->addActions(m_frame->workspaceActions());
    view->addSeparator();
    view->addActions(viewport().viewActions());
    m_projectActions << m_frame->workspaceActions() << viewport().viewActions();
    for (auto *action : viewport().viewActions())
        action->setMenuRole(QAction::NoRole);

    m_projectActions << add(projectMenu, tr("Project &type…"), {}, "projectType", m_frame, &WorkspaceFrame::changeTypeAndSets)
                     << add(projectMenu, tr("Tool &sets…"), {}, "projectToolSets", m_frame, &WorkspaceFrame::changeTypeAndSets);
    projectMenu->addSeparator();
    m_projectActions << add(projectMenu, tr("&Publish as template…"), {}, "projectPublish", m_frame, &WorkspaceFrame::publishTemplate)
                     << add(projectMenu, tr("Publish as &sample project…"), {}, "projectPublishSample", this, &StartWindow::publishSample);
    auto *guided = help->addAction(tr("&Guided mode"));
    guided->setObjectName(QStringLiteral("helpGuided"));
    guided->setMenuRole(QAction::NoRole);
    guided->setCheckable(true);
    guided->setShortcut(Qt::Key_G);
    guided->setChecked(m_settings.isGuided());
    connect(guided, &QAction::toggled, &m_settings, &Settings::setGuided);
    connect(&m_settings, &Settings::guidedChanged, guided, [this, guided] { guided->setChecked(m_settings.isGuided()); });

    auto *again = help->addAction(tr("&Reset hints")); // R-TYPE-014 C5, as the button on the page Learning does
    again->setObjectName(QStringLiteral("helpResetHints"));
    again->setMenuRole(QAction::NoRole);
    connect(again, &QAction::triggered, &m_settings, &Settings::resetHints);

    new TutorialStart(m_project, m_settings, m_files, *m_start, m_frame->modes(), *help, this);

    m_insert->setToolTipsVisible(true);
    connect(&m_tools, &ToolRegister::activeChanged, this, [this] {
        if (!m_tools.active().isEmpty()) {
            m_settings.addRecentTool(m_tools.active());
            m_settings.addToolUse(m_tools.active()); // for the offer to hide the pictures, FL-SHELL-06
        }
    });
    connect(m_frame, &WorkspaceFrame::settingWanted, this, &StartWindow::showSetting);
    connect(m_frame, &WorkspaceFrame::projectWanted, this, [this](const QString &path) { m_files.open(path); }); // asks to save first
    connect(m_frame, &WorkspaceFrame::toolSetChanged, this, &StartWindow::showTools);
    connect(m_frame, &WorkspaceFrame::workspaceChanged, this, &StartWindow::showTools);
    connect(&m_tools, &ToolRegister::changed, this, &StartWindow::showTools);
    connect(m_frame, &WorkspaceFrame::modesChanged, this, [this] {
        showModeMenus();
        showTools(); // the Insert menu has the items of the modes after the tools
        showStatus();
    });
    connect(m_status, &StatusBar::messageUsed, this, [this] {
        for (auto *mode : m_frame->modes().all())
            if (mode->status())
                return mode->useStatus();
    });
    showModeMenus();
}

/** Lists the last projects in File ▸ Open recent as the start screen does: picture, name, folder and date (R-APP-015 C1). */
void StartWindow::showRecentMenu() {
    const auto recentOnes = m_settings.recent();
    if (m_recentMenu->actions().size() != recentOnes.size()) { // otherwise the entries stay, as the menu may be open
        m_recentMenu->clear();
        for (qsizetype number = 1; number <= recentOnes.size(); ++number) {
            auto *action = m_recentMenu->addAction(QString());
            action->setObjectName(QStringLiteral("fileRecent-%1").arg(number));
            action->setMenuRole(QAction::NoRole);
            action->setIconVisibleInMenu(true); // macOS leaves icons out otherwise
            connect(action, &QAction::triggered, this, [this, action] { m_files.open(action->data().toString()); });
        }
    }
    const auto now = QDateTime::currentDateTime();
    for (int number = 1; const auto &recent : recentOnes) {
        auto *action = m_recentMenu->actions().at(number - 1);
        const auto name = QFileInfo(recent.path).completeBaseName();
        const auto look = m_start->recentLooks().lookOf(recent.path);
        const auto folder = m_recentMenu->fontMetrics().elidedText(folderName(QFileInfo(recent.path).path(), QDir::homePath()),
                                                                   Qt::ElideMiddle, scaled(240));
        auto shown = tr("%1 — %2, %3").arg(name, folder, look && !look->found ? tr("File not found") : whenItWas(recent.opened, now));
        shown.replace(QLatin1Char('&'), QLatin1String("&&"));
        action->setText(number < 10 ? QStringLiteral("&%1 ").arg(number) + shown : shown);
        ++number;
        action->setIcon(look && !look->thumbnail.isNull() ? QIcon(QPixmap::fromImage(look->thumbnail)) : QIcon());
        action->setData(recent.path);
        action->setProperty("projectName", name);
        action->setToolTip(QDir::toNativeSeparators(recent.path));
    }
    m_recentMenu->menuAction()->setEnabled(!recentOnes.isEmpty());
}

/** Project ▸ Publish as sample project: the dialog that puts the project in a sample gallery (DLG-LIB-02). */
void StartWindow::publishSample() {
    if (m_publishSample && m_publishSample->isPublishing()) { // closed while it still writes
        m_publishSample->open();
        return;
    }
    delete m_publishSample;
    m_publishSample = new SamplePublishDialog(m_project, m_files, m_settings, m_start->gallery().spaceReached(),
                                              [this] { return viewport().wholePicture(); }, this);
    connect(m_publishSample, &SamplePublishDialog::published, &m_start->gallery(), &SampleGallery::read);
    m_publishSample->open();
}

void StartWindow::showSettings() { SettingsDialog(m_settings, m_types, this, m_reports).exec(); }

void StartWindow::showSetting(const QString &control) {
    SettingsDialog dialog(m_settings, m_types, this, m_reports);
    dialog.showSetting(control);
    dialog.exec();
}

void StartWindow::useTesterReports(TesterReports &reports) {
    if (m_reports)
        return;
    m_reports = &reports;
    reports.setDetails([this] {
        const auto workspace = m_project.isClosed() ? tr("Start screen") : m_frame->workspaceName(m_frame->workspace());
        return reportDetails(workspace, viewport().renderer().device());
    });
    auto *action = m_help->addAction(tr("&Report a problem…"));
    action->setObjectName(QStringLiteral("helpReport"));
    action->setMenuRole(QAction::NoRole);
    action->setVisible(reports.isOn());
    connect(action, &QAction::triggered, this, &StartWindow::reportProblem);
    connect(&reports, &TesterReports::availabilityChanged, action, &QAction::setVisible); // without a restart (R-APP-014 C3)
}

void StartWindow::reportProblem() {
    if (!m_reports)
        return;
    if (!m_report) {
        m_report = new ReportDialog(*m_reports, this);
        connect(m_report, &ReportDialog::settingsWanted, this,
                [this] { showSetting(QStringLiteral("DLG-HELP-02.E3")); });
    }
    m_report->showDraft();
    m_report->show();
    m_report->raise();
    m_report->activateWindow();
}

/** Shows the start screen or the workspaces, whichever belongs to the project. */
void StartWindow::showProject() {
    const bool closed = m_project.isClosed();
    QWidget *page = closed ? static_cast<QWidget *>(m_start) : m_frame;
    for (auto *action : std::as_const(m_projectActions))
        action->setEnabled(!closed);
    m_status->setVisible(!closed);
    if (std::exchange(m_shown, closed ? Page::Start : Page::Project) != m_shown) {
        if (closed)
            m_start->reset();
        m_pages->setCurrentWidget(page);
        if (!closed)
            viewport().setFocus();
    }
    showTitle();
    showTools();
}

/** Writes the name into the title bar, as "phone stand — HackCAD". */
void StartWindow::showTitle() {
    auto title = QString::fromUtf8(hc_app_name());
    if (!m_project.isClosed()) {
        title = tr("%1 — %2").arg(nameOr(m_project.name()), title);
        if (m_project.isReadOnly())
            title = tr("%1 · Read-only").arg(title);
    }
    setWindowTitle(title);
}

/** Puts the tools of the chosen set into the Insert menu, also those that cannot use the selection now, and with the model's own set
 * the items of the modes. The keys of all work. */
void StartWindow::showTools() {
    QList<QAction *> actions, all;
    if (!m_project.isClosed() && m_frame->workspace() == WorkspaceFrame::Model) {
        for (const auto &tool : m_tools.tools(m_frame->toolSet()))
            actions << m_tools.action(tool);
        for (const auto &craft : m_tools.groups())
            for (const auto &tool : craft.tools)
                all << m_tools.action(tool);
    }
    if (all != m_toolKeys) {
        for (auto *action : std::exchange(m_toolKeys, all))
            removeAction(action);
        addActions(all);
    }
    if (!m_project.isClosed() && m_frame->workspace() == WorkspaceFrame::Model && m_frame->toolSet().isEmpty())
        actions << modeItems(QStringLiteral("insertMenu")); // such as "Make this an idler end…": the model's own, not a set's
    if (actions != m_insert->actions()) {
        for (auto *action : m_insert->actions())
            m_insert->removeAction(action); // clear() would delete those that belong to the menu, and these do not
        m_insert->addActions(actions);
    }
    m_insert->menuAction()->setEnabled(!actions.isEmpty());
}

/** The items that the modes add to a menu, by its object name. */
QList<QAction *> StartWindow::modeItems(const QString &menu) const {
    QList<QAction *> items;
    for (const auto *mode : m_frame->modes().all())
        for (const auto &item : mode->menuItems())
            if (item.menu == menu && item.action)
                items << item.action;
    return items;
}

/** Puts the items that the modes add into the menus, other than Insert, which showTools() fills. */
void StartWindow::showModeMenus() {
    for (const auto &action : std::exchange(m_modeItems, {}))
        if (action)
            for (auto *menu : menuBar()->findChildren<QMenu *>())
                menu->removeAction(action);
    for (auto *menu : menuBar()->findChildren<QMenu *>(Qt::FindDirectChildrenOnly)) {
        if (menu == m_insert)
            continue;
        const auto items = modeItems(menu->objectName());
        auto *before = menu->findChild<QAction *>(QStringLiteral("fileClose"), Qt::FindDirectChildrenOnly); // the end of a project, and of the app, stay last
        for (auto *action : items) {
            menu->insertAction(before, action);
            m_modeItems << action;
        }
        if (!items.isEmpty())
            menu->menuAction()->setEnabled(true);
    }
}

/** Shows what the first mode that has something to say tells about its work. */
void StartWindow::showStatus() {
    const auto *grid = m_frame->modes().find<GroundGrid>();
    const auto *board = m_frame->modes().find<BoardMode>(); // whose page covers the ground
    m_status->setGridStep(grid && !(board && board->isShown()) ? grid->step() : QString());
    for (const auto *mode : m_frame->modes().all())
        if (const auto status = mode->status())
            return m_status->setMessage(status->text, status->use);
    m_status->setMessage({});
}

/** Says why a file was not opened: on the start screen, or over the project that stays open. */
void StartWindow::showOpeningProblem(const QString &message) {
    m_start->showProblem(message);
    if (message.isEmpty() || m_project.isClosed())
        return;
    auto *box = new QMessageBox(QMessageBox::Warning, QString::fromUtf8(hc_app_name()), message, QMessageBox::Ok, this);
    box->setObjectName(QStringLiteral("openProblem"));
    box->setTextFormat(Qt::PlainText);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open(); // nothing waits for an answer
}

void StartWindow::closeEvent(QCloseEvent *event) {
    if (!m_files.mayClose()) {
        event->ignore();
        return;
    }
    m_settings.setWindow(normalGeometry(), isMaximized());
    event->accept();
}

/** Puts the window where it was, or gives it its first size. */
void StartWindow::restorePlace() {
    QList<QRect> screens;
    for (const auto *screen : QGuiApplication::screens())
        screens << screen->availableGeometry(); // the main one is the first
    const QMargins frame(0, 28, 0, 0); // about a title bar; the system tells the real one when the window shows
    if (m_settings.windowPlace().isValid()) {
        setGeometry(visiblePlace(m_settings.windowPlace(), screens, frame));
        if (m_settings.isMaximized())
            setWindowState(Qt::WindowMaximized);
    } else {
        resize(screens.isEmpty() ? QSize(1440, 900)
                                 : QSize(1440, 900).boundedTo(screens.first().marginsRemoved(frame).size()));
    }
}

QRect visiblePlace(const QRect &place, const QList<QRect> &screens, const QMargins &frame) {
    if (screens.isEmpty())
        return place;
    const auto area = [](const QRect &rect) { return rect.isEmpty() ? 0LL : qint64(rect.width()) * rect.height(); };
    const auto best = std::max_element(screens.begin(), screens.end(), [&](const QRect &one, const QRect &other) {
        return area(one & place) < area(other & place); // the first when it is on none of them
    });
    const auto free = best->marginsRemoved(frame);
    QRect result(place.topLeft(), place.size().boundedTo(free.size()));
    result.moveLeft(std::clamp(result.left(), free.left(), free.left() + free.width() - result.width()));
    result.moveTop(std::clamp(result.top(), free.top(), free.top() + free.height() - result.height()));
    return result;
}

/** Names the steps in the Edit menu. */
void StartWindow::showSteps() {
    const auto name = [](const Project::Step &step) {
        auto what = step.name;
        what.replace(QLatin1Char('&'), QLatin1String("&&")); // a single one would underline the next letter
        const std::pair<QLatin1StringView, QString> words[] = {
            {QLatin1StringView("create_"), tr("Create %1")}, {QLatin1StringView("edit_"), tr("Edit %1")},
            {QLatin1StringView("rename_"), tr("Rename %1")}, {QLatin1StringView("delete_"), tr("Delete %1")},
            {QLatin1StringView("set_"), tr("Change %1")},    {QLatin1StringView("attach_"), tr("Attach %1")}};
        for (const auto &[begin, text] : words)
            if (step.command.startsWith(begin))
                return text.arg(what);
        return what;
    };
    const auto &undo = m_project.undoStep(), &redo = m_project.redoStep();
    m_undo->setText(undo ? tr("Undo %1").arg(name(*undo)) : tr("Undo"));
    m_redo->setText(redo ? tr("Redo %1").arg(name(*redo)) : tr("Redo"));
    m_undo->setEnabled(undo.has_value());
    m_redo->setEnabled(redo.has_value());
}
