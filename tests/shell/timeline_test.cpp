// The history timeline in the window, SCR-MODEL-02: rolling back, new steps at the bar, suppressing, moving, deleting what others use.
#include "model.h"
#include "short_label.h"
#include "start_window.h"
#include "step_edit.h"
#include "timeline.h"
#include "workspace_frame.h"

#include <QAction>
#include <QGraphicsEffect>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QRegularExpression>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

#include <algorithm>
#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const char *const PULL = R"({"faces":[{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}],"distance":2})";

// The app with a project.
struct App {
    Project project;
    Settings settings{QString()};
    StartWindow window{project, settings};

    App() {
        project.create(u"print3d"_s);
        window.resize(1600, 1000);
        window.show();
        QApplication::processEvents();
    }
    // A part with a block and a pull of its top, which needs a face of the block.
    bool withSteps() {
        return addBlock(project, 1, R"("width":40,"depth":20,"distance":10)") && runCommand(project, "add_push_pull", PULL) && settle();
    }
    bool settle() {
        QApplication::processEvents(); // what the buttons do is queued
        const bool built = project.waitForRebuild();
        QApplication::processEvents();
        return built;
    }
    Timeline &timeline() const { return *window.findChild<Timeline *>(); }
    QToolButton *step(const QString &id) const { return window.findChild<QToolButton *>(u"step-"_s + id); }
    QWidget *find(const QString &name) const { return window.findChild<QWidget *>(name); }
    QString hint() const { return window.findChild<ShortLabel *>(u"hint"_s)->shownText(); }
    QByteArray history() { return project.query(u"history"_s).value_or(QByteArray()); }
    // The steps in the order they stand in the bar, from left to right.
    QStringList order() const {
        auto buttons = timeline().findChildren<QToolButton *>(QRegularExpression(u"^step-"_s));
        std::ranges::sort(buttons, {}, [](const QToolButton *one) { return one->x(); });
        QStringList ids;
        for (const auto *one : buttons)
            if (one->isVisible())
                ids << one->objectName().mid(5);
        return ids;
    }
    int marker() { return readHistory(history()).first().marker; }
    static bool isFaded(const QWidget *step) { return step->graphicsEffect() != nullptr; }
    // Drags a widget with the left button to a place, in steps; lets go there when asked.
    static void drag(QWidget *from, QPoint to, bool release = true) {
        const auto send = [from](QEvent::Type type, QPoint at, Qt::MouseButton button, Qt::MouseButtons buttons) {
            QMouseEvent event(type, QPointF(at), QPointF(from->mapToGlobal(at)), button, buttons, Qt::NoModifier);
            QApplication::sendEvent(from, &event);
        };
        const auto start = from->rect().center();
        send(QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
        const auto target = from->mapFromGlobal(to);
        for (int i = 1; i <= 4; ++i)
            send(QEvent::MouseMove, start + (target - start) * i / 4, Qt::NoButton, Qt::LeftButton);
        if (release)
            send(QEvent::MouseButtonRelease, target, Qt::LeftButton, Qt::NoButton);
    }
    // A point just left of a step, between it and the one before.
    static QPoint before(const QWidget *step) { return step->mapToGlobal(QPoint(-2, step->height() / 2)); }
};

} // namespace

class TimelineTest : public QObject {
    Q_OBJECT
private slots:
    void anEmptyPart();
    void aClickRollsBack();
    void aDoubleClickLeavesTheBar();
    void newStepsGoAtTheBar();
    void theBarIsDragged();
    void stepsAreSuppressed();
    void aMoveThatBreaksIsRefused();
    void aMoveIsMade();
    void theKeysMoveSteps();
    void deletingWhatOthersUse();
    void aFreeSketchHasADot();
    void theKeysOfTheBar();
    void theMenu();
    void theViewIsReadOnceForEachChange();
};

// SCR-MODEL-02.S1
void TimelineTest::anEmptyPart() {
    App app;
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Empty"})"));
    QApplication::processEvents();
    const auto *empty = app.window.findChild<QLabel *>(u"SCR-MODEL-02.S1"_s);
    QVERIFY(empty->isVisible());
    QCOMPARE(empty->text(), u"No steps yet · Click a plane and press S to sketch"_s);
    QVERIFY(!app.find(u"rollbackBar"_s)->isVisible());
}

