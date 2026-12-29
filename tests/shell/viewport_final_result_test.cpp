// The finished part while a sketch is open (R-HIST-016 TC-1 to TC-3, R-HIST-017 TC-1, SCR-MODEL-04 E3, E6, S3 to S5, I3). The
// specification's Shell is not built yet: a pocket cut by a second sketch into the bottom of the block takes its place, which fails once
// the block is too narrow to reach it. A probe of the core makes the pocket slow; the pauses are those of the requirements.
#include "../core/eval_fixtures.h"

#include "final_result.h"
#include "sketch_mode.h"
#include "sketch_pace.h"
#include "used_by.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QApplication>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineF>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <limits>
#include <optional>
#include <thread>

using namespace Qt::StringLiterals;

class ViewportFinalResultTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void atThisStepShowsThePartBeforeTheSketchIsUsed();
    void theModelIsRebuiltWhenThePointerRests();
    void theOldOutlineStaysDashed();
    void aLargePartIsRebuiltWhenLetGo();
};

VIEWPORT_INIT_TEST_CASE(ViewportFinalResultTest)

namespace {

QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }

// The four lines of a rectangle from (x, y), `width` along x and `height` along y.
QByteArray rectangle(double x, double y, double width, double height) {
    const QByteArray corners[] = {"[" + number(x) + "," + number(y) + "]", "[" + number(x + width) + "," + number(y) + "]",
                                  "[" + number(x + width) + "," + number(y + height) + "]", "[" + number(x) + "," + number(y + height) + "]"};
    QByteArray all;
    for (int i = 0; i < 4; ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" + corners[i] +
               R"(,"end":)" + corners[(i + 1) % 4] + "}";
    return all;
}

// The rules that keep a rectangle closed and square.
const QByteArray SQUARE = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},)"
                          R"({"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},)"
                          R"({"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},)"
                          R"({"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},)"
                          R"({"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"h-2","type":"horizontal","refs":[{"entity":"line-3"}]},)"
                          R"({"id":"v-1","type":"vertical","refs":[{"entity":"line-2"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-4"}]})";

