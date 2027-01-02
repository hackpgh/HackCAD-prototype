// Import copper layers and the isolation of a circuit board in the window: the files and what they hold, the job they become, the narrow
// gaps in the list and in the view, and a bit that fits them (R-CAM-035, R-CAM-036, SCR-CAM-05, DLG-CAM-07),
// and the heights of its copper, measured by hand or with a probe (R-CAM-037, DLG-CAM-06).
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
#include "height_dialog.h"
#include "setup_sheet.h"
#include "height_work.h"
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
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTableWidget>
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
            QCOMPARE(files.size(), 7);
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
    HeightDialog *heights() const { return mode().boards().heights().dialog(); }
    // Turns the height map of the open isolation on, which opens its dialog; over 2 × 2 points.
    bool measure() const {
        part<QRadioButton>(isolation(), u"heightMapOn"_s).click();
        if (!settled() || !heights() || !heights()->isVisible())
            return false;
        part<QSpinBox>(*heights(), u"heightColumns"_s).setValue(2);
        if (!settled())
            return false;
        part<QSpinBox>(*heights(), u"heightRows"_s).setValue(2);
        return settled();
    }
    bool read(const QString &height) const {
        auto &field = part<QLineEdit>(*heights(), u"heightReading"_s);
        field.setText(height);
        QTest::keyClick(&field, Qt::Key_Return); // Next point is the default button
        return settled();
    }
    // The height map that the project keeps.
    QJsonObject map() const {
        const auto args = QJsonDocument(QJsonObject{{u"setup"_s, cam().setups.value(0).id}}).toJson();
        return QJsonDocument::fromJson(project.query(u"height_map"_s, args).value_or(QByteArray())).object();
    }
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
    void whatLinesStandForIsChosenAndKept();
    void closedLinesAreTracesOrEdges();
    void bothSidesTakeTwoSetups();
    void theNarrowGapsAreInTheListAndInTheView();
    void aBitThatFitsIsOneClickAway();
    void aCutThatDoesNotGoThroughTheCopperIsRefused();
    void whatTheMemberHasToCheckIsSaid();
    void copperThatIsNotReadIsNotLeftOutInSilence();
    void theCopperIsMeasuredByHandPointByPoint();
    void aHeightThatCannotBeRightIsNotTaken();
    void theResultsOfAProbeAreLoaded();
    void heightsTypedBeforeTheAnswerComeToTheirPoint();
    void aHeightThatStandsOutIsConfirmedOrMeasuredAgain();
    void noHeightGoesToAPointOfAnotherGrid();
    void heightsThatDoNotFitTheZeroAreConfirmedTogether();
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

// trace: R-CAM-036.C16, R-CAM-036.C17, DLG-CAM-07.E1, DLG-CAM-07.E3
// tests: R-CAM-036/TC-6
void ViewportBoardMillingTest::whatLinesStandForIsChosenAndKept() {
    Boarding shop;
    const auto &layers = shop.layers();
    auto &edges = Boarding::part<QComboBox>(layers, u"boardLines-holes"_s);
    const auto &ok = Boarding::part<QPushButton>(layers, u"boardOk"_s);
    QVERIFY(shop.openImport());
    QVERIFY(shop.give({u"top"_s, u"outline"_s}));
    QVERIFY(!edges.isVisible());
    QVERIFY(shop.give(u"holes"_s, u"rings"_s));
    QVERIFY(edges.isVisible());
    QCOMPARE(edges.currentIndex(), 0);
    QVERIFY(shop.words(layers, u"boardProblem"_s).contains(u"Choose which"_s));
    QVERIFY(!ok.isEnabled());
    const auto takes = [&](const QString &edge, const QString &hole) {
        edges.setCurrentIndex(edges.findData(edge));
        emit edges.activated(edges.currentIndex());
        return shop.settled() && ok.isEnabled() && edges.isVisible() && shop.words(layers, u"boardFound"_s).contains(hole);
    };
    QVERIFY2(takes(u"outside"_s, u"0.0512 in"_s), qPrintable(shop.words(layers, u"boardFound"_s)));
    QVERIFY2(takes(u"inside"_s, u"0.0276 in"_s), qPrintable(shop.words(layers, u"boardFound"_s)));
    QVERIFY(shop.press(layers, u"boardOk"_s) && shop.settled());

    // The next board from this file is read the same way, also once the project was saved and opened again, and the member can still change it.
    const auto isRemembered = [&] {
        return shop.openImport() && shop.give({u"top"_s, u"outline"_s}) && shop.give(u"holes"_s, u"rings"_s) && ok.isEnabled() && edges.isVisible() && edges.currentData() == u"inside"_s;
    };
    QVERIFY(isRemembered());
    QVERIFY(takes(u"middle"_s, u"0.0394 in"_s));
    const auto path = shop.space.filePath(u"rings.hcad"_s);
    QVERIFY(shop.project.save(path) && shop.project.open(path));
    shop.go();
    QVERIFY(isRemembered());
    QVERIFY(shop.give(u"holes"_s, u"holes"_s));
    QCOMPARE(edges.currentData(), u"middle"_s); // a line of 0.1 mm is only said, and can be changed as well
    Boarding::part<QToolButton>(layers, u"boardClear-holes"_s).click();
    QVERIFY(shop.settled() && !edges.isVisible());
}

