// The Shell and Draft tools in the window: R-FEAT-013 C1 to C4, R-FEAT-014 C1 to C3, R-FEAT-015 C1 to C4, SCR-MODEL-07 E1 to E8, S1 to S3, I1, I2, A1.
#include "viewport_fixture.h"

#include "preview_ghost.h"
#include "section_view.h"
#include "selection.h"
#include "shell_mode.h"
#include "shell_panel.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>

using namespace Qt::StringLiterals;

class ViewportShellTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void hollowsABlockOpenAtTheTop();
    void theWallCanBeTypedAtOnce_data();
    void theWallCanBeTypedAtOnce();
    void twoLayersShowTheirSizes();
    void draftLeansAFaceAndTurnsRound();
};

VIEWPORT_INIT_TEST_CASE(ViewportShellTest)

namespace {

bool answered(const PreviewGhost &ghost) { return ghost.isCurrent() && (ghost.body() || ghost.isFailed()); }

bool ready(const PreviewGhost &ghost, int within = 20000) {
    QElapsedTimer clock;
    clock.start();
    while (!answered(ghost) && clock.elapsed() < within)
        QTest::qWait(5);
    return answered(ghost);
}

// A block 40 x 20 x 10 whose corner is in the origin, with Shell or Draft on, looking at it from this side.
struct Tool : Opened {
    explicit Tool(const QString &tool, StandardView from = StandardView::top, bool selected = false) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(project.waitForRebuild());
        look(from, {20, 10, 5}, 60, false);
        if (selected) // I1: the body selected first
            window.selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}});
        window.tools().start(tool);
        QApplication::processEvents();
    }
    ShellMode &mode() { return *window.findChild<ShellMode *>(); }
    ShellPanel &panel() { return mode().panel(); }
    const PreviewGhost &ghost() { return *mode().findChild<PreviewGhost *>(); }
    template <typename Widget> Widget &part(const char *clause) {
        auto *row = panel().findChild<QWidget *>(QLatin1StringView(clause));
        if (!row)
            qFatal("no part %s", clause);
        return *row->findChild<Widget *>();
    }
    void type(QLineEdit &line, const QString &text) {
        line.setFocus();
        line.selectAll();
        QTest::keyClicks(&line, text);
        QApplication::processEvents();
    }
    void clickAt(const Vec3 &point) {
        click(seen(point));
        QApplication::processEvents();
    }
    bool hasStep(const QString &id) {
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                if (feature.id == id)
                    return true;
        return false;
    }
    void ok() {
        panel().findChild<QPushButton *>(u"shellOk"_s)->click();
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
};

} // namespace

