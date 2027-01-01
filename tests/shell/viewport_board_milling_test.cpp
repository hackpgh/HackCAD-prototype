// Import copper layers and the isolation of a circuit board in the window: the files and what they hold, the job they become, the narrow
// gaps in the list and in the view, and a bit that fits them (R-CAM-035, R-CAM-036, SCR-CAM-05, DLG-CAM-07).
#include "app_window.h"
#include "bit_library.h"
#include "board_import_panel.h"
#include "board_work.h"
#include "cam_bar.h"
#include "cam_board.h"
#include "cam_job.h"
#include "cam_mode.h"
#include "cam_shop.h"
#include "drawing_picture.h"
#include "gap_layer.h"
#include "isolation_panel.h"
#include "job_overview.h"
#include "joinery_table.h"
#include "length_field.h"
#include "setup_tree.h"
#include "tool_button.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QCheckBox>
#include <QComboBox>
#include <QJsonArray>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>

#include <algorithm>
#include <cmath>

namespace {

using namespace Qt::StringLiterals;

/** The CAM tab of a project without a part, with bits for boards in the space. */
struct Boarding : cam_shop::Shop {
    QTemporaryDir space, drawings;
    QHash<QString, QString> files;

    explicit Boarding(const QString &unit = u"mm"_s) : Shop(false) {
        [&] {
            QVERIFY(cam_board::fill(space.path()));
            app.settings.setSpaceFolder(space.path());
            files = cam_board::files(drawings.path(), unit);
            QCOMPARE(files.size(), 5);
            go();
        }();
    }
    BoardImportPanel &layers() const { return mode().boards().files(); }
    IsolationPanel &isolation() const { return mode().boards().isolation(); }
    template <typename Widget> static Widget &part(const QWidget &where, const QString &name) { return *where.findChild<Widget *>(name); }

    bool settled() const {
        return ready() && QTest::qWaitFor([this] { return !mode().isReading() && !mode().bits().isReading(); }, 30000) && ready();
    }
    bool openImport() const {
        button(u"cam-board"_s).click();
        return settled() && layers().isVisible();
    }
    bool give(const QString &layer, const QString &file) const {
        layers().setAskFile([path = files[file]] { return path; });
        part<QToolButton>(layers(), u"boardFile-"_s + layer).click();
        return settled();
    }
    bool give(const QStringList &all) const {
        return std::ranges::all_of(all, [this](const QString &layer) { return give(layer, layer); });
    }
    static bool press(const QWidget &where, const QString &name) {
        auto *button = where.findChild<QPushButton *>(name);
        if (!button || !button->isVisible() || !button->isEnabled())
            return false;
        QTest::mouseClick(button, Qt::LeftButton);
        return true;
    }
    bool make(const QStringList &all) const { return openImport() && give(all) && press(layers(), u"boardOk"_s) && settled(); }
    CamJob cam() const { return CamJob::from(job()); }
    QStringList types(int setup) const {
        QStringList all;
        for (const auto &one : cam().setups.value(setup).operations)
            all << one.type;
        return all;
    }
};

} // namespace

class ViewportBoardMillingTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theFilesOfABoardBecomeAJob();
    void aFileThatCannotBeUsedSaysWhy();
    void aFileWithoutAUnitAsksForIt();
    void bothSidesTakeTwoSetups();
    void theNarrowGapsAreInTheListAndInTheView();
    void aBitThatFitsIsOneClickAway();
    void aCutThatDoesNotGoThroughTheCopperIsRefused();
    void whatTheMemberHasToCheckIsSaid();
    void copperThatIsNotReadIsNotLeftOutInSilence();
};

VIEWPORT_INIT_TEST_CASE(ViewportBoardMillingTest)