// trace: R-CAM-035.C16, DLG-CAM-07.E1, DLG-CAM-07.E3
// tests: R-CAM-035/TC-9
void ViewportBoardMillingTest::closedLinesAreTracesOrEdges() {
    Boarding shop;
    const auto &layers = shop.layers();
    auto &lines = Boarding::part<QComboBox>(layers, u"boardLines-top"_s);
    QVERIFY(shop.openImport() && shop.give({u"top"_s, u"outline"_s}) && !lines.isVisible() && shop.give(u"top"_s, u"closed"_s));
    QVERIFY(lines.isVisible() && lines.currentIndex() == 0 && !Boarding::part<QPushButton>(layers, u"boardOk"_s).isEnabled());
    QVERIFY(shop.words(layers, u"boardProblem"_s).contains(u"nothing but closed lines"_s));
    lines.setCurrentIndex(lines.findData(u"edges"_s));
    emit lines.activated(lines.currentIndex());
    QVERIFY(shop.settled() && lines.isVisible() && shop.words(layers, u"boardFound"_s).contains(u"4 pieces of copper"_s));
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

// trace: R-CAM-037.C1, R-CAM-037.C3, R-CAM-037.C6, R-CAM-037.C11, SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.S1, DLG-CAM-06.A1, DLG-CAM-06.I1, DLG-CAM-06.I2
// tests: R-CAM-037/TC-2, R-CAM-037/TC-4
void ViewportBoardMillingTest::theCopperIsMeasuredByHandPointByPoint() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"outline"_s}));
    const auto &panel = shop.isolation();
    QVERIFY(Boarding::part<QRadioButton>(panel, u"heightMapOff"_s).isChecked());
    QVERIFY(!Boarding::part<QPushButton>(panel, u"heightMapOpen"_s).isVisible());
    QVERIFY(shop.words(panel, u"SCR-CAM-05.E7"_s).contains(u"flat"_s));
    Boarding::part<QRadioButton>(panel, u"heightMapOn"_s).click();
    QVERIFY(shop.settled());
    auto *dialog = shop.heights();
    QVERIFY(dialog && dialog->isVisible());
    QVERIFY(!dialog->isModal());
    QVERIFY2(shop.words(*dialog, u"heightCount"_s).startsWith(u"0 of 15 points"_s), qPrintable(shop.words(*dialog, u"heightCount"_s))); // 5 × 3 is offered
    QVERIFY(shop.words(panel, u"heightMapWords"_s).contains(u"No G-code"_s));
    QVERIFY(!shop.words(panel, u"SCR-CAM-05.E7"_s).contains(u"lies flat"_s));

    // No machine of the library has a probe that is confirmed, so the steps are those by hand, and the dialog says why.
    const auto &method = Boarding::part<QComboBox>(*dialog, u"DLG-CAM-06.E2"_s);
    QCOMPARE(method.count(), 1);
    QCOMPARE(method.currentText(), u"Touch off by hand"_s);
    QVERIFY(!shop.words(*dialog, u"heightWhy"_s).isEmpty());
    QVERIFY(!Boarding::part<QPushButton>(*dialog, u"heightSave"_s).isVisible());

    QVERIFY(shop.measure()); // the click does nothing more, as it is on
    QVERIFY(shop.words(*dialog, u"heightCount"_s).startsWith(u"0 of 4 points"_s));
    const auto guide = shop.words(*dialog, u"heightGuide"_s);
    QVERIFY2(guide.startsWith(u"Move to point 1: X "_s) && guide.contains(u"Type the Z you read"_s), qPrintable(guide));
    auto &units = Boarding::part<QComboBox>(*dialog, u"heightUnits"_s);
    units.setCurrentIndex(0); // mm
    for (const auto &height : {u"-0.04"_s, u"0,05"_s, u"0.02"_s}) // a comma is a point too
        QVERIFY(shop.read(height));
    QVERIFY2(shop.words(*dialog, u"heightCount"_s).startsWith(u"3 of 4 points"_s), qPrintable(shop.words(*dialog, u"heightCount"_s)));
    QVERIFY(shop.words(*dialog, u"heightGuide"_s).startsWith(u"Move to point 4: "_s));
    QCOMPARE(shop.words(*dialog, u"heightEnds"_s), u"Highest: point 2, +0.05 mm\nLowest: point 1, -0.04 mm"_s);
    QVERIFY(shop.read(u"0"_s));
    QVERIFY(shop.words(*dialog, u"heightGuide"_s).contains(u"All points are measured"_s));
    QCOMPARE(shop.map()["count"_L1].toInt(), 4);
    QVERIFY(shop.words(panel, u"heightMapWords"_s).startsWith(u"4 of 4 points"_s));

    // The same values as a table, in which one is corrected and one taken away.
    auto &table = Boarding::part<QTableWidget>(*dialog, u"heightTable"_s);
    QCOMPARE(table.rowCount(), 4);
    QCOMPARE(table.item(1, 3)->text().toDouble(), 0.05);
    QVERIFY(table.item(1, 3)->data(Qt::AccessibleTextRole).toString().startsWith(u"Point 2, "_s));
    table.item(1, 3)->setText(u"0.06"_s);
    QVERIFY(shop.settled());
    QCOMPARE(shop.map()["points"_L1].toArray()[1].toObject()["height"_L1].toDouble(), 0.06);
    table.item(2, 3)->setText({});
    QVERIFY(shop.settled());
    QCOMPARE(shop.map()["count"_L1].toInt(), 3);

    QVERIFY(Boarding::press(*dialog, u"heightOff"_s));
    QVERIFY(shop.settled());
    QVERIFY(!dialog->isVisible());
    QVERIFY(Boarding::part<QRadioButton>(panel, u"heightMapOff"_s).isChecked());
    QVERIFY(!shop.map()["on"_L1].toBool());
    QVERIFY(shop.words(panel, u"SCR-CAM-05.E7"_s).contains(u"lies flat"_s));
}