// SCR-MODEL-02 I1 and S2: a click rolls back, the later steps fade, and Roll to end builds them again.
void TimelineTest::aClickRollsBack() {
    App app;
    QVERIFY(app.withSteps());
    QVERIFY(!app.find(u"rollToEnd"_s)->isVisible());
    QCOMPARE(app.order(), (QStringList{u"extrude-1"_s, u"push_pull-1"_s}));
    app.step(u"extrude-1"_s)->click();
    QVERIFY(app.settle());
    QCOMPARE(app.marker(), 1);
    QVERIFY(app.isFaded(app.step(u"push_pull-1"_s)) && !app.isFaded(app.step(u"extrude-1"_s)));
    QVERIFY(app.step(u"push_pull-1"_s)->accessibleName().endsWith(u", after the rollback bar"_s));
    QVERIFY(app.find(u"rollToEnd"_s)->isVisible());
    QCOMPARE(app.hint(), u"New steps go here · Roll to end to see the finished part"_s);
    const auto *bar = app.find(u"rollbackBar"_s);
    QVERIFY(bar->x() > app.step(u"extrude-1"_s)->x() && bar->x() < app.step(u"push_pull-1"_s)->x());
    static_cast<QToolButton *>(app.find(u"rollToEnd"_s))->click();
    QVERIFY(app.settle());
    QCOMPARE(app.marker(), 2);
    QVERIFY(!app.isFaded(app.step(u"push_pull-1"_s)));
    QVERIFY(!app.find(u"rollToEnd"_s)->isVisible());
    QVERIFY(app.hint() != u"New steps go here · Roll to end to see the finished part"_s);
}

// R-HIST-008 C6 (#424): the first click of a double-click rolls back; the second opens the step with the bar where it was before.
void TimelineTest::aDoubleClickLeavesTheBar() {
    App app;
    QVERIFY(app.withSteps());
    QVERIFY(runCommand(app.project, "add_plane", R"({"part":"part-1","base":"top","offset":25})"));
    QVERIFY(app.settle());
    const auto twice = [&](const QString &id) {
        const auto at = app.step(id)->rect().center();
        QTest::mouseClick(app.step(id), Qt::LeftButton, {}, at);
        QTest::mouseDClick(app.step(id), Qt::LeftButton, {}, at);
        return app.settle();
    };
    const auto undone = [&] { return app.project.undoStep() ? app.project.undoStep()->command + app.project.undoStep()->name : QString(); };
    const auto before = undone();
    QSignalSpy wanted(&app.timeline(), &Timeline::editWanted);
    QVERIFY(twice(u"push_pull-1"_s));
    QTRY_COMPARE(wanted.size(), 1);
    QCOMPARE(app.marker(), 3);
    QCOMPARE(undone(), before); // nothing is left to undo for it

    // A bar that was put at the step on purpose stays there; before a step that is not built it goes to that step, which can only be changed then.
    app.step(u"extrude-1"_s)->click();
    QVERIFY(app.settle());
    QTest::qWait(QApplication::doubleClickInterval() + 50);
    QCOMPARE(app.marker(), 1);
    QVERIFY(twice(u"extrude-1"_s));
    QTRY_COMPARE(wanted.size(), 2);
    QCOMPARE(app.marker(), 1);
    QTest::qWait(QApplication::doubleClickInterval() + 50);
    QVERIFY(twice(u"push_pull-1"_s));
    QTRY_COMPARE(wanted.size(), 3);
    QCOMPARE(app.marker(), 2);
}

// R-HIST-008: a step made while the part is rolled back goes in at the bar, which stays after it.
void TimelineTest::newStepsGoAtTheBar() {
    App app;
    QVERIFY(app.withSteps());
    app.timeline().rollBackTo(u"extrude-1"_s);
    QVERIFY(app.settle());
    QVERIFY(runCommand(app.project, "add_plane", R"({"part":"part-1","base":"top","offset":25})"));
    QVERIFY(app.settle());
    QCOMPARE(app.order(), (QStringList{u"extrude-1"_s, u"plane-1"_s, u"push_pull-1"_s}));
    QCOMPARE(app.marker(), 2);
    QVERIFY(app.isFaded(app.step(u"push_pull-1"_s)) && !app.isFaded(app.step(u"plane-1"_s)));
}