// R-FEAT-013 TC-4; S1, E1 to E3, E5: the top left open shows the wall in the section; a wall that does not fit is red with a size to try (S2).
void ViewportShellTest::hollowsABlockOpenAtTheTop() {
    Tool on(u"shell"_s);
    QVERIFY(on.mode().isOn());
    QVERIFY(!on.panel().isDraft());
    QCOMPARE(*on.mode().hint(), u"Click the faces to leave open"_s); // S1
    QCOMPARE(on.panel().wallField().formula(), u"2"_s);
    QCOMPARE(on.part<QComboBox>("SCR-MODEL-07.E3").currentData().toString(), u"inside"_s);

    on.clickAt({20, 10, 10});
    QCOMPARE(on.panel().faces().size(), 1);
    QCOMPARE(on.part<QLabel>("SCR-MODEL-07.E2").text(), u"1 face"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QCOMPARE(on.panel().section().callouts(), QStringList{u"Wall 2 mm"_s}); // E5, C4
    QCOMPARE(on.panel().sizesText(), u"Wall 2 mm"_s);                       // A1
    QVERIFY(on.panel().section().isVisible());

    on.type(*on.panel().wallField().line(), u"12"_s); // the block is 10 high
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY2(on.ghost().reason().contains(u"Try "_s), qPrintable(on.ghost().reason())); // S2
    QVERIFY(on.ghost().failedElement() > 0);                                            // the thinnest place is marked
    QVERIFY(!on.panel().isAcceptable());
    QVERIFY(on.panel().problem().startsWith(u"Wall too thick"_s));

    on.type(*on.panel().wallField().line(), u"2"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.panel().isAcceptable());
    on.ok();
    QVERIFY(on.hasStep(u"shell-1"_s));
    QVERIFY(!on.mode().isOn());
}

// E4, R-FEAT-014 C1, C2: two layers bring gap, liner and ribs, inwards only, and the section names each layer (A1).
void ViewportShellTest::twoLayersShowTheirSizes() {
    Tool on(u"shell"_s, StandardView::top, true);
    QVERIFY(ready(on.ghost())); // a closed hollow of the selected body (S1)
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QCOMPARE(on.panel().faces().size(), 0);
    auto &layers = on.part<QComboBox>("SCR-MODEL-07.E4");
    auto &ribs = *on.panel().findChild<QSpinBox *>();
    QVERIFY(!ribs.isVisible());
    on.clickAt({20, 10, 10});
    layers.setCurrentIndex(layers.findData(2));
    QApplication::processEvents();
    QVERIFY(ribs.isVisible());
    QCOMPARE(ribs.value(), 4);
    QVERIFY(!on.part<QComboBox>("SCR-MODEL-07.E3").isEnabled());
    QCOMPARE(on.panel().gapField().formula(), u"1.5"_s);
    QCOMPARE(on.panel().linerField().formula(), u"1.2"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QCOMPARE(on.panel().section().callouts(), (QStringList{u"Wall 2 mm"_s, u"Gap 1.5 mm"_s, u"Liner 1.2 mm"_s}));
    QCOMPARE(on.panel().sizesText(), u"Wall 2 mm · Gap 1.5 mm · Liner 1.2 mm · 4 ribs"_s);
    const auto args = on.panel().arguments();
    QCOMPARE(args[u"layers"_s].toInt(), 2);
    QCOMPARE(args[u"ribs"_s].toInt(), 4);
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_Escape); // I2: nothing was added and the view is as it was
    QApplication::processEvents();
    if (on.mode().isOn()) { // in a narrow window the first one closes the properties over the view
        QTest::keyClick(&on.view, Qt::Key_Escape);
        QApplication::processEvents();
    }
    QVERIFY(!on.mode().isOn());
    QVERIFY(!on.hasStep(u"shell-1"_s));
}

// E6 to E8, S3, R-FEAT-015 C1 to C4: the front face leans 2° from the top plane; a click on the arrow turns the pull round.
void ViewportShellTest::draftLeansAFaceAndTurnsRound() {
    Tool on(u"draft"_s, StandardView::front);
    QVERIFY(on.mode().isOn());
    QVERIFY(on.panel().isDraft());
    QCOMPARE(*on.mode().hint(), u"Click the faces to lean"_s);
    QCOMPARE(on.part<QDoubleSpinBox>("SCR-MODEL-07.E7").value(), 2.0);
    QCOMPARE(on.panel().pull(), u"top"_s);

    on.clickAt({20, 0, 5});
    QCOMPARE(on.panel().faces().size(), 1);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    const auto tip = on.mode().arrowTip();
    QVERIFY(tip);
    on.click(*tip); // E8: the arrow turns round
    QApplication::processEvents();
    QVERIFY(on.panel().isFlipped());
    QCOMPARE(on.panel().faces().size(), 1); // the click on the arrow picks no face
    QVERIFY(on.panel().arguments()[u"flip"_s].toBool());
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.ok();
    QVERIFY(on.hasStep(u"draft-1"_s));
}

void ViewportShellTest::theWallCanBeTypedAtOnce_data() {
    QTest::addColumn<int>("width");
    QTest::newRow("beside the view") << 1600;
    QTest::newRow("over the view") << 1100;
}

// SCR-MODEL-05 I2, SCR-MODEL-07 E3 (#424): after a click on a face, or with a body selected first, the keyboard is in the thickness.
void ViewportShellTest::theWallCanBeTypedAtOnce() {
    QFETCH(int, width);
    for (const bool selected : {false, true}) {
        Opened on(R"("width":40,"depth":20,"distance":10)", {width, 900});
        if (!QTest::qWaitForWindowActive(&on.window))
            qWarning("the window did not become active");
        QVERIFY(on.project.waitForRebuild());
        on.look(StandardView::top, {20, 10, 5}, 60, false);
        if (selected)
            on.window.selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}});
        on.window.tools().start(u"shell"_s);
        QApplication::processEvents();
        if (!selected) {
            on.click(on.seen({20, 10, 10}));
            QApplication::processEvents();
        }
        auto &wall = *on.window.findChild<ShellMode *>()->panel().wallField().line();
        QCOMPARE(QApplication::focusWidget(), &wall);
        QCOMPARE(wall.selectedText(), wall.text()); // the first key replaces it
        QTest::keyClicks(QApplication::focusWidget(), u"3"_s);
        on.click(on.seen({20, 10, 10})); // a further click leaves it there
        QCOMPARE(QApplication::focusWidget(), &wall);
        QCOMPARE(wall.text(), u"3"_s);
    }
}

QTEST_MAIN(ViewportShellTest)
#include "viewport_shell_test.moc"