// trace: R-CAM-037.C7, DLG-CAM-06.S2
// tests: R-CAM-037/TC-3
void ViewportBoardMillingTest::aHeightThatCannotBeRightIsNotTaken() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"outline"_s}));
    QVERIFY(shop.measure());
    const auto &dialog = *shop.heights();
    Boarding::part<QComboBox>(dialog, u"heightUnits"_s).setCurrentIndex(0);
    QVERIFY(shop.read(u"0.01"_s));
    QVERIFY(shop.read(u"-2.4"_s));
    const auto said = shop.words(dialog, u"heightMessage"_s);
    QVERIFY2(said.contains(u"oint 2"_s) && said.contains(u"2.4 mm"_s), qPrintable(said));
    QVERIFY(shop.words(dialog, u"heightGuide"_s).startsWith(u"Move to point 2: "_s)); // it stays there
    QCOMPARE(shop.map()["count"_L1].toInt(), 1);
    QVERIFY(shop.read(u"deep"_s));
    QVERIFY2(shop.words(dialog, u"heightMessage"_s).contains(u"point 2 as a number"_s), qPrintable(shop.words(dialog, u"heightMessage"_s)));
    QCOMPARE(shop.map()["count"_L1].toInt(), 1);
    QVERIFY(shop.read(u"0.02"_s));
    QVERIFY(shop.words(dialog, u"heightMessage"_s).isEmpty());
    QCOMPARE(shop.map()["count"_L1].toInt(), 2);

    // In inches the same digits are another height.
    Boarding::part<QComboBox>(dialog, u"heightUnits"_s).setCurrentIndex(1);
    QVERIFY(shop.read(u"0.01"_s));
    QVERIFY(std::abs(shop.map()["points"_L1].toArray()[2].toObject()["height"_L1].toDouble() - 0.254) < 1e-9);
}

