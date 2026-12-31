// The main window while a project is open: R-TYPE-004 TC-1 and TC-2, R-TYPE-005, the model tree and the timeline.
#include "model.h"
#include "side_panel.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_frame.h"
#include "workspace_tabs.h"

#include <QAction>
#include <QGuiApplication>
#include <QLabel>
#include <QMenu>
#include <QScreen>
#include <QTabBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include <algorithm>
#include <limits>

namespace {

using Qt::StringLiterals::operator""_s;

// The app with a project.
struct App {
    Project project;
    Settings settings;
    StartWindow window;
    WorkspaceFrame &frame = window.frame();

    explicit App(const QString &type = u"print3d"_s, QSize size = {1600, 1000}, const QString &settingsFile = {})
        : settings(settingsFile), window(project, settings) {
        project.create(type);
        window.resize(size);
        window.show();
        QApplication::processEvents();
    }
    template <typename Widget = QWidget> Widget *find(const QString &name) const { return window.findChild<Widget *>(name); }
    QWidget *region(int number) const { return find(u"SCR-SHELL-02.E%1"_s.arg(number)); }
    QRect place(const QWidget *widget) const { return {widget->mapTo(&window, QPoint()), widget->size()}; }
    void key(Qt::Key key, Qt::KeyboardModifiers keys = Qt::ControlModifier) { QTest::keyClick(&window, key, keys); }
    QStringList tabs() const {
        QStringList names;
        const auto *bar = find<QTabBar>(u"SCR-SHELL-02.E1"_s);
        for (int i = 0; i < bar->count(); ++i)
            if (bar->isTabVisible(i) && !bar->tabRect(i).isEmpty())
                names << bar->tabText(i);
        return names;
    }
};

// Moves the edge of a panel with the mouse.
void drag(QWidget *edge, int by) {
    const auto send = [edge](QEvent::Type type, QPoint at, Qt::MouseButton button, Qt::MouseButtons buttons) {
        QMouseEvent event(type, QPointF(at), QPointF(edge->mapToGlobal(at)), button, buttons, Qt::NoModifier);
        QApplication::sendEvent(edge, &event);
    };
    const auto middle = edge->rect().center();
    send(QEvent::MouseButtonPress, middle, Qt::LeftButton, Qt::LeftButton);
    const auto target = edge->parentWidget()->mapFromGlobal(edge->mapToGlobal(middle)) + QPoint(by, 0);
    for (int i = 0; i < 3; ++i) // the edge goes along, so the mouse is on another place of it each time
        send(QEvent::MouseMove, edge->mapFromParent(target), Qt::NoButton, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, edge->mapFromParent(target), Qt::LeftButton, Qt::NoButton);
}

bool sameView(const Viewport::Place &one, const Viewport::Place &other) {
    return one.camera == other.camera;
}

} // namespace

class WorkspacesTest : public QObject {
    Q_OBJECT
private slots:
    void regionsStayWhereTheyAre();
    void narrowWindows();
    void wholeNamesWhileThereIsRoom();
    void panelsKeepTheirWidth();
    void theWindowComesBack();
    void placesOutsideTheScreen();
    void tabsOfEachType_data();
    void tabsOfEachType();
    void switchingLosesNothing();
    void eachWorkspaceHasItsView();
    void f6GoesThroughTheRegions();
    void theTypeIsShown();
    void theTreeSelects();
    void theTimelineSelects();
    void toolsOfModelGoThere_data();
    void toolsOfModelGoThere();
};

