// The Hole tool in the window: R-FEAT-016 TC-5 and TC-6, R-FEAT-017 TC-3, R-LIB-016 TC-1, SCR-MODEL-08 E1 to E8, S1 to S4, I1 and I2;
// with the wall charts of R-MACH-004 TC-3, R-MACH-005 TC-3, UXR-MACH-001 V1 and SCR-MACH-03.
#include "viewport_fixture.h"

#include "hole_mode.h"
#include "hole_panel.h"
#include "library_rail.h"
#include "preview_ghost.h"
#include "step_edit.h"
#include "tool_register.h"
#include "value_field.h"
#include "workspace_frame.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPointF>
#include <QPushButton>
#include <QRadioButton>
#include <QToolButton>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

class ViewportHoleTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void sizesComeFromTheLibrary();
    void breaksThroughOrMisses();
    void aFineThreadMayNotPrint();
    void aTapDrillThatComesOutOffersThrough();
    void inchesStartWithUnc();
    void holeWizardStartsWithAThread();
    void ownSizesAreMarked();
    void aSizeOfAnotherStandardIsFound();
    void anOwnDrillAndClosenessComeBack();
    void aRouterBaseAroundAnOpening();
    void aPatternOnAPointAndOff();
    void savedPlacesOnAnEdgeStay();
};

VIEWPORT_INIT_TEST_CASE(ViewportHoleTest)

namespace {

bool answered(const PreviewGhost &ghost) { return ghost.isCurrent() && (ghost.body() || ghost.isFailed()); }

// Waits for the ghost of what was asked last; a modelled thread takes longer than a plain bore.
bool ready(const PreviewGhost &ghost, int within = 20000) {
    QElapsedTimer clock;
    clock.start();
    while (!answered(ghost) && clock.elapsed() < within)
        QTest::qWait(5);
    return answered(ghost);
}

// A block whose corner is in the origin, 40 x 20 and this thick, with the Hole tool on, looking down on it.
struct Tool : Opened {
    explicit Tool(double thickness = 10) : Opened(R"("width":40,"depth":20,"distance":)" + QByteArray::number(thickness)), top(thickness) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(project.waitForRebuild());
        look(StandardView::top, {20, 10, top}, 60, false);
        view.setFocus();
        QTest::keyClick(&view, Qt::Key_H); // I1
        QApplication::processEvents();
    }
    HoleMode &hole() { return *window.findChild<HoleMode *>(); }
    HolePanel &panel() { return hole().panel(); }
    const PreviewGhost &ghost() { return *hole().findChild<PreviewGhost *>(); }
    template <typename Widget> Widget &part(const char *clause) {
        auto *row = panel().findChild<QWidget *>(QLatin1StringView(clause));
        if (!row)
            qFatal("no part %s", clause);
        return *row->findChild<Widget *>();
    }
    void choose(QComboBox &list, const QString &data) {
        list.setCurrentIndex(list.findData(data));
        QApplication::processEvents();
    }
    void type(QLineEdit &line, const QString &text) {
        line.setFocus();
        line.selectAll();
        QTest::keyClicks(&line, text);
        QApplication::processEvents();
    }
    void clickTop(double x, double y) {
        click(seen({x, y, top}));
        QApplication::processEvents();
    }
    bool hasStep(const QString &id) {
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                if (feature.id == id)
                    return true;
        return false;
    }
    double top;
};

} // namespace

// R-FEAT-016 TC-5: an M3 counterbore, then M4 fills in the bore of 4.5 and its head; Custom frees the diameter for 4.6 (C2, C7, A1).
void ViewportHoleTest::sizesComeFromTheLibrary() {
    Tool on;
    QVERIFY(on.hole().isOn());
    QVERIFY(!on.panel().patterns().isVisibleTo(&on.panel())); // no router bases on the shelves of this project (R-LIB-016 C2)
    QCOMPARE(*on.hole().hint(), u"Click a face, a sketch point or a round edge"_s); // S1
    on.panel().setKind(u"counterbore"_s);
    QCOMPARE(on.panel().size(), u"M3"_s);
    auto &size = on.part<QComboBox>("SCR-MODEL-08.E2");
    QVERIFY(size.isEditable()); // searched by typing (A1)
    on.choose(size, u"M4"_s);
    auto &diameter = on.panel().sizeField(u"diameter"_s);
    QCOMPARE(diameter.formula(), u"4.5 mm"_s);
    QCOMPARE(on.panel().sizeField(u"head"_s).formula(), u"8 mm"_s); // the counterbore of the table for an M4 socket head
    QVERIFY(diameter.line()->isEnabled()); // may be typed over (C7)

    on.panel().setKind(u"tapped"_s); // I2: the screw stays
    QCOMPARE(on.panel().size(), u"M4"_s);
    on.panel().setKind(u"insert"_s);
    QCOMPARE(on.panel().size(), u"insert-M4"_s);
    on.panel().setKind(u"counterbore"_s);
    QCOMPARE(on.panel().size(), u"M4"_s);

    on.choose(size, u"custom"_s);
    QVERIFY(diameter.line()->isEnabled());
    on.type(*diameter.line(), u"4.6"_s);
    QCOMPARE(diameter.liveFormula(), u"4.6"_s);
    QCOMPARE(on.panel().arguments()[u"diameter"_s].toString(), u"4.6"_s);
}