// trace: R-CAM-037.C2, R-CAM-037.C6, DLG-CAM-06.E3
// tests: R-CAM-037/TC-2, R-CAM-037/TC-3
void ViewportBoardMillingTest::theResultsOfAProbeAreLoaded() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"outline"_s}));
    QVERIFY(shop.measure());
    auto map = shop.map(); // as the core would answer for a machine with a probe; that it does is checked there
    map["method"_L1] = u"probe"_s;
    map["file"_L1] = QJsonObject{{u"name"_s, u"lamp.nc"_s}, {u"text"_s, u"G38.2 Z-3 F50\n"_s}};

    QTemporaryDir folder;
    const auto results = folder.filePath(u"results.txt"_s);
    QFile file(results);
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write("1 2 -0.01\n") > 0);
    file.close();
    QByteArray saved;
    HeightDialog dialog({.save =
                             [&saved](QWidget &, const QString &name, const QByteArray &bytes) {
                                 saved = bytes;
                                 return u"Saved as "_s + name;
                             },
                         .open = [&results](QWidget &) { return results; }});
    QList<std::pair<QString, QJsonObject>> sent;
    connect(&dialog, &HeightDialog::wanted, &dialog, [&sent](const QString &command, const QJsonObject &args) { sent.append({command, args}); });
    dialog.begin(u"setup-1"_s, {{u"id"_s, u"probing"_s}});
    dialog.showMap(map);
    dialog.show();
    settleLayout();
    auto &method = Boarding::part<QComboBox>(dialog, u"DLG-CAM-06.E2"_s);
    QCOMPARE(method.count(), 2);
    QCOMPARE(method.currentText(), u"Probe"_s);
    QVERIFY(!Boarding::part<QLineEdit>(dialog, u"heightReading"_s).isVisible());
    QVERIFY(Boarding::press(dialog, u"heightSave"_s));
    QCOMPARE(saved, "G38.2 Z-3 F50\n"_ba);
    QCOMPARE(shop.words(dialog, u"heightSaved"_s), u"Saved as lamp.nc"_s);
    QVERIFY(Boarding::press(dialog, u"heightLoad"_s));
    QCOMPARE(sent.size(), 1);
    QCOMPARE(sent[0].first, u"load_heights"_s);
    QCOMPARE(sent[0].second["text"_L1].toString(), u"1 2 -0.01\n"_s);
    QCOMPARE(sent[0].second["setup"_L1].toString(), u"setup-1"_s);
    QCOMPARE(sent[0].second["place"_L1], map["place"_L1]);
    dialog.refuse(u"The file has 14 points, and the grid has 15."_s);
    QVERIFY(shop.words(dialog, u"heightMessage"_s).contains(u"14 points"_s));

    method.setCurrentIndex(1); // by hand is always possible
    settleLayout();
    QVERIFY(Boarding::part<QLineEdit>(dialog, u"heightReading"_s).isVisible());
    map.remove("file"_L1);
    map["noFile"_L1] = u"Point 2 lies beside the blank."_s;
    dialog.showMap(map);
    method.setCurrentIndex(0);
    settleLayout();
    QVERIFY(!Boarding::part<QPushButton>(dialog, u"heightSave"_s).isEnabled());
    QVERIFY(shop.words(dialog, u"heightWhy"_s).contains(u"beside the blank"_s));
}