// R-TYPE-004 TC-1
void WorkspacesTest::regionsStayWhereTheyAre() {
    App app;
    QList<QRect> first;
    for (auto *action : app.frame.workspaceActions()) {
        action->trigger();
        QApplication::processEvents();
        QList<QRect> places;
        for (int number = 1; number <= 12; ++number) {
            const auto *region = app.region(number);
            if (number == 4 && app.frame.workspace() == WorkspaceFrame::Print) // the Print tab's bar takes the toolbar's place (#50)
                region = app.find(u"SCR-PRINT-01.E4"_s);
            if (number == 4 && app.frame.workspace() == WorkspaceFrame::Drawing) // and the tools of the sheet (#68)
                region = app.find(u"SCR-DRAW-01.E4"_s);
            if (number == 4 && app.frame.workspace() == WorkspaceFrame::Cam) // and the bar of the jobs (#90)
                region = app.find(u"SCR-CAM-01.E1"_s);
            if (number == 4 && app.frame.workspace() == WorkspaceFrame::Assembly) // and those for placed parts (#102)
                region = app.find(u"SCR-ASM-01.E1"_s);
            QVERIFY2(region, qPrintable(QString::number(number)));
            QVERIFY2(region->isVisible(), qPrintable(QString::number(number)));
            QVERIFY(!region->accessibleName().isEmpty());
            places << app.place(region);
            QVERIFY(app.window.rect().contains(places.last()));
            QVERIFY(!places.last().isEmpty());
        }
        if (first.isEmpty())
            first = places;
        QCOMPARE(places, first);
        QCOMPARE(app.find<QLabel>(u"noParts"_s)->text(), u"No parts yet · Press S and click a plane to start one"_s);
        const auto shown = app.frame.workspace();
        if (shown == WorkspaceFrame::Cam) // the panel has the jobs
            QVERIFY(app.find<QLabel>(u"camEmptyText"_s)->isVisible());
        else
            QCOMPARE(app.find<QLabel>(u"propertiesText"_s)->text(), shown == WorkspaceFrame::Assembly ? u"Choose a placed part to see where it stands."_s
                                                                                                      : u"Select something to see its settings"_s);
        const auto *tools = app.find<QLabel>(u"noTools"_s);
        // Print, Drawing, Assembly and CAM have a bar of their own in the toolbar's place (#50, #68, #102, #90)
        QCOMPARE(tools->isVisible(), shown != WorkspaceFrame::Model && shown != WorkspaceFrame::Print && shown != WorkspaceFrame::Drawing &&
                                         shown != WorkspaceFrame::Assembly && shown != WorkspaceFrame::Cam);
        if (tools->isVisible())
            QVERIFY2(tools->text().endsWith(u" · no tools here yet"), qPrintable(tools->text()));
    }
    const auto viewport = app.place(app.region(7));
    QVERIFY(viewport.contains(app.place(app.region(8)))); // the view cube lies in it
}

// R-TYPE-004 TC-2
void WorkspacesTest::narrowWindows() {
    App app;
    auto *left = app.find(u"leftPanel"_s), *right = app.find(u"rightPanel"_s), *rail = app.find(u"leftRail"_s);
    QVERIFY(left->isVisible() && right->isVisible() && !rail->isVisible());
    drag(app.find(u"leftEdge"_s), 70);
    QCOMPARE(left->width(), 320);

    for (const auto &size : {QSize(1300, 800), QSize(1280, 720), QSize(1439, 800)}) {
        app.window.resize(size);
        QApplication::processEvents();
        QCOMPARE(app.window.size(), size);
        QVERIFY(!left->isVisible() && !right->isVisible());
        QVERIFY(rail->isVisible() && app.find(u"rightRail"_s)->isVisible());
        QVERIFY2(app.region(7)->width() >= 900, qPrintable(QString::number(app.region(7)->width())));
        const auto viewport = app.place(app.region(7));
        app.find<QToolButton>(u"treeIcon"_s)->click();
        QVERIFY(left->isVisible());
        QCOMPARE(left->width(), 320);
        QVERIFY(app.place(left).intersects(viewport)); // it lies over the viewport, which stays
        QCOMPARE(app.place(app.region(7)), viewport);
        app.key(Qt::Key_Escape, Qt::NoModifier);
        QVERIFY(!left->isVisible());
        app.find<QToolButton>(u"propertiesIcon"_s)->click();
        QVERIFY(right->isVisible());
        app.find<QToolButton>(u"propertiesIcon"_s)->click();
        QVERIFY(!right->isVisible());
    }
    app.window.resize(1600, 1000);
    QApplication::processEvents();
    QVERIFY(left->isVisible() && right->isVisible() && !rail->isVisible());
    QCOMPARE(left->width(), 320);
    // Neither panel can take the place of the viewport.
    drag(app.find(u"leftEdge"_s), 3000);
    QVERIFY(app.region(7)->width() >= 390);
    drag(app.find(u"leftEdge"_s), -3000);
    QVERIFY(left->width() >= 150);
}