// A block of 90 x 60 x 70 mm, Extrude 1 of Sketch 1, whose width w-1 and depth w-2 are rules; Sketch 2 of 30 x 20 mm at (20, 15),
// its height a rule, cuts a pocket of 5 mm into its bottom, Extrude 2. Sketches are seen from above, 4 pixels to the millimetre.
struct Toaster : Opened {
    Toaster() : Opened("") {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        runCommand(project, "create_part", R"({"name":"Toaster"})");
        sketch(rectangle(0, 0, 90, 60), SQUARE + R"(,{"id":"k-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[0,0]},)"
                                                 R"({"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":90},)"
                                                 R"({"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":60})");
        extrude("sketch-1", 70);
        sketch(rectangle(20, 15, 30, 20), SQUARE + R"(,{"id":"w-3","type":"length","refs":[{"entity":"line-2"}],"value":20})");
        extrude("sketch-2", 5, true);
        if (!rebuilt(project))
            qWarning("the toaster was not built");
    }
    void sketch(const QByteArray &entities, const QByteArray &constraints) {
        QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[)" + constraints + "]}"),
                 qPrintable(project.problem()));
    }
    void extrude(const char *sketch, double distance, bool cut = false) {
        const auto text = project.query(u"sketch"_s, R"({"sketch":")" + QByteArray(sketch) + "\"}");
        const auto regions = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1].toArray();
        QVERIFY(!regions.isEmpty());
        QVERIFY2(runCommand(project, "add_extrude", R"({"part":"part-1","sketch":")" + QByteArray(sketch) + R"(","regions":[")" +
                                                        regions[0]["name"_L1].toString().toUtf8() + R"("],)" +
                                                        (cut ? R"("operation":"cut",)" : "") + R"("distance":)" + number(distance) + "}"),
                 qPrintable(project.problem()));
    }
    void open(const QString &sketch) {
        mode().open(sketch);
        QTRY_VERIFY(!view.isMoving()); // to the sketch, then from above
        view.setCamera({{45, 30, 0}, 0, 90, view.height() / 4.0, false});
    }
    void rule(const char *rule, double value) {
        QVERIFY2(runCommand(project, "change_rule", R"({"feature":"sketch-1","rule":")" + QByteArray(rule) + R"(","value":)" + number(value) + "}"),
                 qPrintable(project.problem()));
    }

    SketchMode &mode() { return window.findChild<WorkspaceFrame *>()->sketchMode(); }
    FinalResult &result() { return *window.findChild<FinalResult *>(); }
    SketchPace &pace() { return *window.findChild<SketchPace *>(); }
    QAbstractButton &button(const QString &name) { return *window.findChild<QAbstractButton *>(name); }
    QString hint() const { return window.findChild<QLabel *>(u"hint"_s)->text(); }
    QPointF at(double x, double y) { return seen(mode().sketch()->place.at({x, y})); }
    // Where the first corner of Sketch 2 is now.
    double cornerX() {
        for (const auto &entity : mode().sketch()->entities)
            if (entity["id"_L1].toString() == u"line-1")
                return entity["start"_L1][0].toDouble();
        return std::numeric_limits<double>::quiet_NaN();
    }
    // How wide the block is shown, along x.
    double width() {
        const auto *body = view.scene().find("extrude-1");
        return body ? std::round(double(body->bounds.high.x - body->bounds.low.x) * 1000) / 1000 : 0;
    }
    double pressed = 20;
    // Presses the first corner of Sketch 2, where it is.
    QElapsedTimer sinceMove; ///< Started just before the last move was sent.
    void press() {
        pressed = std::round(cornerX());
        mouse(QEvent::MouseButtonPress, at(pressed, 15), Qt::LeftButton, Qt::LeftButton);
    }
    // Moves it to x in steps of 1 mm, `apart` milliseconds apart, and checks that each move is drawn at once (R-HIST-016 C4), once the
    // pointer is far enough from where it was pressed for a drag.
    void moveTo(double x, int apart) {
        const double from = std::round(cornerX());
        const int steps = int(std::abs(x - from));
        for (int i = 1; i <= steps; ++i) {
            const double there = from + (x > from ? i : -i);
            sinceMove.start(); // before the move reaches SketchPace, so the wait it starts is never measured short
            mouse(QEvent::MouseMove, at(there, 15), Qt::NoButton, Qt::LeftButton);
            const bool drags = QLineF(at(there, 15), at(pressed, 15)).length() >= QApplication::startDragDistance();
            QVERIFY2(!drags || std::abs(cornerX() - there) < 0.5, qPrintable(u"the corner is at %1, not %2"_s.arg(cornerX()).arg(there)));
            if (apart > 0)
                QTest::qWait(apart);
        }
    }
    void release() { mouse(QEvent::MouseButtonRelease, at(cornerX(), 15), Qt::LeftButton, Qt::NoButton); }
};

// The pocket takes this long to build, in milliseconds, whenever it is built.
struct SlowPocket {
    std::atomic<int> milliseconds;
    evals::Probed probe;
    explicit SlowPocket(int ms)
        : milliseconds(ms), probe([this](const eval::Step &step) -> std::optional<kernel::Failure> {
              if (step.id == "extrude-2")
                  std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds.load()));
              return {};
          }) {}
};

// How many rebuilds of a change have reached the screen.
struct Rebuilds {
    int count = 0;
    explicit Rebuilds(Project &project) { QObject::connect(&project, &Project::rebuilt, &project, [this] { ++count; }); }
};

} // namespace

