// Pulling the assembly apart and finding parts that share volume, in the panel of the Assembly workspace (SCR-ASM-02, R-ASM-008,
// R-ASM-009).
#include "assembly_fixture.h"
#include "explode_mode.h"
#include "explode_panel.h"
#include "exploded_view.h"
#include "mate_mode.h"
#include "mate_panel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QSlider>

namespace {

struct Exploding : Assembled {
    ExplodeMode &explode = mode.explode();
    ExplodePanel &panel = explode.panel();

    /** Opens the panel and waits for the order. */
    [[nodiscard]] bool open(const char *tool = "assembly-explode") {
        action(tool).trigger();
        return explode.isInUse() && ordered();
    }
    [[nodiscard]] bool ordered() {
        return QTest::qWaitFor([this] { return explode.isCurrent(); }, 20000);
    }
    [[nodiscard]] bool checked() {
        press();
        return QTest::qWaitFor([this] { return !explode.check().isRunning(); }, 20000);
    }
    void press() { field<QPushButton>("checkInterference").click(); }
    QString button() { return field<QPushButton>("checkInterference").text(); }
    QString state() { return field<QLabel>("interferenceState").text(); }
    QList<OverlapCard *> cards() {
        auto all = panel.findChildren<OverlapCard *>();
        all.removeIf([](const auto *one) { return one->isHidden(); });
        return all;
    }
    QStringList steps() {
        QStringList names;
        for (const auto &step : explode.exploded().steps())
            names << step.name;
        return names;
    }
    /** Where the first body of a placed part is drawn. */
    Vec3 drawn(const QString &path) {
        for (const auto &[id, body] : view.scene().bodies())
            if (QString::fromStdString(id).startsWith(path + u':'))
                return body.at.shift;
        return {1e9, 0, 0};
    }
};

} // namespace

class AssemblyExplodeTest : public QObject {
    Q_OBJECT
private slots:
    void pullsApartAndBack() { // R-ASM-008 C1, C2, C4, C5; SCR-ASM-02 E1, E2, S1
        Exploding app;
        QVERIFY(!app.action("assembly-explode").isEnabled()); // nothing is placed
        app.gantry();
        const auto before = app.project.undoStep()->command;
        QVERIFY(app.open());
        QVERIFY(app.panel.isVisible());
        QCOMPARE(app.steps().size(), 2); // the closed sub-assembly is one step (C7)
        QVERIFY(app.steps().contains(u"Gantry"_s));
        const auto was = app.view.camera().height;
        app.panel.controls().slider().setValue(app.panel.controls().slider().maximum());
        const auto last = app.explode.exploded().steps().last().body == u"inst-3"_s ? u"inst-3/inst-1"_s : u"inst-4"_s;
        const auto at = app.shift(last), drawn = app.drawn(last);
        QVERIFY(std::hypot(drawn.x - at.x, drawn.y - at.y, drawn.z - at.z) > 10);
        if (last.startsWith(u"inst-3"_s)) { // all of it moves together
            const auto post = app.drawn(u"inst-3/inst-2"_s), stands = app.shift(u"inst-3/inst-2"_s);
            QVERIFY(std::hypot(post.x - stands.x - drawn.x + at.x, post.y - stands.y - drawn.y + at.y, post.z - stands.z - drawn.z + at.z) < 1e-6);
        }
        app.panel.controls().slider().setValue(0);
        COMPARE_POINT(app.drawn(last), at.x, at.y, at.z);
        app.explode.escape();
        QVERIFY(!app.panel.isVisible());
        QCOMPARE(app.view.camera().height, was);
        QCOMPARE(app.project.undoStep()->command, before); // nothing was changed
        COMPARE_POINT(app.shift(last), at.x, at.y, at.z);
    }

    void spacePlaysOnlyWhileOpen() { // R-ASM-008 TC-3; SCR-ASM-02 I2
        Exploding app;
        app.gantry();
        app.key(Qt::Key_Space);
        QVERIFY(!app.explode.exploded().isMoving());
        QVERIFY(app.explode.exploded().isTogether());
        QVERIFY(app.open());
        app.key(Qt::Key_Space);
        QVERIFY(app.explode.exploded().isMoving());
        QTRY_COMPARE_WITH_TIMEOUT(app.explode.exploded().share(), 1.0, 10000);
        QTRY_VERIFY(!app.explode.exploded().isMoving());
        QCOMPARE(app.panel.controls().slider().value(), app.panel.controls().slider().maximum());
        app.key(Qt::Key_Space);
        QTRY_VERIFY(app.explode.exploded().share() < 0.9);
        app.key(Qt::Key_Space); // it turns round on its way
        QTRY_COMPARE_WITH_TIMEOUT(app.explode.exploded().share(), 1.0, 10000);
        app.action("assembly-explode").trigger(); // closes it
        QVERIFY(!app.explode.isInUse());
        QVERIFY(app.explode.exploded().isTogether());
        app.key(Qt::Key_Space);
        QVERIFY(!app.explode.exploded().isMoving());
    }

    void opensASubAssemblyAndReorders() { // R-ASM-008 C3, C7
        Exploding app;
        app.gantry();
        QVERIFY(app.open());
        app.work.openGroup(u"inst-3"_s);
        QVERIFY(!app.explode.isCurrent());
        QVERIFY(app.ordered());
        QCOMPARE(app.steps().size(), 3);
        const auto names = app.steps();
        emit app.panel.controls().rowMoved(0, 1);
        QVERIFY(app.ordered());
        QCOMPARE(app.steps(), (QStringList{names[1], names[0], names[2]}));
        app.project.undo();
        QVERIFY(app.ordered());
        QCOMPARE(app.steps(), names);
    }