// A tab as wide as it asks for shows its whole name in letters of any size, also where the width of the name rounds down; a narrower
// one shortens it with "…" to what fits, and at its least width to the first letter (#189).
void WorkspacesTest::wholeNamesWhileThereIsRoom() {
    WorkspaceTabs tabs;
    for (const auto &name : {u"Model"_s, u"Assembly"_s, u"Drawing"_s, u"CAM"_s, u"Print"_s})
        tabs.addTab(name);
    tabs.setUsesScrollButtons(false);
    tabs.setExpanding(false);
    tabs.show(); // which a resize reaches at once
    for (int tenths = 80; tenths <= 300; ++tenths) {
        auto letters = tabs.font();
        letters.setPointSizeF(tenths / 10.0);
        tabs.setFont(letters);
        tabs.resize(tabs.sizeHint());
        for (int i = 0; i < tabs.count(); ++i)
            QVERIFY2(tabs.shownText(i) == tabs.tabText(i), qPrintable(u"%1 at %2 pt: %3"_s.arg(tabs.tabText(i)).arg(tenths / 10.0).arg(tabs.shownText(i))));
    }
    tabs.resize(tabs.leastWidth(), tabs.sizeHint().height());
    for (int i = 0; i < tabs.count(); ++i) {
        const auto shown = tabs.shownText(i);
        QVERIFY2(shown == tabs.tabText(i).left(1) + QChar(0x2026) || (shown == tabs.tabText(i) && shown.size() <= 3), qPrintable(shown));
        QVERIFY(tabs.rect().contains(tabs.tabRect(i)));
    }
}

void WorkspacesTest::panelsKeepTheirWidth() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const auto file = folder.filePath(u"settings.ini"_s);
    {
        App app(u"print3d"_s, {1600, 1000}, file);
        drag(app.find(u"leftEdge"_s), 70);
        drag(app.find(u"rightEdge"_s), -30);
        QCOMPARE(app.find(u"rightPanel"_s)->width(), 300);
    }
    App app(u"print3d"_s, {1600, 1000}, file);
    QCOMPARE(app.find(u"leftPanel"_s)->width(), 320);
    QCOMPARE(app.find(u"rightPanel"_s)->width(), 300);
}

void WorkspacesTest::theWindowComesBack() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const auto file = folder.filePath(u"settings.ini"_s);
    const auto free = QGuiApplication::primaryScreen()->availableGeometry();
    const QRect place(free.topLeft() + QPoint(20, 60), QSize(700, 600));
    {
        Project project;
        Settings settings(file);
        StartWindow window(project, settings);
        window.show();
        window.setGeometry(place);
        QApplication::processEvents();
        QVERIFY(window.close());
    }
    Project project;
    {
        Settings settings(file);
        StartWindow window(project, settings);
        QCOMPARE(window.geometry().topLeft(), settings.windowPlace().topLeft());
        QCOMPARE(window.size(), settings.windowPlace().size());
        settings.setWindow({9000, -4000, 1300, 800}, false);
    }
    Settings settings(file);
    StartWindow window(project, settings);
    QVERIFY(free.contains(window.geometry().topLeft()));
}

