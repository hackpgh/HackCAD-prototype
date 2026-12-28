// The tool Inlay in the window: the shape, the stocks, the fits with their numbers, the bit and its corners, and what is refused
// (R-WOOD-015 TC-4, SCR-WOOD-07).
#include "bit_picture.h"
#include "decoration_table.h"
#include "drawing_fields.h"
#include "inlay_mode.h"
#include "inlay_panel.h"
#include "preview_ghost.h"
#include "theme.h"
#include "value_field.h"
#include "viewport_fixture.h"

#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>

class ViewportInlayTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void fitsBitAndPreview();
    void anOpenShapeIsRefused();
    void aBitThatDoesNotReach();
    void aPocketThroughThePanel();
    void withoutAStock();
    void theStepOpensAgain();
    void aDroppedDrawing();
    void inMillimetres();
};

VIEWPORT_INIT_TEST_CASE(ViewportInlayTest)

namespace {

using namespace decoration_table;

struct Inlaying : Table {
    using Table::Table;

    InlayMode &mode() const { return *window.findChild<InlayMode *>(); }
    InlayPanel &panel() const { return mode().panel(); }
    bool hasMaple(double thick = 3.175) { return run(project, u"use_stock"_s, {{u"stock"_s, maple(thick)}, {u"project"_s, true}}); }
    void start() {
        window.tools().start(u"inlay"_s);
        settleLayout();
    }
    // The ghost of what the panel has now.
    bool shown() const {
        return QTest::qWaitFor([this] { return mode().shownGhost().isCurrent() && (mode().shownGhost().body() || mode().shownGhost().isFailed()); }, 30000);
    }
    QPushButton &ok() const { return *panel().findChild<QPushButton *>(u"inlayOk"_s); }
    QString text(const QString &name) const {
        const auto *label = panel().findChild<QLabel *>(name);
        return label->isVisible() ? label->text() : QString();
    }
    QStringList stocks() const {
        QStringList names;
        for (int i = 0; i < panel().stockBox().count(); ++i)
            names << panel().stockBox().itemText(i);
        return names;
    }
    QString problem() const { return text(u"inlayProblem"_s); }
    QString warning() const { return text(u"inlayWarning"_s); }
    QStringList steps() const {
        QStringList names;
        for (const auto &feature : project.parts().first().features)
            names << feature.name;
        return names;
    }
};

} // namespace

// trace: R-WOOD-015.TC-4, C8
void ViewportInlayTest::fitsBitAndPreview() {
    Inlaying on;
    QVERIFY(on.hasMaple());
    QVERIFY2(on.draw(star(152.4)), qPrintable(on.project.problem()));
    on.start();
    QCOMPARE(on.window.tools().active(), u"inlay"_s);
    QCOMPARE(on.hint(), u"Click a closed shape of a sketch, or drop an SVG or DXF file on a face"_s);
    QVERIFY(!on.ok().isEnabled());
    on.click(on.seen(100, 100));
    QCOMPARE(on.mode().sketch(), u"sketch-1"_s);
    QVERIFY(!on.mode().region().isEmpty() && !on.mode().face().isEmpty());

    QCOMPARE(on.panel().fitButton(u"tight"_s).text(), u"Tight (glue-in) · 0.002 in"_s);
    QCOMPARE(on.panel().fitButton(u"standard"_s).text(), u"Standard · 0.005 in"_s);
    QCOMPARE(on.panel().fitButton(u"loose"_s).text(), u"Loose · 0.010 in"_s);
    QCOMPARE(on.panel().fitButton(u"standard"_s).accessibleName(), u"Standard, 0.005 in smaller per side"_s); // A1
    QVERIFY(on.panel().fitButton(u"standard"_s).isChecked());
    QCOMPARE(on.panel().stockBox().currentText(), u"Maple 1/8 in"_s);

    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY(on.ok().isEnabled());
    QCOMPARE(on.hint(), u"OK makes the pocket and the insert in one step"_s);
    QCOMPARE(on.panel().depth().line()->text(), u"1/8 in"_s);
    QCOMPARE(on.panel().radius(), u"1/16 in"_s);
    settleLayout();
    QVERIFY(isWholeIn(on.panel()));
    auto *radius = on.panel().findChild<QWidget *>(u"SCR-WOOD-07.E4"_s);
    QVERIFY(radius && !on.panel().picture().isVisible());
    QEnterEvent enter({5, 5}, {5, 5}, radius->mapToGlobal(QPointF(5, 5)));
    QApplication::sendEvent(radius, &enter);
    QVERIFY(on.panel().picture().isVisible());
    QVERIFY(on.panel().picture().words().contains(u"1/8 in"_s) && on.panel().picture().words().contains(u"1/16 in"_s));
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(radius, &leave);
    QVERIFY(!on.panel().picture().isVisible());
    // The corners that become round are marked, and the insert is drawn (E5).
    QCOMPARE(on.mode().shownGhost().marks()["corners"_L1].toArray().size(), 16);
    QVERIFY(!on.mode().shownGhost().marks()["insert"_L1].toArray().isEmpty());

    on.panel().fitButton(u"tight"_s).click();
    QCOMPARE(on.panel().gap().formula(), u"0.002 in"_s);
    QVERIFY(on.shown());
    on.ok().click();
    QCOMPARE(on.steps().last(), u"Inlay 1"_s);
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.window.tools().active(), QString());
    const auto &features = on.project.parts().first().features;
    QCOMPARE(features.last().type, u"inlay"_s);
    on.project.undo(); // both are one step
    QCOMPARE(on.steps().last(), u"Sketch 1"_s);
}