// The view is worked out in the background, so a member who knows the heights types faster than it answers.
// trace: R-CAM-037.C3, DLG-CAM-06.E4
// tests: R-CAM-037/TC-2
void ViewportBoardMillingTest::heightsTypedBeforeTheAnswerComeToTheirPoint() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"outline"_s}));
    QVERIFY(shop.measure());
    auto map = shop.map();
    map["units"_L1] = u"mm"_s;
    HeightDialog dialog({.save = {}, .open = {}});
    QList<QJsonObject> sent;
    QString refusal;
    connect(&dialog, &HeightDialog::wanted, &dialog, [&](const QString &, const QJsonObject &args) {
        sent.append(args);
        if (!refusal.isEmpty())
            dialog.refuse(refusal);
    });
    dialog.begin(u"setup-1"_s, {{u"id"_s, u"bench"_s}});
    dialog.showMap(map);
    dialog.show();
    settleLayout();
    auto &field = Boarding::part<QLineEdit>(dialog, u"heightReading"_s);
    const auto keys = [&field](const QString &text, bool isEntered = true) {
        QTest::keyClicks(&field, text);
        if (isEntered)
            QTest::keyClick(&field, Qt::Key_Return);
    };
    const auto last = [&sent] { return sent.last()["points"_L1].toArray()[0].toObject(); };
    // What the core says once it has worked the map out with the heights of the first points.
    const auto answer = [&](const QList<double> &heights) {
        auto points = map["points"_L1].toArray();
        for (qsizetype i = 0; i < heights.size(); ++i) {
            auto one = points[i].toObject();
            one["height"_L1] = one["reading"_L1] = heights[i];
            points[i] = one;
        }
        map["points"_L1] = points;
        map["count"_L1] = heights.size();
        dialog.showMap(map);
    };

    keys(u"-0.04"_s);
    QCOMPARE(last()["point"_L1].toInt(), 1);
    QCOMPARE(last()["z"_L1].toDouble(), -0.04);
    keys(u"-0.05"_s); // nothing has answered yet
    QCOMPARE(sent.size(), 2);
    QCOMPARE(last()["point"_L1].toInt(), 2);
    QCOMPARE(last()["z"_L1].toDouble(), -0.05);
    QVERIFY(shop.words(dialog, u"heightGuide"_s).startsWith(u"Move to point 3: "_s));
    // The answer comes while the next height is typed: what stands there stays, with its minus.
    keys(u"-"_s, false);
    answer({-0.04});
    QCOMPARE(field.text(), u"-"_s);
    QVERIFY(shop.words(dialog, u"heightGuide"_s).startsWith(u"Move to point 3: "_s));
    answer({-0.04, -0.05});
    keys(u"0.06"_s);
    QCOMPARE(last()["point"_L1].toInt(), 3);
    QCOMPARE(last()["z"_L1].toDouble(), -0.06);

    // A height that is refused stays there to be corrected.
    refusal = u"Point 4 is 2.4 mm low."_s;
    keys(u"-2.4"_s);
    QCOMPARE(last()["point"_L1].toInt(), 4);
    QCOMPARE(field.text(), u"-2.4"_s);
    QVERIFY(shop.words(dialog, u"heightGuide"_s).startsWith(u"Move to point 4: "_s));
    refusal.clear();
    answer({-0.04, -0.05, -0.06});
    QVERIFY(shop.words(dialog, u"heightMessage"_s).contains(u"2.4 mm low"_s));
    keys(u"-0.02"_s); // over the refused one
    QCOMPARE(last()["point"_L1].toInt(), 4);
    QCOMPARE(last()["z"_L1].toDouble(), -0.02);

    // Another grid has other places: nothing is taken before they are known.
    answer({-0.04, -0.05, -0.06, -0.02});
    const auto count = sent.size();
    Boarding::part<QSpinBox>(dialog, u"heightColumns"_s).setValue(3);
    QCOMPARE(sent.size(), count + 1);
    QVERIFY(!field.isEnabled());
    QVERIFY(!Boarding::part<QTableWidget>(dialog, u"heightTable"_s).isEnabled());
    map["columns"_L1] = 3;
    dialog.showMap(map);
    QVERIFY(field.isEnabled());
}

