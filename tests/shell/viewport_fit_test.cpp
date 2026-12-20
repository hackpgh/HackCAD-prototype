// The Fit tool and the socket of Extrude in the window: R-FEAT-023 C8, R-FEAT-024 C1, R-FEAT-025 C1 to C4, SCR-MODEL-09 E1 to E7, S2, I2,
// A1, SCR-MODEL-05 E7.
#include "viewport_fixture.h"

#include "extrude_mode.h"
#include "extrude_panel.h"
#include "fit_mode.h"
#include "fit_panel.h"
#include "selection.h"
#include "tool_register.h"
#include "value_field.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

using namespace Qt::StringLiterals;

class ViewportFitTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void showsThePinItsFitAndTheGap();
    void testPiecesAreMadeAndTheOneThatFittedIsSaved();
    void aFaceBecomesASocketForThePin();
};

VIEWPORT_INIT_TEST_CASE(ViewportFitTest)

namespace {

// A block 40 x 20 x 10 whose corner is in the origin, extrude-1, and a pin of Ø8 from 4 to 24 high at (30, 10), 6 into the block, extrude-2.
struct Pinned : Opened {
    Pinned() {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(runCommand(project, "add_sketch",
                           R"({"part":"part-1","attachment":{"plane":"top","offset":4},"entities":[{"id":"circle-1","kind":"circle",)"
                           R"("center":[30,10],"radius":4}],"constraints":[]})"));
        QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":20})"));
        QVERIFY(project.waitForRebuild());
        look(StandardView::top, {20, 10, 5}, 60, false);
    }
    void startFit() {
        window.selection().set({render::Item{.body = "extrude-2", .kind = render::Kind::body, .number = 0}});
        window.tools().start(u"fits"_s);
        QApplication::processEvents();
    }
    FitMode &mode() { return *window.findChild<FitMode *>(); }
    FitPanel &panel() { return mode().panel(); }
    template <typename Widget> Widget &part(QWidget &panel, const char *clause) {
        auto *row = panel.findChild<QWidget *>(QLatin1StringView(clause));
        if (!row)
            qFatal("no part %s", clause);
        if (auto *widget = qobject_cast<Widget *>(row))
            return *widget;
        return *row->findChild<Widget *>();
    }
    // SCR-MODEL-05 E7: the top of the block clicked, Extrude, the pin as the part it holds, 5 deep: socket-1.
    void addSocket() {
        click(seen({8, 10, 10}));
        QCOMPARE(window.selection().items().size(), 1U);
        QCOMPARE(window.selection().items()[0].kind, render::Kind::face);
        window.tools().start(u"extrude"_s);
        QApplication::processEvents();
        auto &extrude = *window.findChild<ExtrudeMode *>();
        auto &panel = extrude.panel();
        auto &holds = part<QComboBox>(panel, "SCR-MODEL-05.E7");
        QVERIFY(holds.isVisible());
        QCOMPARE(holds.currentData().toString(), QString()); // none by default
        QVERIFY(!panel.arguments().contains(u"holds"_s));
        holds.setCurrentIndex(holds.findData(u"extrude-2"_s));
        QApplication::processEvents();
        auto *form = panel.findChild<QFormLayout *>();
        QVERIFY(form);
        auto *label = qobject_cast<QLabel *>(form->labelForField(panel.findChild<QWidget *>(u"SCR-MODEL-05.E2"_s)));
        QVERIFY(label);
        QCOMPARE(label->text(), u"Depth"_s);
        panel.distance().setFormula(u"5"_s);
        QCOMPARE(panel.arguments()[u"fit"_s].toString(), u"slip"_s);
        panel.findChild<QPushButton *>(u"extrudeOk"_s)->click();
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
        QStringList said;
        for (const auto *each : panel.findChildren<QLabel *>())
            if (each->isVisible())
                said << each->text();
        QVERIFY2(steps(u"socket"_s).size() == 1, qPrintable(said.join(u" | "_s)));
        QVERIFY(!extrude.isOn());
    }
    QList<QString> steps(const QString &type) {
        QList<QString> found;
        for (const auto &one : project.parts())
            for (const auto &feature : one.features)
                if (feature.type == type)
                    found << feature.id;
        return found;
    }
};

} // namespace