// trace: R-WOOD-015.TC-4, C8
void ViewportInlayTest::anOpenShapeIsRefused() {
    Inlaying on;
    QVERIFY(on.hasMaple());
    QVERIFY(on.draw(star(152.4), 0.05 * 25.4));
    on.start();
    on.click(on.seen(149.2, 104.6)); // on the first line
    QCOMPARE(on.mode().sketch(), u"sketch-1"_s);
    QCOMPARE(on.mode().region(), QString());
    QCOMPARE(on.problem(), u"The shape is not closed"_s);
    QCOMPARE(on.hint(), u"The shape is not closed"_s);
    QVERIFY(!on.ok().isEnabled());
    QCOMPARE(on.mode().looseEnds().size(), 2U);
    QTest::keyClick(&on.view, Qt::Key_Return);
    QCOMPARE(on.steps().last(), u"Sketch 1"_s);
}

// trace: R-WOOD-015.C5
void ViewportInlayTest::aBitThatDoesNotReach() {
    Inlaying on;
    QVERIFY(on.hasMaple());
    // A square of 60 mm with a slot of 4 mm out of its side.
    QVERIFY(on.draw({{70, 70}, {130, 70}, {130, 98}, {160, 98}, {160, 102}, {130, 102}, {130, 130}, {70, 130}}));
    on.start();
    on.click(on.seen(100, 100));
    QVERIFY(on.shown());
    QCOMPARE(on.panel().radius(), u"1/16 in"_s);
    on.panel().bitBox().setCurrentIndex(on.panel().bitBox().findText(u"1/4 in"_s));
    QVERIFY(on.shown());
    QCOMPARE(on.panel().radius(), u"1/8 in"_s);
    QCOMPARE(on.warning(), u"A 1/4 in bit can't reach here."_s);
    QVERIFY(!on.mode().shownGhost().marks()["missed"_L1].toArray().isEmpty());
    QVERIFY(on.ok().isEnabled()); // a warning blocks nothing
}

void ViewportInlayTest::aPocketThroughThePanel() {
    Inlaying on;
    QVERIFY(on.hasMaple(25));
    QVERIFY(on.draw(star(100)));
    on.start();
    on.click(on.seen(100, 100));
    type(on.panel().depth(), u"20 mm"_s);
    QVERIFY(on.shown());
    QVERIFY(on.mode().shownGhost().isFailed());
    QVERIFY2(on.problem().startsWith(u"This goes through the part."_s), qPrintable(on.problem()));
    QVERIFY(!on.ok().isEnabled());
    type(on.panel().depth(), u"1/8 in"_s);
    QVERIFY(on.shown());
    QVERIFY(!on.mode().shownGhost().isFailed());
    QCOMPARE(on.problem(), QString());
    QVERIFY(on.ok().isEnabled());
}