// trace: R-CAM-037.C28, DLG-CAM-06.E4
// tests: R-CAM-037/TC-14
void ViewportBoardMillingTest::noHeightGoesToAPointOfAnotherGrid() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"outline"_s}));
    QVERIFY(shop.measure());
    auto &dialog = *shop.heights();
    auto &field = Boarding::part<QLineEdit>(dialog, u"heightReading"_s);
    auto &columns = Boarding::part<QSpinBox>(dialog, u"heightColumns"_s);

    // Another grid, and the dialog is closed and opened before its points are known.
    columns.setValue(3);
    QVERIFY(!field.isEnabled());
    dialog.close();
    QVERIFY(Boarding::press(shop.isolation(), u"heightMapOpen"_s));
    QVERIFY(dialog.isVisible());
    QVERIFY(!field.isEnabled());
    QVERIFY(!Boarding::part<QTableWidget>(dialog, u"heightTable"_s).isEnabled());
    QVERIFY(shop.settled());
    QVERIFY(field.isEnabled());
    QCOMPARE(columns.value(), 3);

    // The change is undone in the main window, and a height is typed for what the dialog still shows.
    for (const bool isUndo : {true, false}) {
        const int shown = columns.value();
        isUndo ? shop.project.undo() : shop.project.redo();
        QCOMPARE(columns.value(), shown);
        field.setText(u"0.02"_s);
        QTest::keyClick(&field, Qt::Key_Return);
        const auto said = shop.words(dialog, u"heightMessage"_s);
        QVERIFY2(said.contains(isUndo ? u"The grid has 2 columns and 2 rows now"_s : u"The grid has 3 columns and 2 rows now"_s), qPrintable(said));
        QVERIFY(shop.settled());
        QCOMPARE(columns.value(), isUndo ? 2 : 3);
        QCOMPARE(shop.map()["count"_L1].toInt(), 0);
    }
    QVERIFY(shop.read(u"0.02"_s));
    QCOMPARE(shop.map()["count"_L1].toInt(), 1);
}

// trace: R-CAM-037.C22, DLG-CAM-06.E6, DLG-CAM-06.E8, DLG-CAM-06.S6
// tests: R-CAM-037/TC-13, R-CAM-037/TC-15
void ViewportBoardMillingTest::heightsThatDoNotFitTheZeroAreConfirmedTogether() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"outline"_s}));
    QVERIFY(shop.measure());
    const auto &dialog = *shop.heights();
    QVERIFY2(shop.words(dialog, u"heightZero"_s).contains(u"lower than the zero is a minus number"_s), qPrintable(shop.words(dialog, u"heightZero"_s)));
    Boarding::part<QComboBox>(dialog, u"heightUnits"_s).setCurrentIndex(1); // inches by mistake
    for (int point = 1; point <= 4; ++point)
        QVERIFY(shop.read(u"-0.05"_s));
    const auto &confirm = Boarding::part<QPushButton>(dialog, u"heightConfirm"_s);
    // First the unit, with an answer of its own, then that the heights are far from the zero.
    const auto unit = shop.words(dialog, u"heightMessage"_s);
    QVERIFY2(unit.contains(u"All 4 heights were entered in inches, but the machine works in mm."_s) && unit.contains(u"-0.05 in is -1.27 mm"_s), qPrintable(unit));
    QVERIFY(confirm.isVisible());
    QCOMPARE(confirm.text(), u"They were read in inches"_s);
    QVERIFY(shop.words(dialog, u"heightCount"_s).contains(u"until the heights are measured again or confirmed"_s));
    QVERIFY(shop.words(dialog, u"heightGuide"_s).contains(u"a question about all of them"_s));
    QVERIFY(Boarding::press(dialog, u"heightConfirm"_s));
    QVERIFY(shop.settled());
    const auto said = shop.words(dialog, u"heightMessage"_s);
    QVERIFY2(said.contains(u"-1.27 mm, entered as -0.05 in"_s) && said.contains(u"zero of the job"_s), qPrintable(said));
    QVERIFY(confirm.isVisible());
    QCOMPARE(confirm.text(), u"These heights are right"_s);
    QVERIFY(shop.words(dialog, u"heightGuide"_s).contains(u"a question about all of them"_s));
    QVERIFY(Boarding::press(dialog, u"heightConfirm"_s));
    QVERIFY(shop.settled());
    QVERIFY(!confirm.isVisible());
    QVERIFY(shop.words(dialog, u"heightMessage"_s).isEmpty());

    // The unit of one is put right, and the others are asked about again.
    Boarding::part<QComboBox>(dialog, u"heightUnits"_s).setCurrentIndex(0);
    Boarding::part<QTableWidget>(dialog, u"heightTable"_s).item(3, 3)->setText(u"-0.05"_s);
    QVERIFY(shop.settled());
    QVERIFY(confirm.isVisible());
    QCOMPARE(confirm.text(), u"They were read in inches"_s);
    QVERIFY2(shop.words(dialog, u"heightMessage"_s).contains(u"3 of 4 heights were entered in inches"_s), qPrintable(shop.words(dialog, u"heightMessage"_s)));
}