// trace: R-CAM-035.C1, R-CAM-036.C1, DLG-CAM-07.E1, DLG-CAM-07.E2, DLG-CAM-07.E4, DLG-CAM-07.S1, SCR-CAM-05.I1
// tests: R-CAM-036/TC-1
void ViewportBoardMillingTest::theFilesOfABoardBecomeAJob() {
    const Boarding shop;
    QVERIFY(shop.openImport());
    auto &layers = shop.layers();
    QVERIFY(shop.words(layers, u"boardEmpty"_s).startsWith(u"Choose the board outline"_s));
    QVERIFY(!Boarding::part<QPushButton>(layers, u"boardOk"_s).isEnabled());
    QVERIFY(!Boarding::part<QCheckBox>(layers, u"boardFromBelow"_s).isVisible());
    QVERIFY(shop.give({u"top"_s, u"holes"_s, u"outline"_s}));
    QVERIFY(shop.words(layers, u"boardEmpty"_s).isEmpty());
    QCOMPARE(Boarding::part<QToolButton>(layers, u"boardFile-top"_s).text(), u"top.svg"_s);
    const auto found = shop.words(layers, u"boardFound"_s);
    auto &lines = Boarding::part<QLabel>(layers, u"boardFound"_s);
    QVERIFY(lines.height() >= 3 * lines.fontMetrics().lineSpacing()); // the size, the copper and the holes, each in its own line
    QCOMPARE(Boarding::part<LengthField>(layers, u"boardCopper"_s).text(), u"0.0014"_s);
    QVERIFY2(found.contains(u"Holes: 2 × 0.0354 in, 4 × 0.0394 in"_s), qPrintable(found));
    QVERIFY(!Boarding::part<QComboBox>(layers, u"boardUnits"_s).isVisible());
    QVERIFY(Boarding::press(layers, u"boardOk"_s));
    QVERIFY(shop.settled());

    QVERIFY(!layers.isVisible());
    QCOMPARE(shop.cam().setups.size(), 1);
    QCOMPARE(shop.types(0), QStringList({u"isolation"_s, u"drill"_s, u"drill"_s, u"contour"_s}));
    const auto operations = shop.cam().setups[0].operations;
    QCOMPARE(operations[1].toolName, u"0.9 mm drill"_s); // the smallest first
    QCOMPARE(operations[2].toolName, u"1 mm drill"_s);
    QCOMPARE(operations[3].toolName, u"1/16 in flat"_s);
    for (const auto &one : operations)
        QVERIFY2(one.problem.isEmpty(), qPrintable(one.name + u": "_s + one.problem));
    QVERIFY(shop.isolation().isVisible()); // it has narrow gaps, the first thing to know
    // Undo takes the job and the board away in one step.
    shop.project.undo();
    QVERIFY(shop.settled());
    QVERIFY(shop.job().isEmpty());
    QVERIFY(!shop.isolation().isVisible());
}

// trace: R-CAM-035.C2, DLG-CAM-07.E3
// tests: R-CAM-035/TC-4
void ViewportBoardMillingTest::aFileThatCannotBeUsedSaysWhy() {
    const Boarding shop;
    QVERIFY(shop.openImport());
    const auto &layers = shop.layers();
    QVERIFY(shop.give({u"top"_s}));
    QVERIFY(shop.give(u"outline"_s, u"open"_s));
    const auto problem = shop.words(layers, u"boardProblem"_s);
    QVERIFY2(problem.startsWith(u"The outline is not closed."_s) && problem.contains(u"0.0197 in"_s), qPrintable(problem));
    QVERIFY(!Boarding::part<QPushButton>(layers, u"boardOk"_s).isEnabled());
    QVERIFY(shop.give({u"outline"_s}));
    QVERIFY(shop.words(layers, u"boardProblem"_s).isEmpty());
    QVERIFY(Boarding::part<QPushButton>(layers, u"boardOk"_s).isEnabled());
    // Without its outline again it is no board.
    Boarding::part<QToolButton>(layers, u"boardClear-outline"_s).click();
    QVERIFY(shop.settled());
    QVERIFY(!Boarding::part<QPushButton>(layers, u"boardOk"_s).isEnabled());
    QVERIFY(Boarding::press(layers, u"boardCancel"_s));
    QVERIFY(shop.settled());
    QVERIFY(!layers.isVisible());
    QVERIFY(shop.job().isEmpty());
}

// trace: R-CAM-035.C1, DLG-CAM-07.E1
void ViewportBoardMillingTest::aFileWithoutAUnitAsksForIt() {
    const Boarding shop(QString{});
    QVERIFY(shop.openImport());
    const auto &layers = shop.layers();
    QVERIFY(shop.give({u"top"_s, u"outline"_s}));
    auto &units = Boarding::part<QComboBox>(layers, u"boardUnits"_s);
    QVERIFY(units.isVisible());
    QVERIFY(!shop.words(layers, u"boardProblem"_s).isEmpty());
    QVERIFY(!Boarding::part<QPushButton>(layers, u"boardOk"_s).isEnabled());
    units.setCurrentIndex(units.findData(u"mm"_s));
    emit units.activated(units.currentIndex());
    QVERIFY(shop.settled());
    QVERIFY2(shop.words(layers, u"boardProblem"_s).isEmpty(), qPrintable(shop.words(layers, u"boardProblem"_s)));
    QVERIFY(shop.words(layers, u"boardFound"_s).contains(u"1.575 in × 1.181 in"_s));
    QVERIFY(Boarding::part<QPushButton>(layers, u"boardOk"_s).isEnabled());
}