// R-FEAT-016 TC-6: 12 deep in a 10 mm plate is amber and can be added (S3); a hole beside the plate is red and cannot (S2, C8).
void ViewportHoleTest::breaksThroughOrMisses() {
    Tool on;
    on.clickTop(20, 10);
    QCOMPARE(on.panel().positions().size(), 1);
    QVERIFY(std::abs(on.panel().positions().front().x() - 20) < 0.5 && std::abs(on.panel().positions().front().y() - 10) < 0.5);
    on.choose(on.part<QComboBox>("SCR-MODEL-08.E4"), u"depth"_s);
    on.type(*on.panel().depthField().line(), u"12"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QCOMPARE(on.ghost().check(), u"Breaks through the other side."_s);
    QCOMPARE(on.panel().warning(), u"Breaks through the other side."_s);
    QVERIFY(on.panel().findChild<QLabel *>(u"holeWarning"_s)->isVisible());
    QVERIFY(on.panel().isAcceptable());

    // Another position on the same face makes a second hole of the same step; then X takes it off the plate.
    on.clickTop(30, 10);
    QCOMPARE(on.panel().positions().size(), 2);
    auto &x = *on.panel().findChild<QWidget *>(u"SCR-MODEL-08.E5"_s)->findChildren<QDoubleSpinBox *>().front();
    x.setValue(60);
    QApplication::processEvents();
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY2(on.ghost().reason().startsWith(u"This hole misses the part."_s), qPrintable(on.ghost().reason()));
    QVERIFY(on.panel().problem().startsWith(u"This hole misses the part."_s));
    QVERIFY(!on.panel().isAcceptable());
    QTest::keyClick(on.panel().depthField().line(), Qt::Key_Return); // Enter does nothing while the ghost is red
    QApplication::processEvents();
    QVERIFY(!on.hasStep(u"hole-1"_s));

    x.setValue(30);
    QApplication::processEvents();
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.panel().isAcceptable());
    on.panel().findChild<QPushButton *>(u"holeOk"_s)->click();
    QVERIFY(on.project.waitForRebuild());
    QApplication::processEvents();
    QVERIFY(on.hasStep(u"hole-1"_s));
    QVERIFY(!on.hole().isOn());
}