    void movesNothingWhileOpen() { // a chosen part stays where it stands
        Exploding app;
        app.gantry();
        QVERIFY(app.open());
        app.work.choose({u"inst-4"_s});
        const auto at = app.shift(u"inst-4"_s);
        for (const int key : {Qt::Key_Up, Qt::Key_Right, Qt::Key_PageUp})
            app.key(key);
        COMPARE_POINT(app.shift(u"inst-4"_s), at.x, at.y, at.z);
        app.explode.close();
        app.key(Qt::Key_Up);
        const auto now = app.shift(u"inst-4"_s);
        QVERIFY(std::hypot(now.x - at.x, now.y - at.y, now.z - at.z) > 0);
    }

    void givesWayToAJoint() {
        Exploding app;
        app.gantry();
        QVERIFY(app.open());
        app.action("assembly-joint").trigger();
        QVERIFY(app.mode.mates().panel().isVisible());
        QVERIFY(!app.panel.isVisible());
        app.action("assembly-interference").trigger();
        QVERIFY(!app.mode.mates().panel().isVisible());
        QVERIFY(app.panel.isVisible());
        app.frame.setWorkspace(WorkspaceFrame::Model);
        QVERIFY(!app.panel.isVisible());
    }

    void findsWhatOverlaps() { // R-ASM-009 C1, C2, C4, C7; SCR-ASM-02 S1 to S4, E4, E6, I1, A1
        Exploding app;
        app.put(1, 0, 0);
        app.put(2, 100, 0);
        QVERIFY(app.open("assembly-interference"));
        QCOMPARE(app.button(), u"Check 2 bodies"_s);
        QVERIFY(app.checked());
        QCOMPARE(app.state(), u"✓ 2 bodies checked. 0 overlaps."_s);
        QCOMPARE(app.cards().size(), 1); // the tightest gap
        QVERIFY2(app.cards().first()->accessibleName().endsWith(u" · Plate to Post"_s) || app.cards().first()->accessibleName().endsWith(u" · Post to Plate"_s),
                 qPrintable(app.cards().first()->accessibleName()));
        app.run("move_instances", R"({"instances":["inst-2"],"by":[1,0,0,0,1,0,0,0,1,-90,0,0]})"); // 10 mm into the plate
        QVERIFY2(app.state().startsWith(u"Moved since this check"_s), qPrintable(app.state()));
        QVERIFY(app.checked());
        QCOMPARE(app.state(), u"2 bodies checked. 1 overlap."_s);
        QVERIFY(!app.cards().isEmpty());
        auto *card = app.cards().first();
        QVERIFY2(card->accessibleName().contains(u" overlaps "_s) && card->accessibleName().endsWith(u"cubic millimetres"_s), qPrintable(card->accessibleName()));
        QVERIFY(card->place().size.endsWith(u" mm³"_s));
        const auto before = app.view.camera().height;
        card->click();
        QTRY_VERIFY(app.view.camera().height < before);
        app.project.undo();
        QVERIFY(app.state().startsWith(u"Moved since this check"_s));
    }

    void checksOthersWithOtherOptions() { // R-ASM-009 C5, C6; SCR-ASM-02 E3, E7
        Exploding app;
        app.gantry();
        app.run("set_instance", R"({"instance":"inst-4","mode":"reference"})");
        QVERIFY(app.open());
        QCOMPARE(app.button(), u"Check 3 bodies"_s);
        QVERIFY(app.checked());
        app.panel.findChild<QCheckBox *>()->click();
        QCOMPARE(app.button(), u"Check 2 bodies"_s);
        QVERIFY(app.state().isEmpty()); // what was found is of other bodies
        QVERIFY(app.checked());
        QCOMPARE(app.state(), u"✓ 2 bodies checked. 0 overlaps."_s);
        app.panel.findChild<QComboBox *>()->setCurrentIndex(1);
        QCOMPARE(app.panel.positions(), u"open"_s);
        QVERIFY(app.state().isEmpty());
        QVERIFY(app.checked());
        QCOMPARE(app.state(), u"✓ 2 bodies checked. 0 overlaps."_s);
    }

    void canBeStopped() { // R-ASM-009 C9: beside the window
        Exploding app;
        app.gantry();
        QVERIFY(app.open());
        app.press();
        QVERIFY(app.explode.check().isRunning());
        QCOMPARE(app.button(), u"Stop"_s);
        app.press();
        QVERIFY(!app.explode.check().isRunning());
        QCOMPARE(app.button(), u"Check 3 bodies"_s);
        QVERIFY(app.state().isEmpty());
        QTest::qWait(300);
        QVERIFY(!app.explode.check().found());
    }

    void checksModelWhileNothingIsPlaced() {
        Exploding app;
        app.explode.openCheck();
        QVERIFY(app.field<QLabel>("checksModel").isVisible());
        QCOMPARE(app.button(), u"Check 2 bodies"_s);
        QVERIFY(app.checked());
        QCOMPARE(app.state(), u"2 bodies checked. 1 overlap."_s); // both begin in the origin
    }
};

QTEST_MAIN(AssemblyExplodeTest)
#include "assembly_explode_test.moc"