// SCR-MODEL-02 E3: the bar itself is dragged between the steps.
void TimelineTest::theBarIsDragged() {
    App app;
    QVERIFY(app.withSteps());
    auto *bar = app.find(u"rollbackBar"_s);
    App::drag(bar, App::before(app.step(u"push_pull-1"_s)), false);
    QCOMPARE(app.hint(), u"Release to build up to Extrude 1"_s);
    QVERIFY(app.find(u"insertionMark"_s)->isVisible());
    App::drag(bar, App::before(app.step(u"push_pull-1"_s)));
    QVERIFY(app.settle());
    QCOMPARE(app.marker(), 1);
    QVERIFY(!app.find(u"insertionMark"_s)->isVisible());
}

// R-HIST-009, SCR-MODEL-02 E4: suppress from the menu and with Space; the step is struck through and switched on again.
void TimelineTest::stepsAreSuppressed() {
    App app;
    QVERIFY(app.withSteps());
    std::unique_ptr<QMenu> menu(app.timeline().menu(u"push_pull-1"_s));
    auto *off = menu->findChild<QAction *>(u"suppress"_s);
    QCOMPARE(off->text(), u"Suppress"_s);
    off->trigger();
    QVERIFY(app.settle());
    QVERIFY2(app.history().contains(R"("suppressed":true)"), app.history().constData());
    auto *step = app.step(u"push_pull-1"_s);
    QVERIFY(step->font().strikeOut());
    QVERIFY2(step->toolTip().contains(u"Suppressed · right-click to switch on"_s), qPrintable(step->toolTip()));
    menu.reset(app.timeline().menu(u"push_pull-1"_s));
    QCOMPARE(menu->findChild<QAction *>(u"suppress"_s)->text(), u"Switch on"_s);
    step->setFocus();
    QTest::keyClick(step, Qt::Key_Space);
    QVERIFY(app.settle());
    QVERIFY(!app.history().contains(R"("suppressed":true)"));
    QVERIFY(!app.step(u"push_pull-1"_s)->font().strikeOut());
    app.project.undo(); // one change each
    QVERIFY(app.settle());
    QVERIFY(app.history().contains(R"("suppressed":true)"));
}

// R-HIST-010, SCR-MODEL-02 I5: the mark is red where the step cannot go, the hint names what it needs, and letting go does nothing.
void TimelineTest::aMoveThatBreaksIsRefused() {
    App app;
    QVERIFY(app.withSteps());
    auto *pull = app.step(u"push_pull-1"_s);
    App::drag(pull, App::before(app.step(u"extrude-1"_s)), false);
    const auto *mark = app.find(u"insertionMark"_s);
    QVERIFY(mark->isVisible() && mark->property("refused").toBool());
    QCOMPARE(app.hint(), u"It cannot go here: Push-pull 1 needs a face made by Extrude 1"_s);
    App::drag(pull, App::before(app.step(u"extrude-1"_s)));
    QVERIFY(app.settle());
    QCOMPARE(app.order(), (QStringList{u"extrude-1"_s, u"push_pull-1"_s}));
    QVERIFY(!mark->isVisible());
}

// R-HIST-010: a move that keeps what each step needs is made, as one change.
void TimelineTest::aMoveIsMade() {
    App app;
    QVERIFY(app.withSteps());
    QVERIFY(runCommand(app.project, "add_plane", R"({"part":"part-1","base":"top","offset":25})"));
    QVERIFY(app.settle());
    App::drag(app.step(u"plane-1"_s), App::before(app.step(u"extrude-1"_s)), false);
    QVERIFY(!app.find(u"insertionMark"_s)->property("refused").toBool());
    QCOMPARE(app.hint(), u"Release to move Plane 1 here"_s);
    App::drag(app.step(u"plane-1"_s), App::before(app.step(u"extrude-1"_s)));
    QVERIFY(app.settle());
    QCOMPARE(app.order(), (QStringList{u"plane-1"_s, u"extrude-1"_s, u"push_pull-1"_s}));
    app.project.undo();
    QVERIFY(app.settle());
    QCOMPARE(app.order(), (QStringList{u"extrude-1"_s, u"push_pull-1"_s, u"plane-1"_s}));
}