// R-FEAT-017 TC-3: with a printer of a 0.4 mm nozzle, a modelled M3 thread is amber (S4) and an M8 thread is not (C5).
void ViewportHoleTest::aFineThreadMayNotPrint() {
    Tool on(20);
    QVERIFY(runCommand(on.project, "set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"nozzle":0.4}}})"));
    QApplication::processEvents();
    on.panel().setKind(u"tapped"_s);
    auto &thread = on.part<QComboBox>("SCR-MODEL-08.E6");
    QCOMPARE(thread.currentData().toString(), u"shown"_s); // Shown only is the default
    on.clickTop(20, 10); // in a narrow window the panel comes over the view only now
    QVERIFY(thread.isVisible()); // E6: Tapped only
    on.choose(thread, u"modelled"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QCOMPARE(on.panel().warning(), u"This thread may not print: use a heat-set insert."_s);

    on.choose(on.part<QComboBox>("SCR-MODEL-08.E2"), u"M8"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QCOMPARE(on.panel().warning(), QString());
    on.panel().setKind(u"simple"_s);
    QVERIFY(!thread.isVisible());
}

// R-MACH-004 TC-3 (C6), SCR-MACH-03 E5 and S1: an M5 thread 10 deep in a plate of 12 mm needs a drill of 12.4 mm: a through hole
// is on offer, and one click takes it.
void ViewportHoleTest::aTapDrillThatComesOutOffersThrough() {
    Tool on(12);
    on.panel().setKind(u"tapped"_s);
    on.choose(on.part<QComboBox>("SCR-MODEL-08.E2"), u"M5"_s);
    auto &way = on.part<QComboBox>("SCR-MODEL-08.E4");
    on.choose(way, u"depth"_s);
    on.type(*on.panel().depthField().line(), u"10"_s);
    on.clickTop(20, 10);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QCOMPARE(on.panel().result(), u"Tap drill 4.2 mm, 12.4 mm deep"_s);
    QCOMPARE(on.panel().warning(), u"The drill comes out the other side."_s);
    auto &offer = *on.panel().findChild<QPushButton *>(u"holeMakeThrough"_s);
    QVERIFY(offer.isVisible());
    QVERIFY(on.panel().isAcceptable()); // a warning, no refusal

    on.type(*on.panel().depthField().line(), u"8"_s); // 10.4 mm and the point of the drill leave 0.3 mm
    QTRY_COMPARE(on.panel().warning(), u"The drill leaves less than 1 mm below it."_s);
    QVERIFY(offer.isVisible());

    offer.click();
    QApplication::processEvents();
    QCOMPARE(way.currentData().toString(), u"through"_s);
    QVERIFY(ready(on.ghost()));
    QCOMPARE(on.panel().warning(), QString());
    QVERIFY(!offer.isVisible());
    QCOMPARE(on.panel().result(), u"Tap drill 4.2 mm, through"_s);
}

// R-MACH-004 TC-3 (C7): a project in inches lists UNC first, one in millimetres metric screws.
void ViewportHoleTest::inchesStartWithUnc() {
    Tool on;
    auto &standard = on.part<QComboBox>("SCR-MACH-03.E2");
    QCOMPARE(standard.currentData().toString(), u"metric"_s);
    on.panel().findChild<QPushButton *>(u"holeCancel"_s)->click();
    QApplication::processEvents();
    QVERIFY(runCommand(on.project, "set_units", R"({"units":"in_decimals"})"));
    QApplication::processEvents();
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_H);
    QApplication::processEvents();
    QVERIFY(on.hole().isOn());
    QCOMPARE(standard.currentData().toString(), u"unc"_s);
    auto &screw = on.part<QComboBox>("SCR-MODEL-08.E2");
    QCOMPARE(on.panel().size(), u"#10"_s);
    QCOMPARE(screw.currentText(), u"#10-24"_s);
    on.panel().setKind(u"simple"_s); // its clearance is a numbered drill
    const auto closeness = on.panel().findChild<QWidget *>(u"SCR-MACH-03.E6"_s)->findChildren<QRadioButton *>();
    QCOMPARE(closeness.size(), 3);
    QCOMPARE(closeness[1]->text(), u"Normal \u00B7 #2 (0.221 in)"_s);
    on.panel().setKind(u"tapped"_s);
    on.choose(screw, u"1/4"_s);
    QCOMPARE(screw.currentText(), u"1/4-20"_s);
    on.choose(on.part<QComboBox>("SCR-MODEL-08.E4"), u"depth"_s); // half an inch
    QVERIFY2(on.panel().result().startsWith(u"Tap drill #7 (0.201 in), 0.65"_s), qPrintable(on.panel().result()));
    on.choose(standard, u"unf"_s); // the same screw with its fine thread
    QCOMPARE(on.panel().size(), u"1/4-28"_s);
    QVERIFY2(on.panel().result().startsWith(u"Tap drill #3 (0.213 in)"_s), qPrintable(on.panel().result()));
}

// SCR-MACH-03 I1: the button of a machining project opens the same panel, with a thread.
void ViewportHoleTest::holeWizardStartsWithAThread() {
    Tool on;
    on.panel().findChild<QPushButton *>(u"holeCancel"_s)->click();
    QApplication::processEvents();
    on.window.tools().start(u"hole_wizard"_s);
    QApplication::processEvents();
    QCOMPARE(on.window.tools().active(), u"hole_wizard"_s);
    QVERIFY(on.hole().isOn());
    QCOMPARE(on.panel().kind(), u"tapped"_s);
    on.clickTop(20, 10);
    QCOMPARE(on.panel().positions().size(), 1);
    on.panel().findChild<QPushButton *>(u"holeOk"_s)->click();
    QVERIFY(on.project.waitForRebuild());
    QVERIFY(!on.hole().isOn());
    QCOMPARE(on.project.parts().first().features.last().type, u"hole"_s);
}

// R-MACH-005 TC-3 (C7), UXR-MACH-001 V1: a value says its standard; 12 typed over the 11 of the table is marked and has a way back.
void ViewportHoleTest::ownSizesAreMarked() {
    Tool on(20);
    on.panel().setKind(u"counterbore"_s);
    on.choose(on.part<QComboBox>("SCR-MODEL-08.E2"), u"M6"_s);
    on.clickTop(20, 10);
    auto &head = on.panel().sizeField(u"head"_s);
    auto &own = *on.panel().findChild<QLabel *>(u"holeOwn"_s);
    QCOMPARE(head.formula(), u"11 mm"_s);
    QCOMPARE(on.panel().result(), u"Hole 6.6 mm, head 11 mm, 6 mm deep"_s);
    QCOMPARE(on.panel().sizeField(u"diameter"_s).toolTip(), u"ISO 273, normal"_s); // C1
    QVERIFY(!head.toolTip().isEmpty() && !on.panel().sizeField(u"headDepth"_s).toolTip().isEmpty());
    QVERIFY(!own.isVisible());
    QVERIFY(!on.panel().arguments().contains(u"head"_s));

    on.type(*head.line(), u"12"_s);
    QVERIFY(own.isVisible());
    QVERIFY2(own.text().startsWith(u"own size"_s) && own.text().contains(u"11 mm"_s), qPrintable(own.text())); // C2
    QCOMPARE(on.panel().arguments()[u"head"_s].toString(), u"12"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));

    on.panel().findChild<QPushButton *>(u"holeBack"_s)->click();
    QApplication::processEvents();
    QCOMPARE(head.formula(), u"11 mm"_s);
    QVERIFY(!own.isVisible());
    QVERIFY(!on.panel().arguments().contains(u"head"_s));
}

