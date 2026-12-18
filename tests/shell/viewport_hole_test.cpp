// The Hole tool in the window: R-FEAT-016 TC-5 and TC-6, R-FEAT-017 TC-3, SCR-MODEL-08 E1 to E7, S1 to S4, I1 and I2.
#include "viewport_fixture.h"

#include "hole_mode.h"
#include "hole_panel.h"
#include "preview_ghost.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include <cmath>

using namespace Qt::StringLiterals;

class ViewportHoleTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void sizesComeFromTheLibrary();
    void breaksThroughOrMisses();
    void aFineThreadMayNotPrint();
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
    QCOMPARE(*on.hole().hint(), u"Click a face, a sketch point or a round edge"_s); // S1
    on.panel().setKind(u"counterbore"_s);
    QCOMPARE(on.panel().size(), u"M3"_s);
    auto &size = on.part<QComboBox>("SCR-MODEL-08.E2");
    QVERIFY(size.isEditable()); // searched by typing (A1)
    on.choose(size, u"M4"_s);
    auto &diameter = on.panel().sizeField(u"diameter"_s);
    QCOMPARE(diameter.formula(), u"4.5 mm"_s);
    QCOMPARE(on.panel().sizeField(u"head"_s).formula(), u"7.5 mm"_s); // the M4 socket head and its 0.5 mm of room
    QVERIFY(!diameter.line()->isEnabled()); // locked to the library (C7)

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

QTEST_MAIN(ViewportHoleTest)
#include "viewport_hole_test.moc"
