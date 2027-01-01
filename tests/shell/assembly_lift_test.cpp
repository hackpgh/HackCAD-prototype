// Spring and lift hardware in the Assembly workspace: the panel of a lift mechanism, what opens it, and the warnings in the list of joints
// (DLG-MOTION-06, R-MOT-015).
#include "assembly_fixture.h"
#include "assembly_tree.h"
#include "library_rail.h"
#include "lift_checks.h"
#include "lift_mode.h"
#include "lift_panel.h"
#include "lift_parts.h"
#include "mate_mode.h"
#include "position_mode.h"
#include "sentence_button.h"

#include <QAccessible>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QtTest>

#include <memory>

namespace {

/** What was read out, the last one last. */
QStringList g_said;
void hear(QAccessibleEvent *event) {
    if (event->type() == QAccessible::Announcement)
        g_said << static_cast<QAccessibleAnnouncementEvent *>(event)->message();
}

/** The top of a coffee table on a pair of mechanisms, in inches, and the library read. */
struct Table : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    AssemblyMode &mode = *frame.modes().find<AssemblyMode>();
    LiftMode &lifts = mode.lifts();
    LiftPanel &panel = lifts.panel();
    QListWidget &joints = *window.findChild<QListWidget *>(u"mate-rows"_s);

    explicit Table(double pounds, bool pair = true) : Opened("", {1700, 1000}) {
        [&] {
            auto &rail = *window.findChild<LibraryRail *>();
            rail.readLibrary();
            QVERIFY(QTest::qWaitFor([&] { return !rail.isReading(); }, 20000));
            QVERIFY2(lift_parts::table(project, pounds, pair), qPrintable(project.problem()));
            frame.setWorkspace(WorkspaceFrame::Assembly);
            settleLayout();
            QVERIFY(settled());
        }();
    }
    /** Waits until the weights belong to the parts as they are now. */
    bool settled() {
        return QTest::qWaitFor([this] { return mode.checks().isCurrent(); }, 20000);
    }
    template <typename Widget> Widget &field(const char *name) { return *panel.findChild<Widget *>(QLatin1StringView(name)); }
    QString text(const char *name) {
        const auto &label = field<QLabel>(name);
        return label.isVisible() ? label.text() : QString();
    }
    QString result() { return text("liftResult"); }
    int mates() { return int(mode.work().mates().mates.size()); }
    QStringList warnings() {
        QStringList found;
        for (int i = 0; i < joints.count(); ++i)
            if (joints.item(i)->data(Qt::AccessibleTextRole).toString().startsWith(u"Warning"))
                found << joints.item(i)->text();
        return found;
    }
};

} // namespace

class AssemblyLiftTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QAccessible::setActive(true); }
    void init() { g_said.clear(); }

    // TC-4; DLG-MOTION-06 E1, E2, E3, S1, S2, A1: another thickness changes the result while the panel stays open, and the suggestion is one click.
    void followsThePanelAndReplacesTheMechanism() {
        Table app(10.2);
        const auto was = QAccessible::installUpdateHandler(hear);
        app.lifts.open(u"inst-2"_s);
        QVERIFY(app.panel.isVisible());
        QCOMPARE(app.result(), u"Too light"_s);
        QCOMPARE(app.text("liftLifted"), u"Weight of Lift panel"_s);
        QCOMPARE(app.text("liftNumbers"), u"10.2 lb · range 14 to 22 lb"_s);
        QCOMPARE(app.text("liftWords"), u"Lift panel is lighter than the spring range, so it would rise a little on its own."_s);
        QVERIFY(app.text("liftMechanism").contains(u"2 in use, range for 2"_s));
        QCOMPARE(app.warnings(), QStringList{u"Lift-top mechanism, spring assist\nToo light · range 14 to 22 lb"_s});
        QVERIFY2(app.text("liftCounted").startsWith(u"Lift panel: 10.2 lb"), qPrintable(app.text("liftCounted")));
        QVERIFY2(app.text("liftCaution").contains(u"stand") && app.text("liftExample").contains(u"made up"), qPrintable(app.text("liftCaution"))); // beside the result
        QVERIFY2(app.text("liftNotes").contains(u"example", Qt::CaseInsensitive) && app.text("liftNotes").contains(u"stand"), qPrintable(app.text("liftNotes")));

        QVERIFY(lift_parts::thick(app.project, lift_parts::THICK * 14 / 10.2));
        QVERIFY(!app.mode.checks().isCurrent()); // the old result counts no longer
        QCOMPARE(app.result(), u"Working out the weight…"_s);
        QVERIFY(app.text("liftWords").isEmpty() && !app.field<QWidget>("liftReplace").isVisible());
        QVERIFY(rebuilt(app.project));
        QElapsedTimer since;
        since.start();
        QVERIFY(app.settled());
        const auto took = since.elapsed();
        qInfo("%lld ms after the rebuild", took);
        QVERIFY(took < 200);
        QCOMPARE(app.result(), u"Good match"_s);
        QCOMPARE(app.text("liftNumbers"), u"14 lb · range 14 to 22 lb"_s);
        QVERIFY(!app.field<QWidget>("liftReplace").isVisible() && app.warnings().isEmpty());

        QVERIFY(lift_parts::thick(app.project, lift_parts::THICK) && rebuilt(app.project) && app.settled());
        QCOMPARE(app.result(), u"Too light"_s);
        QCOMPARE(app.warnings().size(), 1);
        auto &replace = app.field<SentenceButton>("liftReplace");
        QCOMPARE(replace.text(), u"Use Lift-top mechanism, light-duty (its range includes 10.2 lb)"_s);
        const int mates = app.mates();
        replace.click();
        QVERIFY(rebuilt(app.project) && app.settled());
        QVERIFY(app.panel.isVisible());
        QCOMPARE(app.result(), u"Good match"_s);
        QCOMPARE(app.text("liftNumbers"), u"10.2 lb · range 8 to 14 lb"_s);
        QCOMPARE(app.mates(), mates);
        QVERIFY(app.warnings().isEmpty());
        QAccessible::installUpdateHandler(was);
        QCOMPARE(g_said.size(), 4);
        QVERIFY(g_said[0].startsWith(u"Too light") && g_said[1] == u"Good match" && g_said[2] == g_said[0] && g_said[3] == g_said[1]);

        app.project.undo(); // one step
        QVERIFY(rebuilt(app.project) && app.settled());
        QCOMPARE(app.text("liftNumbers"), u"10.2 lb · range 14 to 22 lb"_s);
    }

    // C6: with the panel closed the list of joints says so, and leads back to it.
    void warnsInTheListOfJoints() {
        Table app(16);
        QVERIFY(app.warnings().isEmpty());
        QVERIFY(lift_parts::thick(app.project, 2 * lift_parts::THICK) && rebuilt(app.project) && app.settled());
        QVERIFY(!app.panel.isVisible());
        QCOMPARE(app.warnings(), QStringList{u"Lift-top mechanism, spring assist\nToo heavy · range 14 to 22 lb"_s});
        QCOMPARE(app.joints.item(0)->data(Qt::AccessibleTextRole).toString(), u"Warning, Lift-top mechanism, spring assist, Too heavy"_s);
        QVERIFY(app.joints.item(0)->toolTip().contains(u"may fall"));
        const int mates = app.mates();
        app.joints.setCurrentRow(0);
        QTest::keyClick(&app.joints, Qt::Key_Delete); // a warning is nothing that can be taken away
        QCOMPARE(app.mates(), mates);
        QCOMPARE(app.warnings().size(), 1);
        QTest::mouseClick(app.joints.viewport(), Qt::LeftButton, {}, app.joints.visualItemRect(app.joints.item(0)).center());
        QTRY_VERIFY(app.panel.isVisible());
        QCOMPARE(app.result(), u"Too heavy"_s);
        QVERIFY(!app.field<QWidget>("liftReplace").isVisible());
        QVERIFY(!app.text("liftNote").isEmpty()); // which range to look for
    }

    // S4, C7: no colour and no number while the weight of a part is not known; a typed weight counts at once.
    void asksForAMaterialOrAWeight() {
        Table app(0);
        QVERIFY(lift_parts::cut(app.project) && rebuilt(app.project) && app.settled());
        app.lifts.open(u"inst-5"_s);
        QCOMPARE(app.result(), u"Weight unknown"_s);
        QCOMPARE(app.text("liftNumbers"), u"Weight unknown · range 14 to 22 lb"_s);
        QCOMPARE(app.text("liftWords"), u"Set a material for Lift panel."_s);
        QCOMPARE(app.field<QComboBox>("liftPart").currentText(), u"Lift panel"_s);
        app.field<QDoubleSpinBox>("liftWeight").setValue(18);
        app.field<QPushButton>("liftSet").click();
        QVERIFY(app.settled());
        QCOMPARE(app.result(), u"Good match"_s);
        QCOMPARE(app.text("liftNumbers"), u"18 lb · range 14 to 22 lb"_s);
        app.field<QDoubleSpinBox>("liftWeight").setValue(0);
        app.field<QPushButton>("liftSet").click();
        QVERIFY(app.settled());
        QCOMPARE(app.result(), u"Weight unknown"_s);
    }

    // One where the maker counts two does not pass.
    void saysThatOneIsMissing() {
        Table app(18, false);
        app.lifts.open(u"inst-2"_s);
        QCOMPARE(app.result(), u"Not clear"_s);
        QVERIFY2(app.text("liftMechanism").contains(u"1 in use, range for 2"_s), qPrintable(app.text("liftMechanism")));
        QVERIFY(app.text("liftWords").contains(u"Put in the one that is missing"));
        QCOMPARE(app.text("liftNumbers"), u"Range 14 to 22 lb"_s);
        QCOMPARE(app.warnings().size(), 1);
    }

    // I1: it opens for a mechanism that is inserted and from the menu of one, not for other parts, and not over another panel.
    void opensForAnInsertedMechanism() {
        Table app(10.2);
        QVERIFY(app.mode.place({{u"file"_s, lift_parts::shelf(u"gt2-belt-clamp"_s)[u"file"_s]}}));
        QVERIFY(rebuilt(app.project) && app.settled());
        QTest::qWait(50);
        QVERIFY(!app.panel.isVisible());
        QVERIFY(app.mode.place(lift_parts::shelf(u"lift-top-mechanism"_s)));
        QTRY_VERIFY_WITH_TIMEOUT(app.panel.isVisible(), 20000);
        app.project.undo(); // it goes, and the panel with it
        QTRY_VERIFY(!app.panel.isVisible());

        app.mode.position().open();
        QVERIFY(app.mode.position().isInUse());
        QVERIFY(app.mode.place(lift_parts::shelf(u"lift-top-mechanism"_s)));
        QVERIFY(rebuilt(app.project) && app.settled());
        QTest::qWait(50);
        QVERIFY(!app.panel.isVisible() && app.mode.position().isInUse());

        const auto entry = [&](const QString &path) {
            app.mode.work().choose({path});
            const std::unique_ptr<QMenu> menu(app.window.findChild<AssemblyTree *>()->menu());
            for (auto *action : menu->actions())
                if (action->objectName() == u"lift-check"_s) {
                    action->trigger();
                    return true;
                }
            return false;
        };
        QVERIFY(!entry(u"inst-1"_s));
        QVERIFY(entry(u"inst-2"_s));
        QVERIFY(app.panel.isVisible() && !app.mode.position().isInUse()); // one panel at a time
        app.mode.mates().openForChosen();
        QVERIFY(!app.panel.isVisible());
    }
};

QTEST_MAIN(AssemblyLiftTest)
#include "assembly_lift_test.moc"