// trace: R-CAM-036.C2, SCR-CAM-05.E2
// tests: R-CAM-036/TC-2
void ViewportBoardMillingTest::bothSidesTakeTwoSetups() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"bottom"_s, u"holes"_s, u"outline"_s}));
    const auto job = shop.cam();
    QCOMPARE(job.setups.size(), 2);
    QCOMPARE(shop.types(0).count(u"isolation"_s), 1);
    QCOMPARE(shop.types(0).size(), 2); // and the holes of the pins
    QCOMPARE(shop.types(1), QStringList({u"isolation"_s, u"drill"_s, u"drill"_s, u"contour"_s}));
    QCOMPARE(shop.words(shop.isolation(), u"isolationHeading"_s), u"Isolation · top copper"_s);
    emit shop.overview().setups().openWanted(job.setups[1].operations[0].id);
    QVERIFY(shop.settled());
    QCOMPARE(shop.words(shop.isolation(), u"isolationHeading"_s), u"Isolation · bottom copper"_s);
}

// trace: R-CAM-035.C6, SCR-CAM-05.E3, SCR-CAM-05.E4, SCR-CAM-05.A1
// tests: R-CAM-035/TC-2
void ViewportBoardMillingTest::theNarrowGapsAreInTheListAndInTheView() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"holes"_s, u"outline"_s}));
    auto &panel = shop.isolation();
    auto &list = Boarding::part<QListWidget>(panel, u"isolationGapList"_s);
    QVERIFY(list.isVisible());
    QCOMPARE(list.count(), 1); // the fine bit was chosen, and one gap is too narrow for it too
    QVERIFY2(list.item(0)->text().contains(u"0.0039 in wide, the bit cuts 0.0"_s), qPrintable(list.item(0)->text()));
    // It is said once, and in its own part.
    QVERIFY(!shop.words(panel, u"isolationGaps"_s).isEmpty());
    QVERIFY2(!shop.words(panel, u"isolationWarnings"_s).contains(u"narrower"_s), qPrintable(shop.words(panel, u"isolationWarnings"_s)));
    QVERIFY(!Boarding::part<QPushButton>(panel, u"isolationOffer"_s).isVisible()); // nothing fits it

    auto &rings = *shop.window.findChild<GapLayer *>();
    QVERIFY(rings.rings());
    QVERIFY(!rings.chosen());
    list.setFocus();
    QTest::keyClick(&list, Qt::Key_Down); // the keyboard steps from gap to gap
    if (list.currentRow() < 0)
        QTest::keyClick(&list, Qt::Key_Home);
    QVERIFY(shop.settled());
    QCOMPARE(list.currentRow(), 0);
    QVERIFY(rings.chosen());
    const auto camera = shop.view().camera();
    QVERIFY(camera.height <= 25);
    const auto at = panel.gaps()[0].at;
    QVERIFY2(render::length(camera.centre - at) < 0.01, "the gap is in the middle of the view");

    auto &passes = Boarding::part<QSpinBox>(panel, u"isolationPasses"_s);
    QCOMPARE(passes.value(), 3);
    QCOMPARE(Boarding::part<QSpinBox>(panel, u"isolationOverlap"_s).value(), 50);
    const auto summary = shop.words(panel, u"isolationSummary"_s);
    passes.setValue(5);
    QVERIFY(shop.settled());
    QCOMPARE(shop.cam().setups[0].operations[0].settings["passes"_L1].toInt(), 5);
    QVERIFY(shop.words(panel, u"isolationSummary"_s) != summary);

    QVERIFY(Boarding::press(panel, u"isolationClose"_s));
    QVERIFY(shop.settled());
    QVERIFY(!panel.isVisible());
    QVERIFY(!rings.rings());
}

// trace: R-CAM-035.C9, SCR-CAM-05.E4
// tests: R-CAM-035/TC-2
void ViewportBoardMillingTest::aBitThatFitsIsOneClickAway() {
    const Boarding shop;
    QVERIFY(shop.openImport());
    // The two pads that no bit gets between are not on this board.
    QFile file(shop.files[u"top"_s]);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(cam_board::svg(u"<circle cx='8' cy='20' r='1.25'/><circle cx='10.75' cy='20' r='1.25'/>"_s).toLatin1());
    file.close();
    QVERIFY(shop.give({u"top"_s, u"outline"_s}));
    QVERIFY(Boarding::press(shop.layers(), u"boardOk"_s));
    QVERIFY(shop.settled());
    auto &panel = shop.isolation();
    QVERIFY(panel.isVisible());
    QVERIFY(panel.gaps().isEmpty());
    QVERIFY(shop.words(panel, u"isolationBit"_s).contains(u"fine tip"_s));

    shop.mode().boards().setBit(shop.mode().bits().find(u"coarse"_s));
    QVERIFY(shop.settled());
    QVERIFY(shop.words(panel, u"isolationBit"_s).contains(u"60° V-bit"_s));
    QCOMPARE(panel.gaps().size(), 1);
    const auto &offer = Boarding::part<QPushButton>(panel, u"isolationOffer"_s);
    QVERIFY(offer.isVisible());
    QVERIFY2(offer.text().contains(u"30° V-bit"_s), qPrintable(offer.text()));
    QVERIFY(Boarding::press(panel, u"isolationOffer"_s));
    QVERIFY(shop.settled());
    QVERIFY(panel.gaps().isEmpty());
    QVERIFY(!offer.isVisible());
    QVERIFY(shop.words(panel, u"isolationBit"_s).contains(u"fine tip"_s));
}