void WorkspacesTest::placesOutsideTheScreen() {
    const QList<QRect> screens{{0, 0, 1440, 900}, {1440, 0, 1920, 1080}};
    const QMargins frame(0, 28, 0, 0);
    const QRect fits(100, 100, 1300, 800);
    QCOMPARE(visiblePlace({100, 90, 1300, 800}, screens, frame), QRect(100, 90, 1300, 800));
    QCOMPARE(visiblePlace(fits.translated(1500, 0), screens, frame), fits.translated(1500, 0));
    for (const auto &place : {QRect(5000, 5000, 1300, 800), QRect(-3000, -3000, 1300, 800), QRect(1300, 800, 4000, 3000)}) {
        const auto found = visiblePlace(place, screens, frame);
        bool inside = false;
        for (const auto &screen : screens)
            inside = inside || screen.marginsRemoved(frame).contains(found);
        QVERIFY(inside);
    }
    QCOMPARE(visiblePlace(fits, {}, frame), fits);
}

void WorkspacesTest::tabsOfEachType_data() {
    QTest::addColumn<bool>("print");
    for (const auto *type : {"print3d", "woodworking", "electronics", "machining"})
        QTest::newRow(type) << (type == QLatin1String("print3d"));
}

// R-TYPE-005 TC-1
void WorkspacesTest::tabsOfEachType() {
    QFETCH(bool, print);
    App app(QString::fromLatin1(QTest::currentDataTag()));
    QStringList expected{u"Model"_s, u"Assembly"_s, u"Drawing"_s, u"CAM"_s};
    if (print)
        expected << u"Print"_s;
    QCOMPARE(app.tabs(), expected);
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    for (int i = 4; i >= 0; --i) {
        const auto before = app.frame.workspace();
        app.key(Qt::Key(Qt::Key_1 + i));
        QCOMPARE(int(app.frame.workspace()), i < expected.size() ? i : int(before));
    }
    auto *bar = app.find<QTabBar>(u"SCR-SHELL-02.E1"_s);
    QTest::mouseClick(bar, Qt::LeftButton, {}, bar->tabRect(WorkspaceFrame::Cam).center());
    QCOMPARE(app.frame.workspace(), WorkspaceFrame::Cam);
}

// R-TYPE-005 TC-2
void WorkspacesTest::switchingLosesNothing() {
    qint64 took = std::numeric_limits<qint64>::max();
    for (int run = 0; run < 5 && took > 200; ++run) { // the best of some new windows, for a busy computer only adds to the time
        App app;
        QVERIFY(addBlock(app.project, 1));
        QVERIFY(addBlock(app.project, 2));
        const auto face = faceOf(app.project, "extrude-1", 1600);
        app.window.selection().set({face});
        app.window.viewport().turnTo(render::StandardView::right);
        const auto place = app.window.viewport().place();
        int begun = 0, ended = 0;
        app.window.tools().build(u"extrude"_s, [&] { ++begun; }, [&] { ++ended; }); // until #20 and the like build the real one
        app.window.tools().action(u"extrude"_s)->trigger();
        QCOMPARE(begun, 1);
        QCOMPARE(app.window.tools().active(), u"extrude"_s);
        QVERIFY(app.find<QLabel>(u"hint"_s)->text().contains(u"Esc"_s));

        QVERIFY(QTest::qWaitForWindowActive(&app.window));
        QElapsedTimer time;
        qint64 slowest = 0;
        for (const auto key : {Qt::Key_4, Qt::Key_1}) {
            time.start();
            app.key(key);
            app.frame.repaint();
            slowest = std::max(slowest, time.elapsed());
            QCOMPARE(ended, 1);
            QVERIFY(app.window.tools().active().isEmpty());
            QCOMPARE(app.window.selection().items(), std::vector{face});
        }
        QVERIFY(sameView(app.window.viewport().place(), place));
        QCOMPARE(app.project.features().size(), 2);
        QVERIFY(app.project.saveState().unsaved);
        app.key(Qt::Key_Z);
        QCOMPARE(app.project.features().size(), 1);
        took = std::min(took, slowest);
    }
    QVERIFY2(took <= 200, qPrintable(QString::number(took)));
}