// E1 to E4, E7, S2, A1, R-FEAT-023 C8, R-FEAT-025 C1: the pin with its size, the slip fit with its value and source, the size made,
// and the gap drawn at least 20 px wide with its size in words.
void ViewportFitTest::showsThePinItsFitAndTheGap() {
    Pinned on;
    on.window.selection().set({});
    on.window.tools().start(u"fits"_s);
    QApplication::processEvents();
    QVERIFY(on.mode().isOn());
    QCOMPARE(on.panel().partText(), u"Click the part that goes in"_s); // S2
    QCOMPARE(on.mode().hint().value_or(QString()), u"Click the part that goes in"_s);
    QVERIFY(!on.panel().isAcceptable());
    on.window.tools().endActive();

    on.startFit();
    QCOMPARE(on.mode().body(), u"extrude-2"_s);
    QCOMPARE(on.panel().partText(), u"Ø8"_s);
    QCOMPARE(on.panel().fit(), u"slip"_s);
    QVERIFY2(on.panel().valueText().endsWith(u"slip = 0.2"_s), qPrintable(on.panel().valueText()));
    QVERIFY2(on.panel().resultText().contains(u"Ø8.4"_s), qPrintable(on.panel().resultText()));
    QVERIFY(!on.panel().sourceText().isEmpty());
    QVERIFY(on.panel().section().gapPixels() >= 20); // C1
    QVERIFY(on.panel().section().text().contains(u"0.2 mm"_s)); // A1
    QVERIFY(on.part<QComboBox>(on.panel(), "SCR-MODEL-09.E2").isVisible());
    QVERIFY(on.panel().isAcceptable());

    on.panel().setFit(u"press"_s);
    QApplication::processEvents();
    QVERIFY2(on.panel().valueText().contains(u"press"_s), qPrintable(on.panel().valueText()));
    QVERIFY(on.panel().section().gapPixels() >= 20);
    QVERIFY2(on.panel().resultText().contains(u"−"_s), qPrintable(on.panel().resultText()));
    on.window.tools().endActive();
    QVERIFY(on.panel().findChild<QWidget *>(u"SCR-MODEL-09.E2"_s) == nullptr); // names only while the tool is on
}

// E5, E6, I2, R-FEAT-025 C2 to C4: Test fit adds five pieces as a part of their own; once printed, the one that fitted is saved to
// the printer with the date, and the source line says it was tested.
void ViewportFitTest::testPiecesAreMadeAndTheOneThatFittedIsSaved() {
    Pinned on;
    on.addSocket(); // one use of Slip
    on.startFit();
    const auto parts = on.project.parts().size();
    auto &test = on.part<QPushButton>(on.panel(), "SCR-MODEL-09.E5");
    QCOMPARE(test.text(), u"Test fit"_s);
    test.click();
    QVERIFY(on.project.waitForRebuild());
    QApplication::processEvents();
    QCOMPARE(on.project.parts().size(), parts + 1);
    QCOMPARE(on.steps(u"fit_piece"_s).size(), 5);
    QVERIFY(!on.mode().isOn());
    QVERIFY2(on.mode().said().contains(u"five pieces"_s), qPrintable(on.mode().said()));

    on.startFit();
    const auto sizes = on.panel().testSizes();
    QCOMPARE(sizes.size(), 5);
    QCOMPARE(sizes[2], 0.2); // the middle one is the gap in use
    QVERIFY(sizes[0] < sizes[4]);
    auto *row = on.panel().findChild<QWidget *>(u"SCR-MODEL-09.E6"_s);
    QVERIFY(row && row->isVisible());
    const auto buttons = row->findChildren<QPushButton *>();
    QCOMPARE(buttons.size(), 5);
    QCOMPARE(buttons[3]->text(), u"0.25"_s);
    buttons[3]->click();
    QVERIFY(on.project.waitForRebuild());
    QApplication::processEvents();
    QVERIFY2(on.panel().valueText().endsWith(u"slip = 0.25"_s), qPrintable(on.panel().valueText()));
    QVERIFY2(on.panel().sourceText().contains(u"tested"_s), qPrintable(on.panel().sourceText()));
    QVERIFY2(on.mode().hint().value_or(QString()).endsWith(u"1 place updated"_s), qPrintable(on.mode().hint().value_or(QString()))); // I2
    QVERIFY(on.mode().hintIsNeeded());
    on.window.tools().endActive();
}

// SCR-MODEL-05 E7, R-FEAT-024 C1: the top of the block picked, Extrude shows the socket; the pin chosen, the distance is the depth,
// and OK adds a socket.
void ViewportFitTest::aFaceBecomesASocketForThePin() {
    Pinned on;
    on.addSocket();
}

QTEST_MAIN(ViewportFitTest)
#include "viewport_fit_test.moc"