// trace: R-WOOD-015.C6
void ViewportInlayTest::withoutAStock() {
    Inlaying on;
    QVERIFY(on.hasMaple());
    QVERIFY(on.draw(star(100)));
    on.start();
    QVERIFY(QTest::qWaitFor([&] { return on.stocks().size() > 1; }, 10000)); // the library is read beside the window
    QCOMPARE(on.stocks().first(), u"Maple 1/8 in"_s);
    type(on.panel().depth(), u"1/4 in"_s);
    QVERIFY2(!on.stocks().contains(u"Maple 1/8 in"_s), "a stock thinner than the pocket is deep");
    type(on.panel().depth(), u"9 in"_s);
    QCOMPARE(on.stocks(), QStringList());
    on.click(on.seen(100, 100));
    QCOMPARE(on.hint(), u"Pick a stock for the insert."_s);
    QVERIFY(!on.ok().isEnabled());
    auto *shelf = on.panel().findChild<QPushButton *>(u"inlayShelf"_s);
    QVERIFY(shelf && shelf->isVisible());
}

void ViewportInlayTest::theStepOpensAgain() {
    Inlaying on;
    QVERIFY(on.hasMaple());
    QVERIFY(on.draw(star(152.4)));
    on.start();
    on.click(on.seen(100, 100));
    on.panel().fitButton(u"loose"_s).click();
    QVERIFY(on.shown());
    on.ok().click();
    QVERIFY(rebuilt(on.project));
    const auto step = on.project.parts().first().features.last().id;
    QCOMPARE(step, u"inlay-1"_s);

    QVERIFY(on.mode().editStep(step, u"inlay"_s, u"inlay"_s));
    QVERIFY(on.panel().fitButton(u"loose"_s).isChecked());
    QCOMPARE(on.panel().gap().formula(), u"0.010 in"_s);
    QCOMPARE(on.panel().stockBox().currentText(), u"Maple 1/8 in"_s);
    QCOMPARE(on.mode().sketch(), u"sketch-1"_s);
    QVERIFY(on.ok().isEnabled());
    const auto before = on.project.query(u"step_settings"_s, R"({"feature":"inlay-1"})");
    on.ok().click(); // nothing changed
    QCOMPARE(on.project.query(u"step_settings"_s, R"({"feature":"inlay-1"})"), before);
    QVERIFY(on.mode().editStep(step, u"inlay"_s, u"inlay"_s));
    on.panel().fitButton(u"tight"_s).click();
    on.ok().click();
    QVERIFY2(rebuilt(on.project), qPrintable(on.project.problem()));
    QCOMPARE(on.steps().last(), u"Inlay 1"_s);
    QVERIFY(on.mode().editStep(step, u"inlay"_s, u"inlay"_s));
    QVERIFY(on.panel().fitButton(u"tight"_s).isChecked());
    QTest::keyClick(&on.view, Qt::Key_Escape);
}

// trace: R-FEAT-027.C1, C2
void ViewportInlayTest::aDroppedDrawing() {
    Inlaying on;
    QVERIFY(on.hasMaple());
    on.start();
    const auto path = on.file(u"leaf.svg"_s, R"(<svg xmlns="http://www.w3.org/2000/svg" width="60mm" height="40mm" viewBox="0 0 60 40"><path d="M5 20C15 0 45 0 55 20C45 40 15 40 5 20Z"/></svg>)");
    QVERIFY(on.drop(path, on.seen(100, 100)));
    QCOMPARE(on.window.tools().active(), u"inlay"_s); // it stays with this tool
    QVERIFY(QTest::qWaitFor([&] { return on.panel().isFromDrawing() && on.panel().drawing().hasDrawing(); }, 10000));
    QCOMPARE(on.panel().drawing().report(), u"1 closed outline"_s);
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY(on.ok().isEnabled());
    on.ok().click();
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.steps().last(), u"Inlay 1"_s);
}

void ViewportInlayTest::inMillimetres() {
    Inlaying on(u"print3d"_s);
    on.window.tools().start(u"inlay"_s);
    if (on.window.tools().active() != u"inlay"_s)
        QSKIP("a project for 3D print has no tool Inlay");
    QCOMPARE(on.panel().fitButton(u"standard"_s).text(), u"Standard · 0.13 mm"_s);
}

QTEST_MAIN(ViewportInlayTest)
#include "viewport_inlay_test.moc"