void WorkspacesTest::eachWorkspaceHasItsView() {
    App app;
    QVERIFY(addBlock(app.project, 1));
    auto &view = app.window.viewport();
    view.turnTo(render::StandardView::top);
    const auto model = view.place();
    app.frame.setWorkspace(WorkspaceFrame::Assembly);
    QVERIFY(!sameView(view.place(), model));
    view.turnTo(render::StandardView::front);
    const auto assembly = view.place();
    app.frame.setWorkspace(WorkspaceFrame::Model);
    QVERIFY(sameView(view.place(), model));
    app.frame.setWorkspace(WorkspaceFrame::Assembly);
    QVERIFY(sameView(view.place(), assembly));
}

// SCR-SHELL-02.A1
void WorkspacesTest::f6GoesThroughTheRegions() {
    for (const auto &size : {QSize(1600, 1000), QSize(1280, 720)}) {
        App app(u"print3d"_s, size);
        QVERIFY(addBlock(app.project, 1));
        app.window.tools().build(u"sketch"_s, [] {}, [] {}); // a toolbar with nothing to press cannot take the focus
        QVERIFY(QTest::qWaitForWindowActive(&app.window));
        app.window.viewport().setFocus();
        const bool wide = size.width() >= 1440;
        const QList<QWidget *> regions{app.region(4), app.find(wide ? u"leftPanel"_s : u"leftRail"_s), app.region(7),
                                       app.find(wide ? u"rightPanel"_s : u"rightRail"_s), app.region(11)};
        const auto now = [&] {
            const auto *focused = app.window.focusWidget();
            for (int i = 0; i < regions.size(); ++i)
                if (focused && (regions[i] == focused || regions[i]->isAncestorOf(focused)))
                    return i;
            return -1;
        };
        QCOMPARE(now(), 2);
        for (const int expected : {3, 4, 0, 1, 2}) {
            app.key(Qt::Key_F6, Qt::NoModifier);
            QCOMPARE(now(), expected);
        }
        for (const int expected : {1, 0, 4}) {
            app.key(Qt::Key_F6, Qt::ShiftModifier);
            QCOMPARE(now(), expected);
        }
    }
}

void WorkspacesTest::theTypeIsShown() {
    App app;
    const auto chip = [&] { return app.find<QToolButton>(u"SCR-SHELL-02.E2"_s); };
    QCOMPARE(chip()->text(), u"3D print ▾"_s);
    QCOMPARE(app.find<QTreeWidget>(u"SCR-LIB-01.E2"_s)->topLevelItem(0)->text(0), u"Printer profiles"_s);
    QVERIFY(app.project.create(u"woodworking"_s));
    QCOMPARE(chip()->text(), u"Woodworking ▾"_s);
    QVERIFY(!app.tabs().contains(u"Print"_s));
    // Back again in the open window, where nothing else in the row changes: the tab has its room (#139)
    QApplication::processEvents();
    auto *workspaces = app.window.findChild<WorkspaceSwitch *>();
    const auto *bar = workspaces->tabs();
    const int without = bar->width();
    workspaces->showPrint(true);
    QTRY_VERIFY(bar->width() > without && bar->width() >= bar->sizeHint().width());
    QVERIFY(app.tabs().contains(u"Print"_s));
}

