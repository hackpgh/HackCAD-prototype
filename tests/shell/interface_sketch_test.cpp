// The interface sketch of a joint in the window: from the menu of the joint to the shape on one part and its cut in the other, the named fits,
// and what does not fit (R-SKT-045 TC-3, TC-5, SCR-SKETCH-08).
#include "assembly_fixture.h"
#include "assembly_mode.h"
#include "assembly_work.h"
#include "dialogs.h"
#include "fit_panel.h"
#include "interface_mode.h"
#include "interface_panel.h"
#include "mate_rows.h"
#include "sketch_links.h"
#include "sketch_mode.h"
#include "step_edit.h"
#include "value_field.h"

#include <QAction>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cmath>
#include <functional>
#include <memory>
#include <numbers>

using namespace Qt::StringLiterals;

namespace {

/** The volume of a round pin or bore. */
double round(double radius, double depth) { return std::numbers::pi * radius * radius * depth; }

// Base (60 x 40 x 20 mm) with Lid of any thickness on it, held by the fixed joint "Corner", and Assembly shown.
struct Boxed : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    InterfaceMode &mode = *frame.modes().find<InterfaceMode>();
    InterfacePanel &panel = mode.panel();
    double thickness;

    explicit Boxed(double lid) : Opened("", {1700, 1000}), thickness(lid) {
        [&] {
            run("set_units", R"({"units":"mm"})");
            addBlock(project, 1, R"("width":60,"depth":40,"distance":20)");
            addBlock(project, 2, R"("width":60,"depth":40,"distance":)" + QByteArray::number(lid));
            run("rename_part", R"({"part":"part-1","name":"Base"})");
            run("rename_part", R"({"part":"part-2","name":"Lid"})");
            run("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"slip":0.2,"press":0}}})");
            run("insert_instance", R"({"part":"part-1"})");
            run("insert_instance", R"({"part":"part-2","at":[1,0,0,0,1,0,0,0,1,0,0,20]})");
            run("add_mate", R"({"type":"fastened","name":"Corner","still":)" + face(1, "end") + R"(,"moving":)" + face(2, "start") + "}");
            QVERIFY(rebuilt(project));
            frame.setWorkspace(WorkspaceFrame::Assembly);
            settleLayout();
        }();
    }
    void run(const char *command, const QByteArray &args) { QVERIFY2(runCommand(project, command, args), qPrintable(project.problem())); }
    static QByteArray face(int part, const char *side) {
        const auto step = "extrude-" + QByteArray::number(part);
        return R"({"place":"inst-)" + QByteArray::number(part) + R"(","on":"face","name":{"feature":")" + step + R"(","path":")" + step +
               "/region(line-1,line-2,line-3,line-4)/" + side + R"("}})";
    }
    template <typename Widget> Widget &field(const char *name) { return *panel.findChild<Widget *>(QLatin1StringView(name)); }
    // The control in a row of the panel, whose name is on the row.
    template <typename Widget> Widget &in(const char *clause) { return *field<QWidget>(clause).template findChild<Widget *>(); }
    QPushButton &ok() { return field<QPushButton>("interfaceOk"); }
    QLineEdit &line(const char *name) { return *field<ValueField>(name).line(); }
    // Chooses "Interface sketch" in the menu of the joint.
    void open() {
        frame.setWorkspace(WorkspaceFrame::Assembly);
        settleLayout();
        auto &rows = *window.findChild<MateRows *>();
        rows.rows().setCurrentRow(0);
        const std::unique_ptr<QMenu> menu(rows.menu());
        auto *entry = menu->findChild<QAction *>(u"SCR-SKETCH-08.E1"_s);
        QVERIFY(entry);
        QString why;
        const auto told = QObject::connect(&mode, &InterfaceMode::refused, &mode, [&](const QString &reason) { why = reason; });
        entry->trigger();
        QObject::disconnect(told);
        QCOMPARE(why, QString());
        QVERIFY(frame.sketchMode().sketch());
        QVERIFY(panel.isVisible());
    }
    void circle(double radius) {
        const auto sketch = frame.sketchMode().sketch()->id;
        run("draw_shape", R"({"feature":")" + sketch.toUtf8() + R"(","automatic":false,"shape":"circle","points":[[0,0],[)" + QByteArray::number(radius) + ",0]]}");
    }
    void type(const char *name, const QString &text) {
        auto &into = line(name);
        into.setFocus();
        into.selectAll();
        QTest::keyClicks(&into, text);
    }
    void choose(const QString &fit) {
        auto &fits = in<QComboBox>("SCR-SKETCH-08.E4");
        fits.setCurrentIndex(fits.findData(fit));
    }
    bool isReady() {
        return QTest::qWaitFor([this] { return mode.ghost().isCurrent() && ok().isEnabled(); }, 20000);
    }
    double volume(const char *body) {
        const auto *found = view.scene().find(body);
        return found ? volumeOf(*found) : 0;
    }
    // Whether the pin stands on Base and the bore in Lid is that much larger, as far as triangles tell.
    bool stands(double pin, double depth, double gap) {
        frame.setWorkspace(WorkspaceFrame::Model); // where the bodies of all parts are on screen
        if (!rebuilt(project))
            return false;
        const double base = volume("extrude-1") - 60 * 40 * 20, lid = 60 * 40 * thickness - volume("extrude-2");
        const double wanted = round(pin, depth), cut = round(pin + gap, depth + gap);
        const bool fits = std::abs(base - wanted) < 0.02 * wanted && std::abs(lid - cut) < 0.02 * cut;
        if (!fits)
            qInfo("pin %g for %g, cut %g for %g", base, wanted, lid, cut);
        return fits;
    }
    QByteArray step() {
        return project.query(u"interface"_s, R"({"mate":"mate-1"})").value_or(QByteArray());
    }
};

} // namespace

class InterfaceSketchTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void theNamedFits();
    void itDoesNotFit();
    void finishAddsBothAndTheTimelineOpensIt();
    void cancelLeavesNothing();
    void asksBeforeALinkedInterfaceGoesWithItsJoint();
};

VIEWPORT_INIT_TEST_CASE(InterfaceSketchTest)

// R-SKT-045 TC-3: 0.2, 0 and 0.35 per side, and the cut follows each.
void InterfaceSketchTest::theNamedFits() {
    Boxed on(20);
    on.open();
    on.circle(5);
    on.type("SCR-SKETCH-08.E5", u"5"_s);
    on.choose(u"slip"_s);
    QCOMPARE(on.line("interfaceGap").text(), u"0.2 mm"_s);
    QVERIFY2(on.panel.section().text().startsWith(u"0.2 mm per side"_s), qPrintable(on.panel.section().text()));
    QVERIFY(on.isReady());
    on.ok().click();
    QTRY_VERIFY(!on.mode.isInUse());
    QCOMPARE(on.frame.workspace(), WorkspaceFrame::Assembly);
    QVERIFY(on.stands(5, 5, 0.2));

    on.open();
    QCOMPARE(on.line("interfaceGap").text(), u"0.2 mm"_s);
    on.choose(u"press"_s);
    QCOMPARE(on.line("interfaceGap").text(), u"0 mm"_s);
    QVERIFY(on.isReady());
    on.ok().click();
    QTRY_VERIFY(!on.mode.isInUse());
    QVERIFY(on.stands(5, 5, 0));

    on.open();
    on.type("interfaceGap", u"0.35"_s);
    QVERIFY(on.panel.section().text().startsWith(u"0.35 mm per side"_s));
    QVERIFY(on.isReady());
    QTest::keyClick(&on.line("interfaceGap"), Qt::Key_Return);
    QTRY_VERIFY(!on.mode.isInUse());
    QVERIFY(on.stands(5, 5, 0.35));
    on.open();
    QCOMPARE(on.line("interfaceGap").text(), u"0.35 mm"_s);
}

// R-SKT-045 TC-5: OK waits for a shape; a cut through the lid is refused with its reason, and neither part changes.
void InterfaceSketchTest::itDoesNotFit() {
    Boxed on(2);
    on.open();
    QVERIFY(!on.ok().isEnabled());
    QCOMPARE(on.panel.warning(), u"Draw the shape of the join"_s);
    QCOMPARE(on.in<QComboBox>("SCR-SKETCH-08.E2").accessibleName(), u"Adds it: Base"_s);
    QCOMPARE(on.in<QLabel>("SCR-SKETCH-08.E3").text(), u"Lid"_s);
    on.type("SCR-SKETCH-08.E5", u"3"_s);
    on.circle(5);
    QTRY_VERIFY2(on.panel.problem().startsWith(u"The cut goes through Lid, which is only 2 mm thick."_s), qPrintable(on.panel.problem()));
    QVERIFY(on.mode.ghost().isFailed());
    QVERIFY(!on.ok().isEnabled());
    const auto before = on.step();
    on.ok().click();
    QTest::keyClick(&on.line("SCR-SKETCH-08.E5"), Qt::Key_Return);
    QVERIFY(on.mode.isInUse());
    QCOMPARE(on.step(), before);
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.volume("extrude-1"), 48000.0);
    QCOMPARE(on.volume("extrude-2"), 4800.0);

    // Finish sketch does not get round it, and the arrows do: the thick part is cut, and the lid has the shape.
    on.frame.sketchMode().finish();
    QTRY_VERIFY(!on.frame.sketchMode().sketch() && on.mode.ghost().isCurrent());
    QCoreApplication::processEvents();
    QVERIFY(on.mode.isInUse());
    QCOMPARE(on.volume("extrude-2"), 4800.0);
    on.field<QToolButton>("interfaceSwap").click();
    QCOMPARE(on.in<QLabel>("SCR-SKETCH-08.E3").text(), u"Base"_s);
    QVERIFY(on.isReady());
    QCOMPARE(on.panel.problem(), QString());
    on.ok().click();
    QTRY_VERIFY(!on.mode.isInUse());
    on.frame.setWorkspace(WorkspaceFrame::Model);
    QVERIFY(rebuilt(on.project));
    QVERIFY(on.volume("extrude-1") < 47800 && on.volume("extrude-2") > 5000);
}