// SCR-MODEL-02 A1: Left and Right go along the steps, Ctrl/Cmd with them moves one, and a refused move is said in the hint bar.
void TimelineTest::theKeysMoveSteps() {
    App app;
    QVERIFY(app.withSteps());
    QVERIFY(runCommand(app.project, "add_plane", R"({"part":"part-1","base":"top","offset":25})"));
    QVERIFY(app.settle());
    auto *plane = app.step(u"plane-1"_s);
    plane->setFocus();
    QTest::keyClick(plane, Qt::Key_Left);
    QVERIFY(app.step(u"push_pull-1"_s)->hasFocus());
    QTest::keyClick(app.step(u"push_pull-1"_s), Qt::Key_Right);
    QVERIFY(app.step(u"plane-1"_s)->hasFocus());
    QTest::keyClick(app.step(u"plane-1"_s), Qt::Key_Left, Qt::ControlModifier);
    QVERIFY(app.settle());
    QCOMPARE(app.order(), (QStringList{u"extrude-1"_s, u"plane-1"_s, u"push_pull-1"_s}));
    QVERIFY(app.step(u"plane-1"_s)->hasFocus());
    auto *pull = app.step(u"push_pull-1"_s);
    pull->setFocus();
    QTest::keyClick(pull, Qt::Key_Left, Qt::ControlModifier);
    QVERIFY(app.settle());
    QTest::keyClick(app.step(u"push_pull-1"_s), Qt::Key_Left, Qt::ControlModifier); // before the block it needs
    QApplication::processEvents();
    QCOMPARE(app.order(), (QStringList{u"extrude-1"_s, u"push_pull-1"_s, u"plane-1"_s}));
    QVERIFY2(app.hint().contains(u"Push-pull 1 needs a face made by Extrude 1"_s), qPrintable(app.hint()));
}

// SCR-MODEL-02 I7: Delete on a step that another uses asks first; Suppress instead switches it off and deletes nothing.
void TimelineTest::deletingWhatOthersUse() {
    App app;
    QVERIFY(app.withSteps());
    QString asked;
    const auto answer = [&asked](const QString &button) {
        QTimer::singleShot(0, [&asked, button] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            QVERIFY(box && box->objectName() == u"SCR-MODEL-02.I7"_s);
            asked = box->text();
            for (auto *one : box->buttons())
                if (one->text() == button)
                    one->click();
        });
    };
    answer(u"Cancel"_s);
    app.timeline().remove(u"extrude-1"_s);
    QCOMPARE(asked, u"Push-pull 1 uses Extrude 1. Delete it anyway?"_s);
    QVERIFY(app.step(u"extrude-1"_s));
    answer(u"Suppress instead"_s);
    app.timeline().remove(u"extrude-1"_s);
    QVERIFY(app.settle());
    QVERIFY(app.step(u"extrude-1"_s));
    QVERIFY(app.history().contains(R"("suppressed":true)"));
    answer(u"Delete"_s);
    app.timeline().remove(u"extrude-1"_s);
    QVERIFY(app.settle());
    QVERIFY(!app.step(u"extrude-1"_s));
    asked.clear();
    app.timeline().remove(u"push_pull-1"_s); // nothing uses it now: no question
    QVERIFY(app.settle());
    QVERIFY(asked.isEmpty());
    QCOMPARE(app.order(), QStringList());
}

// R-HIST-008, SCR-MODEL-02 E5: a sketch that is partly free has the dot and says so.
void TimelineTest::aFreeSketchHasADot() {
    App app;
    QVERIFY(addBlock(app.project, 1));
    QVERIFY(runCommand(app.project, "add_sketch",
                       R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[10,10]}],"constraints":[]})"));
    QVERIFY(app.settle());
    const auto *sketch = app.step(u"sketch-1"_s);
    QVERIFY(sketch->property("free").toBool());
    QVERIFY2(sketch->toolTip().contains(u"Sketch 1 is partly free"_s), qPrintable(sketch->toolTip()));
    QVERIFY(!app.step(u"extrude-1"_s)->property("free").toBool());
}