// R-VIEW-003.C7
void WorkspacesTest::theTreeSelects() {
    App app;
    QVERIFY(addBlock(app.project, 1));
    QVERIFY(addBlock(app.project, 2));
    auto *tree = app.find<QTreeWidget>(u"parts"_s);
    QVERIFY(tree->isVisible());
    QCOMPARE(tree->topLevelItemCount(), 2);
    auto *part = tree->topLevelItem(1), *step = part->child(0);
    QCOMPARE(step->text(0), u"Extrude 2"_s);
    tree->scrollToItem(step);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualItemRect(step).center());
    const render::Item first{"extrude-1", render::Kind::body, 0}, second{"extrude-2", render::Kind::body, 0};
    QCOMPARE(app.window.selection().items(), std::vector{second});
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::ControlModifier, tree->visualItemRect(tree->topLevelItem(0)).center());
    QCOMPARE(app.window.selection().items().size(), 2U);

    app.window.selection().set({faceOf(app.project, "extrude-1", 1600)}); // as a click in the viewport
    QVERIFY(tree->topLevelItem(0)->child(0)->isSelected());
    QVERIFY(!step->isSelected());
    QCOMPARE(app.window.selection().items().front().kind, render::Kind::face); // the tree does not make a body of it
    app.frame.setWorkspace(WorkspaceFrame::Drawing);
    QVERIFY(tree->topLevelItem(0)->child(0)->isSelected());

    app.window.selection().set({first});
    tree->topLevelItem(1)->setExpanded(false);
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Lid"})"));
    QVERIFY(!tree->topLevelItem(1)->isExpanded()); // as the member left it
    QVERIFY(tree->topLevelItem(0)->child(0)->isSelected());
}

void WorkspacesTest::theTimelineSelects() {
    App app;
    QVERIFY(addBlock(app.project, 1));
    QVERIFY(addBlock(app.project, 2));
    auto *step = app.find<QToolButton>(u"step-extrude-2"_s);
    QVERIFY(step);
    step->click();
    const render::Item second{"extrude-2", render::Kind::body, 0};
    QCOMPARE(app.window.selection().items(), std::vector{second});
    QVERIFY(step->isChecked());
    step->click();
    QVERIFY(step->isChecked());
    app.window.selection().clear();
    QVERIFY(!step->isChecked());
    app.project.undo();
    QVERIFY(!app.find(u"step-extrude-2"_s));
}

void WorkspacesTest::toolsOfModelGoThere_data() {
    QTest::addColumn<int>("workspace");
    for (const auto workspace : {WorkspaceFrame::Assembly, WorkspaceFrame::Drawing, WorkspaceFrame::Cam, WorkspaceFrame::Print})
        QTest::newRow(qPrintable(WorkspaceSwitch::nameOf(workspace))) << int(workspace);
}

// Elsewhere a click is for a placed part, the sheet, the blank or the plate, so a tool of Model that is started there goes to Model (#395).
void WorkspacesTest::toolsOfModelGoThere() {
    QFETCH(int, workspace);
    const auto elsewhere = WorkspaceFrame::Workspace(workspace);
    App app;
    QVERIFY(addBlock(app.project, 1));
    auto &tools = app.window.tools();
    const QStringList notOfModel{u"measure"_s, u"gear_pair"_s, u"job_setup"_s, u"print_plans"_s};
    int started = 0;
    for (const auto &group : tools.groups())
        for (const auto &tool : group.tools) {
            if (!tools.isBuilt(tool) || notOfModel.contains(tool))
                continue;
            app.frame.setWorkspace(elsewhere);
            QCOMPARE(app.frame.workspace(), elsewhere);
            tools.start(tool);
            QVERIFY2(app.frame.workspace() == WorkspaceFrame::Model, qPrintable(tool));
            tools.endActive();
            ++started;
        }
    QVERIFY2(started > 25, qPrintable(QString::number(started)));
    app.frame.setWorkspace(elsewhere);
    tools.start(u"measure"_s); // it reads sizes where it is (R-VIEW-012 C1)
    QCOMPARE(app.frame.workspace(), elsewhere);
    QCOMPARE(tools.active(), u"measure"_s);
    tools.start(u"gear_pair"_s); // gears turn on joints, which are made in Assembly
    QCOMPARE(app.frame.workspace(), WorkspaceFrame::Assembly);
}

QTEST_MAIN(WorkspacesTest)
#include "workspaces_test.moc"