// R-HIST-016 TC-1 (C1, C2; SCR-MODEL-04 E3, S5): Sketch 1 opens on the finished part with the switch at Result; At this step shows the
// part before Extrude 1, which is none, and the rollback stays; opened again, Result. A sketch nothing is built on has no switch.
void ViewportFinalResultTest::atThisStepShowsThePartBeforeTheSketchIsUsed() {
    Toaster on;
    const auto history = on.project.query(u"history"_s);
    on.open(u"sketch-1"_s);
    QTRY_VERIFY(on.button(u"atThisStep"_s).isVisible());
    QVERIFY(on.button(u"finalResult"_s).isChecked());
    QVERIFY(on.result().showsResult());
    QCOMPARE(on.width(), 90.0);

    on.button(u"atThisStep"_s).click();
    QVERIFY(!on.result().showsResult());
    QTRY_VERIFY(on.view.scene().bodies().empty());     // nothing is built before Extrude 1
    QVERIFY(on.view.bodies().find("extrude-1"));       // the model itself is as it was
    QCOMPARE(on.project.query(u"history"_s), history); // the rollback did not move (C2)

    on.mode().finish();
    QTRY_COMPARE(on.width(), 90.0); // the whole model again
    on.open(u"sketch-1"_s);
    QTRY_VERIFY(on.button(u"atThisStep"_s).isVisible());
    QVERIFY(on.button(u"finalResult"_s).isChecked()); // Result at each opening (C1)
    QCOMPARE(on.width(), 90.0);
    on.mode().finish();

    on.open(u"sketch-2"_s); // the block, without the pocket
    QTRY_VERIFY(on.button(u"atThisStep"_s).isVisible());
    on.button(u"atThisStep"_s).click();
    QTRY_COMPARE(on.width(), 90.0);
    on.button(u"finalResult"_s).click();
    QVERIFY(on.result().showsResult());
    on.mode().finish();

    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})")); // sketch-3
    on.open(u"sketch-3"_s);
    QTRY_VERIFY(on.mode().sketch());
    QVERIFY(!on.button(u"atThisStep"_s).isVisible()); // nothing is built on it (E3)
}

// R-HIST-016 TC-2 (C3, C4; I3): the pocket takes 60 ms. Moves 10 ms apart rebuild nothing; 150 ms after the pointer rests the model is
// rebuilt, again when it is let go, and at once for a typed value: three rebuilds. Every move is drawn at once.
void ViewportFinalResultTest::theModelIsRebuiltWhenThePointerRests() {
    Toaster on;
    const SlowPocket slow(60);
    on.open(u"sketch-2"_s);
    QTRY_VERIFY(on.button(u"atThisStep"_s).isVisible());
    std::optional<qint64> requestedAfter;
    connect(&on.pace(), &SketchPace::requested, &on.pace(), [&] {
        if (!requestedAfter)
            requestedAfter = on.sinceMove.elapsed();
    });
    const Rebuilds rebuilds(on.project);

    on.press();
    on.moveTo(10, 10);
    QCOMPARE(on.pace().requests(), 0); // not while it moves
    QVERIFY(on.project.rebuildWaits());
    QTRY_COMPARE_WITH_TIMEOUT(on.pace().requests(), 1, 20000);
    QTest::qWait(400);
    QCOMPARE(on.pace().requests(), 1); // once, however long it rests
    QCOMPARE(SketchPace::PAUSE, 150);  // the wait itself; a busy computer may notice its end later
    QVERIFY(requestedAfter);
    QVERIFY2(*requestedAfter >= 140, qPrintable(QString::number(*requestedAfter))); // 150 ms after the last move
    QTRY_COMPARE(rebuilds.count, 1);
    on.moveTo(4, 10);
    QCOMPARE(on.pace().requests(), 1);
    on.release();
    QCOMPARE(on.pace().requests(), 2); // when it is let go, at once
    QVERIFY(!on.project.rebuildWaits());
    QTRY_COMPARE(rebuilds.count, 2);
    QVERIFY(std::abs(on.cornerX() - 4) < 0.5);

    QVERIFY(runCommand(on.project, "change_rule", R"({"feature":"sketch-2","rule":"w-3","value":25})")); // a typed value
    QVERIFY(!on.project.rebuildWaits()); // asked for at once
    QTRY_COMPARE(rebuilds.count, 3);
    QCOMPARE(on.pace().requests(), 2);
}