// SCR-SKETCH-08.I2: Finish sketch adds both sides as one undo step, and a step in the timeline opens the panel again.
void InterfaceSketchTest::finishAddsBothAndTheTimelineOpensIt() {
    Boxed on(20);
    on.open();
    on.type("SCR-SKETCH-08.E5", u"5"_s);
    on.circle(5);
    on.frame.sketchMode().finish();
    QTRY_VERIFY(!on.mode.isInUse());
    QVERIFY(on.stands(5, 5, 0.2));
    on.frame.setWorkspace(WorkspaceFrame::Model);
    on.frame.modes().find<StepEdit>()->edit(u"interface-2"_s);
    QTRY_VERIFY(on.mode.isInUse());
    QCOMPARE(on.line("SCR-SKETCH-08.E5").text(), u"5 mm"_s);
    on.field<QPushButton>("interfaceCancel").click();
    QVERIFY(!on.mode.isInUse());
    on.project.undo();
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.volume("extrude-1"), 48000.0);
    QCOMPARE(on.volume("extrude-2"), 48000.0);
}

// Cancel takes the sketch back that the menu made, and Assembly is shown again.
void InterfaceSketchTest::cancelLeavesNothing() {
    Boxed on(20);
    const auto before = on.step();
    on.open();
    on.circle(5);
    on.field<QPushButton>("interfaceCancel").click();
    QVERIFY(!on.mode.isInUse());
    QCOMPARE(on.step(), before);
    QCOMPARE(on.frame.workspace(), WorkspaceFrame::Assembly);
    on.open(); // and an empty one goes by itself
    on.frame.sketchMode().finish();
    QTRY_VERIFY(!on.mode.isInUse());
    QCOMPARE(on.step(), before);
}

// R-SKT-044 C5: another part is linked to the sketch of the joint, which goes with the joint and with a part of it in the assembly.
void InterfaceSketchTest::asksBeforeALinkedInterfaceGoesWithItsJoint() {
    Boxed on(20);
    on.open();
    on.circle(5);
    on.type("SCR-SKETCH-08.E5", u"5"_s);
    QVERIFY(on.isReady());
    on.ok().click();
    QTRY_VERIFY(!on.mode.isInUse());
    const auto sketch = QJsonDocument::fromJson(on.step()).object()[u"sketch"].toString();
    addBlock(on.project, 3, R"("width":60,"depth":40,"distance":20)");
    on.run("copy_sketch", R"({"linked":true,"from":")" + sketch.toUtf8() +
                              R"(","part":"part-3","attachment":{"face":{"feature":"extrude-3","path":"extrude-3/region(line-1,line-2,line-3,line-4)/end"}}})");
    const auto copy = on.project.parts().last().features.last().id;
    QVERIFY(linkOf(on.project, copy));
    on.frame.setWorkspace(WorkspaceFrame::Assembly);
    settleLayout();
    auto &rows = *on.window.findChild<MateRows *>();
    auto &work = on.frame.modes().find<AssemblyMode>()->work();
    const auto byRow = [&] {
        rows.rows().setCurrentRow(0);
        QTest::keyClick(&rows.rows(), Qt::Key_Delete);
    };
    const auto byPart = [&] {
        work.choose({u"inst-2"_s});
        work.remove();
    };
    for (const auto &remove : {std::function<void()>(byRow), std::function<void()>(byPart)}) {
        Answers cancel({u"Cancel"_s});
        remove();
        QCOMPARE(cancel.asked, QStringList{u"SCR-SKETCH-06.S4"_s});
        QVERIFY2(cancel.said.first().startsWith(u"1 part links to a sketch that is deleted with "_s), qPrintable(cancel.said.first()));
        QVERIFY(linkOf(on.project, copy));
    }
    Answers yes({u"Unlink all and delete"_s});
    byRow();
    QVERIFY(yes.allUsed());
    QVERIFY(!linkOf(on.project, copy));
    QVERIFY(!on.project.parts().last().features.isEmpty());
    on.project.undo();
    QVERIFY(linkOf(on.project, copy));
}

QTEST_MAIN(InterfaceSketchTest)
#include "interface_sketch_test.moc"