// SCR-MACH-03 E3: #10-32 typed among the metric sizes is found with its standard; a word that no size has goes back to the size there was.
void ViewportHoleTest::aSizeOfAnotherStandardIsFound() {
    Tool on;
    auto &line = *on.part<QComboBox>("SCR-MODEL-08.E2").lineEdit();
    on.type(line, u"#10-32"_s);
    QTest::keyClick(&line, Qt::Key_Tab);
    QApplication::processEvents();
    QCOMPARE(on.panel().size(), u"#10-32"_s);
    QCOMPARE(on.part<QComboBox>("SCR-MACH-03.E2").currentData().toString(), u"unf"_s);
    on.type(line, u"nothing"_s);
    QTest::keyClick(&line, Qt::Key_Tab);
    QApplication::processEvents();
    QCOMPARE(on.panel().size(), u"#10-32"_s);
    QVERIFY(line.text().startsWith(u"#10-32"_s));
}

// R-HIST-013: a saved hole opens with its own drill and its closeness; a drill that does not suit the next thread is refused with the
// reason (R-MACH-004 C5).
void ViewportHoleTest::anOwnDrillAndClosenessComeBack() {
    Tool on(20);
    on.panel().setKind(u"tapped"_s);
    on.choose(on.part<QComboBox>("SCR-MODEL-08.E2"), u"M5"_s);
    on.type(*on.panel().sizeField(u"diameter"_s).line(), u"4.3"_s);
    on.clickTop(20, 10);
    QVERIFY(ready(on.ghost()));
    on.panel().findChild<QPushButton *>(u"holeOk"_s)->click();
    QVERIFY(on.project.waitForRebuild());
    auto &edit = *on.window.findChild<WorkspaceFrame *>()->modes().find<StepEdit>();
    edit.edit(u"hole-1"_s);
    QVERIFY(on.hole().isOn());
    QCOMPARE(on.panel().size(), u"M5"_s);
    QCOMPARE(on.panel().arguments()[u"diameter"_s].toString(), u"4.3"_s);
    QVERIFY(on.panel().findChild<QLabel *>(u"holeOwn"_s)->isVisible());
    on.choose(on.part<QComboBox>("SCR-MODEL-08.E2"), u"M6"_s);
    on.panel().findChild<QPushButton *>(u"holeOk"_s)->click();
    QTRY_VERIFY2(on.panel().problem().contains(u"4.917"_s), qPrintable(on.panel().problem()));

    on.panel().setKind(u"simple"_s); // a clearance hole does not keep the drill of a thread
    QVERIFY(!on.panel().arguments().contains(u"diameter"_s));
    auto closeness = on.panel().findChild<QWidget *>(u"SCR-MACH-03.E6"_s)->findChildren<QRadioButton *>();
    QCOMPARE(closeness.size(), 3);
    QVERIFY(closeness[1]->isChecked());
    QVERIFY2(closeness[2]->text().contains(u"7 mm"_s), qPrintable(closeness[2]->text()));
    closeness[2]->click();
    QCOMPARE(on.panel().sizeField(u"diameter"_s).formula(), u"7 mm"_s);
    on.panel().findChild<QPushButton *>(u"holeOk"_s)->click();
    QVERIFY(on.project.waitForRebuild());
    edit.edit(u"hole-1"_s);
    QCOMPARE(on.panel().arguments()[u"closeness"_s].toString(), u"loose"_s);
    QCOMPARE(on.panel().sizeField(u"diameter"_s).formula(), u"7 mm"_s);
}