// R-HIST-016 TC-3 (C5, C6; E6, S3): the block 120 mm wide shows the outline of the 90 mm one dashed; only 3 mm deep the pocket fails,
// and the 120 mm block stays on the screen with the chip of the pocket red. At this step hides the outline; Finish ends it.
void ViewportFinalResultTest::theOldOutlineStaysDashed() {
    Toaster on;
    on.open(u"sketch-1"_s);
    QTRY_VERIFY(on.button(u"atThisStep"_s).isVisible());
    QVERIFY(on.result().outline().empty());

    on.rule("w-1", 120);
    QVERIFY(rebuilt(on.project));
    QTRY_COMPARE(on.width(), 120.0);
    const auto atNinety = [](const std::vector<render::Vec3> &line) {
        return !line.empty() && std::ranges::all_of(line, [](const render::Vec3 &point) { return std::abs(point.x - 90) < 1e-3; });
    };
    QVERIFY(std::ranges::any_of(on.result().outline(), atNinety)); // the old side
    QVERIFY(on.result().isShown());

    on.rule("w-2", 3);
    QVERIFY(rebuilt(on.project));
    auto &strip = *on.window.findChild<UsedByStrip *>();
    const auto chips = strip.chips();
    const auto pocket = std::ranges::find(chips, u"extrude-2"_s, &UsedByChip::step);
    QVERIFY(pocket != chips.end());
    QTRY_COMPARE((*pocket)->state(), UsedByChip::State::Failed);
    QCOMPARE(on.width(), 120.0); // the last good block stays (C6)
    QVERIFY(on.result().isShown());

    on.button(u"atThisStep"_s).click();
    QVERIFY(!on.result().isShown()); // S5
    on.button(u"finalResult"_s).click();
    QVERIFY(on.result().isShown());

    on.project.undo();
    QVERIFY(rebuilt(on.project));
    on.mode().finish();
    QTRY_VERIFY(on.result().outline().empty());
    QVERIFY(!on.result().isShown());
}

// R-HIST-017 TC-1: rebuilds of 1100 and 1200 ms make the sketch wait for the pointer to be let go, with a hint; two of 300 ms bring the
// pauses back. Opening the sketch again starts with pauses. Each rebuild puts the pocket where no test of this file had it before, as
// the core keeps the shapes it built and would not build it again.
void ViewportFinalResultTest::aLargePartIsRebuiltWhenLetGo() {
    Toaster on;
    SlowPocket slow(1100);
    on.open(u"sketch-2"_s);
    QTRY_VERIFY(on.button(u"atThisStep"_s).isVisible());
    const Rebuilds rebuilds(on.project);
    const auto large = u"Large part: it rebuilds when you let go"_s;

    on.press();
    on.moveTo(15, 5);
    QTRY_COMPARE(on.pace().requests(), 1); // the first pause starts a rebuild
    QVERIFY(!on.hint().contains(large));
    QTRY_COMPARE_WITH_TIMEOUT(rebuilds.count, 1, 10000);
    QVERIFY(on.pace().isOnRelease());
    QTRY_VERIFY(on.hint().contains(large)); // C2
    slow.milliseconds = 1200;
    on.moveTo(9, 5);
    QTest::qWait(400);
    QCOMPARE(on.pace().requests(), 1); // C3
    on.release();
    QCOMPARE(on.pace().requests(), 2);
    QTRY_COMPARE_WITH_TIMEOUT(rebuilds.count, 2, 10000);

    slow.milliseconds = 300;
    for (int drag = 0; drag < 2; ++drag) {
        QVERIFY(on.pace().isOnRelease());
        on.press();
        on.moveTo(drag ? 12 : 6, 5);
        QTest::qWait(400);
        QCOMPARE(on.pace().requests(), 2 + drag); // no rebuild at a pause
        on.release();
        QCOMPARE(on.pace().requests(), 3 + drag);
        QTRY_COMPARE_WITH_TIMEOUT(rebuilds.count, 3 + drag, 10000);
    }
    QVERIFY(!on.pace().isOnRelease()); // C4
    QTRY_VERIFY(!on.hint().contains(large));
    on.press();
    on.moveTo(16, 5);
    QTRY_COMPARE(on.pace().requests(), 5); // a pause rebuilds again
    on.release();
    QTRY_COMPARE_WITH_TIMEOUT(rebuilds.count, 5, 10000);
    QCOMPARE(on.pace().requests(), 5); // nothing moved since the pause

    slow.milliseconds = 1100; // large again, then the sketch opens anew
    on.press();
    on.moveTo(7, 5);
    on.release();
    QTRY_VERIFY_WITH_TIMEOUT(on.pace().isOnRelease(), 10000);
    on.mode().finish();
    on.open(u"sketch-2"_s);
    QTRY_VERIFY(on.mode().sketch());
    QVERIFY(!on.pace().isOnRelease()); // C4: each opening starts with pauses
}

QTEST_MAIN(ViewportFinalResultTest)
#include "viewport_final_result_test.moc"