// R-HIST-008 TC-3: a rectangle with both sizes but no position, extruded; Right and Space on the bar, then the sketch is locked.
void TimelineTest::theKeysOfTheBar() {
    App app;
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Plate"})"));
    QVERIFY(runCommand(app.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    QVERIFY(runCommand(app.project, "draw_shape", R"({"feature":"sketch-1","shape":"rectangle","points":[[12,7],[52,37]],"values":[40,30]})"));
    QVERIFY(runCommand(app.project, "add_extrude",
                       R"x({"part":"part-1","sketch":"sketch-1","regions":["region(line-1,line-2,line-3,line-4)"],"distance":10})x"));
    QVERIFY(app.settle());
    QVERIFY(app.step(u"sketch-1"_s)->property("free").toBool());
    QVERIFY(app.step(u"extrude-1"_s)->property("free").toBool());
    QVERIFY2(app.step(u"extrude-1"_s)->toolTip().contains(u"Sketch 1 is partly free"_s), qPrintable(app.step(u"extrude-1"_s)->toolTip()));
    auto *sketch = app.step(u"sketch-1"_s);
    sketch->setFocus();
    QTest::keyClick(sketch, Qt::Key_Right);
    auto *extrude = app.step(u"extrude-1"_s);
    QVERIFY(extrude->hasFocus());
    QTest::keyClick(extrude, Qt::Key_Space);
    QVERIFY(app.settle());
    QVERIFY(app.step(u"extrude-1"_s)->font().strikeOut());
    QVERIFY(runCommand(app.project, "lock_position", R"({"feature":"sketch-1","items":[]})"));
    QVERIFY(app.settle());
    QVERIFY(!app.step(u"sketch-1"_s)->property("free").toBool());
    QVERIFY(!app.step(u"extrude-1"_s)->property("free").toBool());
}

// SCR-MODEL-02 E9: the menu of a step, with Only when disabled and saying why.
void TimelineTest::theMenu() {
    App app;
    QVERIFY(app.withSteps());
    std::unique_ptr<QMenu> menu(app.timeline().menu(u"push_pull-1"_s));
    QStringList names;
    for (const auto *action : menu->actions())
        if (!action->isSeparator())
            names << action->text();
    QCOMPARE(names, (QStringList{u"Edit"_s, u"Rename"_s, u"Suppress"_s, u"Only when…"_s, u"Roll back to here"_s, u"Delete"_s}));
    const auto *when = menu->findChild<QAction *>(u"onlyWhen"_s);
    QVERIFY(!when->isEnabled() && !when->toolTip().isEmpty());
    menu.reset(app.timeline().menu(u"extrude-1"_s));
    menu->findChild<QAction *>(u"rollBack"_s)->trigger();
    QVERIFY(app.settle());
    QCOMPARE(app.marker(), 1);
    menu.reset(app.timeline().menu(u"extrude-1"_s));
    menu->findChild<QAction *>(u"rename"_s)->trigger();
    auto *field = app.window.findChild<QLineEdit *>(u"renameStep"_s);
    QVERIFY(field && field->isVisible());
    field->setText(u"Base"_s);
    QTest::keyClick(field, Qt::Key_Return);
    QVERIFY(app.settle());
    QVERIFY2(app.step(u"extrude-1"_s)->text().startsWith(u"Base"_s), qPrintable(app.step(u"extrude-1"_s)->text()));
}

// The window reads the view `history` once for a change, however many places show it (#372): the timeline, the banner of a
// step that is open and the strip of an open sketch share that read.
void TimelineTest::theViewIsReadOnceForEachChange() {
    App app;
    QVERIFY(app.withSteps());
    int before = app.project.historyReads();
    QVERIFY(runCommand(app.project, "rename_feature", R"({"feature":"extrude-1","name":"Base"})"));
    QVERIFY(app.settle());
    QCOMPARE(app.project.historyReads(), before + 1);
    QCOMPARE(app.project.history(), app.project.history()); // the same one until the next change
    QCOMPARE(app.project.historyReads(), before + 1);

    // A step that is open again has its banner, which reads the view too.
    app.window.findChild<StepEdit *>()->opened(u"extrude-1"_s, {});
    const auto *banner = app.window.findChild<EditBanner *>();
    QVERIFY(banner && banner->isVisible());
    before = app.project.historyReads();
    QVERIFY(runCommand(app.project, "rename_feature", R"({"feature":"push_pull-1","name":"Top"})"));
    QVERIFY(app.settle());
    QCOMPARE(app.project.historyReads(), before + 1);
    QCOMPARE(app.project.history()->first().steps.last().name, u"Top"_s);
    QCOMPARE(app.step(u"push_pull-1"_s)->accessibleName().left(3), u"Top"_s);

    app.project.undo(); // and an undo is a change like another
    QVERIFY(app.settle());
    QCOMPARE(app.project.historyReads(), before + 2);
    QCOMPARE(app.project.history()->first().steps.last().name, u"Push-pull 1"_s);
}

QTEST_MAIN(TimelineTest)
#include "timeline_test.moc"