namespace {

// A table top of 300 x 300 x 20 with a round bit opening of 60 mm in its middle, the Hole tool on, looking down on it.
struct TableTop : Opened {
    TableTop() : Opened(R"("width":300,"depth":300,"distance":20)") {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(runCommand(project, "set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"));
        QVERIFY(runCommand(project, "add_hole", R"({"part":"part-1","face":{"feature":"extrude-1",)"
                                                R"("path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"kind":"simple",)"
                                                R"("size":"custom","diameter":60,"through":true,"positions":[{"x":150,"y":150}]})"));
        QVERIFY(project.waitForRebuild());
        QTRY_VERIFY_WITH_TIMEOUT(rail().parts() && !rail().isReading(), 20000);
        look(StandardView::top, {150, 150, 20}, 320, false);
        start();
    }
    void start() {
        view.setFocus();
        QTest::keyClick(&view, Qt::Key_H);
        QApplication::processEvents();
        QVERIFY(hole().isOn());
    }
    LibraryRail &rail() { return *window.findChild<LibraryRail *>(); }
    HoleMode &hole() { return *window.findChild<HoleMode *>(); }
    HolePanel &panel() { return hole().panel(); }
    const PreviewGhost &ghost() { return *hole().findChild<PreviewGhost *>(); }
    QComboBox &patterns() { return panel().patterns(); }
    void choose(const QString &base) {
        const int found = patterns().findData(base);
        QVERIFY2(found > 0, qPrintable(base));
        patterns().setCurrentIndex(found);
        QApplication::processEvents();
    }
    void clickTop(double x, double y) {
        click(seen({x, y, 20}));
        QApplication::processEvents();
    }
    void add() {
        panel().findChild<QPushButton *>(u"holeOk"_s)->click();
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
        QVERIFY(!hole().isOn());
    }
    QJsonObject settings(const QString &step) {
        const auto text = project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, step}}).toJson());
        return QJsonDocument::fromJson(text.value_or(QByteArray())).object()["settings"_L1].toObject();
    }
    // The middles of the round edges on the top, as the body has them after the rebuild, without the opening's own.
    QList<QPointF> holesOnTop(const QPointF &opening) {
        QList<QPointF> found;
        for (int edge = 0; edge < 200; ++edge) {
            const auto text = project.query(u"hole_place"_s, QJsonDocument(QJsonObject{{u"body"_s, u"extrude-1"_s}, {u"edge"_s, edge}}).toJson());
            const auto place = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
            const QPointF at(place["x"_L1].toDouble(), place["y"_L1].toDouble());
            const bool top = place["face"_L1].toObject()["path"_L1].toString().endsWith("/end"_L1);
            if (top && std::hypot(at.x() - opening.x(), at.y() - opening.y()) > 1 && !found.contains(at))
                found << at;
        }
        return found;
    }
};

} // namespace