// trace: R-CAM-035.C10, SCR-CAM-05.E3
// tests: R-CAM-035/TC-3
void ViewportBoardMillingTest::aCutThatDoesNotGoThroughTheCopperIsRefused() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"outline"_s}));
    auto &panel = shop.isolation();
    auto &depth = Boarding::part<LengthField>(panel, u"isolationDepth"_s);
    shop.type(depth, u"0.02 mm"_s);
    QVERIFY(shop.settled());
    const auto said = shop.words(panel, u"isolationProblem"_s);
    QVERIFY2(said.contains(u"The copper is 0.0014 in thick, and 0.0008 in would not cut through it."_s), qPrintable(said));
    QVERIFY(!shop.cam().setups[0].operations[0].settings.contains("depth"_L1)); // it stays as it was
    shop.type(depth, u"0.1 mm"_s);
    QVERIFY(shop.settled());
    QVERIFY2(shop.words(panel, u"isolationProblem"_s).isEmpty(), qPrintable(shop.words(panel, u"isolationProblem"_s)));
}

// trace: R-CAM-035.C13, R-CAM-035.C15, DLG-CAM-07.E5, DLG-CAM-07.E6, SCR-CAM-05.E7
// tests: R-CAM-035/TC-7
void ViewportBoardMillingTest::whatTheMemberHasToCheckIsSaid() {
    const Boarding shop;
    QVERIFY(shop.openImport());
    const auto &layers = shop.layers();
    QVERIFY2(shop.words(layers, u"DLG-CAM-07.E6"_s).contains(u"dust"_s), qPrintable(shop.words(layers, u"DLG-CAM-07.E6"_s)));
    const auto *picture = layers.findChild<DrawingPicture *>();
    QVERIFY(picture && !picture->isVisible());
    QVERIFY(shop.give({u"top"_s, u"holes"_s, u"outline"_s}));
    QVERIFY(picture->isVisible());
    QCOMPARE(picture->accessibleName(), u"Top copper, seen from above"_s);
    QVERIFY(shop.give({u"bottom"_s}));
    QCOMPARE(picture->accessibleName(), u"Bottom copper, seen from above through the board"_s);
    QCOMPARE(shop.words(layers, u"boardSide"_s), picture->accessibleName());
    QVERIFY(Boarding::press(layers, u"boardOk"_s));
    QVERIFY(shop.settled());
    const auto said = shop.words(shop.isolation(), u"SCR-CAM-05.E7"_s);
    for (const auto &one : {u"flat"_s, u"on the copper"_s, u"meter"_s, u"dust"_s, u"not that the files match your drawing"_s})
        QVERIFY2(said.contains(one), qPrintable(one + u" is not in "_s + said));
    QVERIFY2(!shop.mode().boards().hint().contains(u"every net stands alone"_s), "nobody has measured that");
}

// trace: R-CAM-035.C11, DLG-CAM-07.E3
// tests: R-CAM-035/TC-5
void ViewportBoardMillingTest::copperThatIsNotReadIsNotLeftOutInSilence() {
    const Boarding shop;
    QVERIFY(shop.openImport());
    QFile file(shop.files[u"top"_s]);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(cam_board::svg(u"<clipPath id='c'><rect width='9' height='30'/></clipPath><rect x='5' y='5' width='20' height='10' clip-path='url(#c)'/>"_s).toLatin1());
    file.close();
    QVERIFY(shop.give({u"top"_s, u"outline"_s}));
    const auto said = shop.words(shop.layers(), u"boardProblem"_s);
    QVERIFY2(said.contains(u"clip path"_s), qPrintable(said));
    QVERIFY(!Boarding::part<QPushButton>(shop.layers(), u"boardOk"_s).isEnabled());
}

QTEST_MAIN(ViewportBoardMillingTest)
#include "viewport_board_milling_test.moc"