// trace: R-CAM-037.C21, R-CAM-037.C22, R-CAM-037.C27, DLG-CAM-06.E6, DLG-CAM-06.E8, DLG-CAM-06.E9, DLG-CAM-06.S6, SCR-CAM-05.E6, R-CAM-028.C2
// tests: R-CAM-037/TC-8, R-CAM-037/TC-9
void ViewportBoardMillingTest::aHeightThatStandsOutIsConfirmedOrMeasuredAgain() {
    const Boarding shop;
    QVERIFY(shop.make({u"top"_s, u"outline"_s}));
    const auto steps = [&shop] { return SetupSheet::steps(shop.cam(), 0, {}).join(u'\n'); };
    QVERIFY2(!steps().contains(u"measur"_s), qPrintable(steps()));
    QVERIFY(shop.measure());
    const auto &dialog = *shop.heights();
    Boarding::part<QSpinBox>(dialog, u"heightColumns"_s).setValue(3);
    QVERIFY(shop.settled());
    Boarding::part<QSpinBox>(dialog, u"heightRows"_s).setValue(3);
    QVERIFY(shop.settled());

    // Where Z is set and which side lies up, where the heights are typed and loaded.
    const auto before = shop.words(dialog, u"heightBefore"_s), zero = shop.words(dialog, u"heightZero"_s), side = shop.words(dialog, u"heightSide"_s);
    QVERIFY2(before.contains(u"spindle off"_s), qPrintable(before));
    QVERIFY2(zero.contains(u"front-left corner"_s) && zero.contains(u"after every bit change"_s), qPrintable(zero));
    QVERIFY2(side.startsWith(u"Setup "_s + shop.cam().setups[0].name) && side.contains(u"up when the job begins"_s), qPrintable(side));
    QVERIFY2(steps().contains(u"at the spot where it was set for measuring"_s) && steps().contains(u"front-left corner"_s), qPrintable(steps()));

    auto &confirm = Boarding::part<QPushButton>(dialog, u"heightConfirm"_s);
    auto &units = Boarding::part<QComboBox>(dialog, u"heightUnits"_s);
    units.setCurrentIndex(0);
    for (int point = 1; point <= 9; ++point) {
        units.setCurrentIndex(point == 5 ? 1 : 0); // inches were chosen for one that was read in mm
        QVERIFY(shop.read(point == 5 ? u"-0.05"_s : u"0.01"_s));
    }
    QCOMPARE(confirm.text(), u"They were read in inches"_s);
    QVERIFY(Boarding::press(dialog, u"heightConfirm"_s));
    QVERIFY(shop.settled());
    const auto said = shop.words(dialog, u"heightMessage"_s);
    QVERIFY2(said.contains(u"Point 5 is "_s) && said.contains(u"Measure it again, or confirm it if it is right."_s), qPrintable(said));
    QVERIFY(confirm.isVisible());
    QCOMPARE(confirm.text(), u"Point 5 is right"_s);
    QVERIFY2(shop.words(dialog, u"heightCount"_s).contains(u"no G-code for this setup until point 5"_s), qPrintable(shop.words(dialog, u"heightCount"_s)));
    QVERIFY(!shop.words(dialog, u"heightGuide"_s).contains(u"All points are measured"_s));
    QVERIFY2(shop.words(shop.isolation(), u"heightMapWords"_s).contains(u"Point 5 is "_s), qPrintable(shop.words(shop.isolation(), u"heightMapWords"_s)));

    QVERIFY(Boarding::press(dialog, u"heightConfirm"_s));
    QVERIFY(shop.settled());
    QVERIFY(!confirm.isVisible());
    QVERIFY(shop.words(dialog, u"heightMessage"_s).isEmpty());
    QVERIFY(shop.words(dialog, u"heightGuide"_s).contains(u"All points are measured"_s));
    shop.project.undo();
    QVERIFY(shop.settled());
    QVERIFY(confirm.isVisible());

    // Measured again, it needs nobody to confirm it.
    units.setCurrentIndex(0);
    Boarding::part<QTableWidget>(dialog, u"heightTable"_s).item(4, 3)->setText(u"-0.05"_s);
    QVERIFY(shop.settled());
    QVERIFY(!confirm.isVisible());
    QVERIFY(shop.words(dialog, u"heightMessage"_s).isEmpty());
}

QTEST_MAIN(ViewportBoardMillingTest)
#include "viewport_board_milling_test.moc"