// R-LIB-016 TC-1: a listed base with four holes on a circle of 5 1/2 in, chosen in the Hole tool; a click on the edge of the bit
// opening puts four holes on a circle of 139.7 mm about it (C1, C2), which move with the opening.
void ViewportHoleTest::aRouterBaseAroundAnOpening() {
    TableTop on;
    QVERIFY(on.patterns().isVisibleTo(&on.panel()));
    QCOMPARE(on.patterns().currentIndex(), 0); // None
    QCOMPARE(on.patterns().findData(u"router-plate-kreg-prs4038"_s), -1); // a plate that is bought undrilled has no pattern
    on.choose(u"router-base-milwaukee"_s);
    QCOMPARE(on.panel().size(), u"#8"_s); // its screw
    QCOMPARE(on.panel().arguments()["through"_L1].toBool(), true);
    QCOMPARE(*on.hole().hint(), u"Click the edge of the round opening, or a point on the face"_s);
    on.clickTop(180, 150); // the edge of the opening
    QCOMPARE(on.panel().positions().size(), 1);
    QCOMPARE(on.panel().places().size(), 4);
    on.clickTop(150, 180); // the same edge again adds nothing
    QCOMPARE(on.panel().places().size(), 4);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.add();

    auto holes = on.holesOnTop({150, 150});
    QCOMPARE(holes.size(), 4);
    for (const auto &at : holes)
        QVERIFY2(std::abs(2 * std::hypot(at.x() - 150, at.y() - 150) - 139.7) <= 0.01, qPrintable(QString::number(at.x())));

    QVERIFY(runCommand(on.project, "edit_hole", R"({"feature":"hole-1","positions":[{"x":160,"y":145}]})"));
    QVERIFY(on.project.waitForRebuild());
    holes = on.holesOnTop({160, 145});
    QCOMPARE(holes.size(), 4);
    for (const auto &at : holes)
        QVERIFY(std::abs(2 * std::hypot(at.x() - 160, at.y() - 145) - 139.7) <= 0.01);
}

// C2: about a point of the face the pattern goes by X and Y, which stay free; None makes it the one hole again. The three holes of
// Porter-Cable stand the same way round a point as round an edge.
void ViewportHoleTest::aPatternOnAPointAndOff() {
    TableTop on;
    on.choose(u"router-base-porter-cable-690"_s);
    on.clickTop(150, 60);
    QCOMPARE(on.panel().positions().size(), 1);
    QCOMPARE(on.panel().places().size(), 3);
    auto *x = on.panel().findChild<QWidget *>(u"SCR-MODEL-08.E5"_s)->findChildren<QDoubleSpinBox *>().front();
    QVERIFY(x->isVisibleTo(&on.panel()));
    on.patterns().setCurrentIndex(0);
    QCOMPARE(on.panel().places().size(), 1);
    on.choose(u"router-base-porter-cable-690"_s);
    QList<QPointF> about;
    const auto middle = on.panel().positions().front();
    for (const auto &place : on.panel().places())
        about << QPointF(place["x"_L1].toDouble(), place["y"_L1].toDouble()) - middle;
    emit on.panel().clearWanted();
    on.clickTop(180, 150);
    QVERIFY(!x->isVisibleTo(&on.panel())); // it follows the edge
    QCOMPARE(on.panel().places().size(), 3);
    on.add();
    const auto holes = on.holesOnTop({150, 150});
    QCOMPARE(holes.size(), 3);
    for (const auto &at : about)
        QVERIFY(std::ranges::any_of(holes, [&](const QPointF &hole) { return std::hypot(hole.x() - 150 - at.x(), hole.y() - 150 - at.y()) < 0.01; }));
}

// R-HIST-013: a step whose holes follow a round edge opens and closes again with its places as they were.
void ViewportHoleTest::savedPlacesOnAnEdgeStay() {
    TableTop on;
    on.choose(u"router-base-milwaukee"_s);
    on.clickTop(180, 150);
    on.add();
    const auto before = on.settings(u"hole-2"_s)["positions"_L1].toArray();
    QCOMPARE(before.size(), 4);
    on.window.findChild<WorkspaceFrame *>()->modes().find<StepEdit>()->edit(u"hole-2"_s);
    QVERIFY(on.hole().isOn());
    QCOMPARE(on.patterns().currentIndex(), 0); // its holes are places now
    QCOMPARE(on.panel().places().size(), 4);
    on.choose(u"router-base-porter-cable-690"_s); // a pattern is for what is clicked from now on
    QCOMPARE(on.panel().places().size(), 4);
    on.panel().setSize(u"M5"_s);
    on.add();
    QCOMPARE(on.settings(u"hole-2"_s)["positions"_L1].toArray(), before);
    QCOMPARE(on.settings(u"hole-2"_s)["size"_L1].toString(), u"M5"_s);
}

QTEST_MAIN(ViewportHoleTest)
#include "viewport_hole_test.moc"
