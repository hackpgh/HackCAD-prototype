// Mill this board in the window: one click from a board of the project to its milling job, what stops it and what it asks, the gaps that
// are marked on the board, Update job after a change, and a job whose board was deleted (R-ELEC-016, R-CAM-038, SCR-ELEC-02, SCR-CAM-05).
#include "../core/night_light.h"
#include "app_window.h"
#include "bit_library.h"
#include "board_bench.h"
#include "board_mill.h"
#include "board_work.h"
#include "boxes.h"
#include "cam_bar.h"
#include "cam_bits.h"
#include "cam_board.h"
#include "cam_job.h"
#include "cam_mode.h"
#include "isolation_panel.h"
#include "job_overview.h"
#include "machine_library.h"
#include "post_desk.h"
#include "post_dialog.h"
#include "simulation_desk.h"
#include "tool_button.h"
#include "workspace_tabs.h"

#include <QComboBox>
#include <QPushButton>

namespace {

using namespace Qt::StringLiterals;
using board_bench::Bench;

/** An electronics project with a machine for boards and bits in the space, and the hands of somebody at the board. */
struct Mill : Bench {
    QTemporaryDir space;

    explicit Mill(bool isMarked = true) {
        [&] {
            QVERIFY(board_mill::addMachine(folder.path(), isMarked));
            QVERIFY(cam_board::fill(space.path()));
            QVERIFY(cam_bits::write(space.path(), cam_board::bit(u"drill-12"_s, u"1.2 mm drill"_s, u"drill"_s, 1.2)));
            app.settings.setSpaceFolder(space.path());
            cam().machines().readAgain();
            cam().bits().readAgain();
            QVERIFY(settled());
        }();
    }
    CamMode &cam() const { return *window.findChild<CamMode *>(); }
    WorkspaceSwitch &workspaces() const { return *window.findChild<WorkspaceSwitch *>(); }
    bool settled() const { return board_mill::settled(project, window); }
    bool give(const std::string &command) const { return project.execute(QByteArray::fromStdString(command)); }
    QJsonObject view(const QString &name, QJsonObject args = {}) const {
        args[u"layout"_s] = u"layout-1"_s;
        return QJsonDocument::fromJson(project.query(name, QJsonDocument(args).toJson()).value_or("{}")).object();
    }
    void newBoard(double width, double height, int copper) const { QVERIFY2(make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, width}, {u"height"_s, height}, {u"copper"_s, copper}}), qPrintable(project.problem())); }
    /** The night light on its board of 70 x 50; finished, or with its last net open. */
    void nightLight(bool isFinished = true) const {
        for (const auto &one : night_light::circuit())
            QVERIFY(give(one));
        newBoard(70, 50, 1);
        QVERIFY(change(u"place_on_board"_s, {{u"part"_s, u"U1"_s}, {u"x"_s, 0}, {u"y"_s, 12}, {u"rotation"_s, 90}}));
        QVERIFY(place(u"R1"_s, -25, -8) && place(u"R2"_s, -10, -8) && place(u"D1"_s, 5, -8) && place(u"S1"_s, 18, -10) && place(u"LDR1"_s, -20, -18));
        QSet<QString> nets;
        for (const auto &one : view(u"board_check"_s)[u"unrouted"_s].toArray())
            nets << one[u"net"_s].toString();
        auto names = nets.values();
        names.sort();
        if (!isFinished)
            names.removeFirst();
        for (const auto &net : std::as_const(names))
            QVERIFY2(change(u"apply_routes"_s, {{u"net"_s, net}, {u"change"_s, view(u"route_assist"_s, {{u"net"_s, net}})[u"change"_s]}}), qPrintable(project.problem()));
        QVERIFY(open() && settled());
    }
    template <typename Widget = QWidget> static Widget *shown(const QWidget &where, const QString &name) {
        for (auto *one : where.findChildren<Widget *>(name))
            if (one->isVisible())
                return one;
        return nullptr;
    }
    static QString text(const QWidget &where, const QString &name) {
        const auto *label = shown<QLabel>(where, name);
        return label ? label->text() : QString();
    }
    bool press(const QWidget &where, const QString &name) const {
        auto *button = shown<QAbstractButton>(where, name);
        if (!button || !button->isEnabled())
            return false;
        if (auto *area = button->window()) // in the part of the properties that is in sight
            area->activateWindow();
        button->click();
        return settled();
    }
    QList<CamJob> jobs() const {
        QJsonArray machines;
        for (const auto &one : cam().machines().machines())
            machines << one.read;
        QList<CamJob> result;
        for (const auto &one : QJsonDocument::fromJson(project.query(u"jobs"_s, QJsonDocument(QJsonObject{{u"machines"_s, machines}}).toJson()).value_or("{}")).object()[u"jobs"_s].toArray())
            result << CamJob::from(one.toObject());
        return result;
    }
    bool isInCam() const { return workspaces().workspace() == WorkspaceSwitch::Cam; }
    void post() const {
        for (auto *one : window.findChildren<ToolButton *>())
            if (one->defaultAction() && one->defaultAction()->objectName() == "cam-post"_L1)
                one->click();
        QVERIFY(settled());
        QVERIFY(cam().posts().dialog());
    }
    QStringList fixes() const {
        QStringList result;
        for (const auto *one : cam().posts().dialog()->findChildren<QPushButton *>(u"postFix"_s))
            if (one->isVisible())
                result << one->text();
        return result;
    }
};

class ViewportMillBoardTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void oneClickMakesTheJob();
    void twoSidesMakeTwoSetups();
    void aMachineIsFoundWithoutTheCamTab();
    void withoutAMarkedMachineItAsks();
    void errorsAreListedAndNothingIsMade();
    void openConnectionsAreAskedAbout();
    void updateJobKeepsWhatWasSet();
    void narrowGapsAreMarkedOnTheBoard();
    void aDeletedBoardKeepsItsJob();
};

VIEWPORT_INIT_TEST_CASE(ViewportMillBoardTest)

// trace: R-ELEC-016.C4, C5, R-CAM-038.C1, C2, C8, SCR-ELEC-02.E17, SCR-CAM-05.E1, S2
// tests: R-ELEC-016/TC-3, R-CAM-038/TC-1
void ViewportMillBoardTest::oneClickMakesTheJob() {
    const Mill work;
    work.nightLight();
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QVERIFY(work.isInCam());
    const auto jobs = work.jobs();
    QCOMPARE(jobs.size(), 1);
    QCOMPARE(jobs[0].machineName, u"Board mill"_s);
    QCOMPARE(jobs[0].setups.size(), 1);
    QCOMPARE(jobs[0].setups[0].operations.size(), 5); // isolation, drills of 0.9, 1.0 and 1.2 mm, outline
    QVERIFY(work.cam().boards().isolation().isVisible());
    QVERIFY2(Mill::text(work.cam().boards().isolation(), u"sourceLine"_s).contains(u"linked"_s), qPrintable(Mill::text(work.cam().boards().isolation(), u"sourceLine"_s)));
    QVERIFY(!Mill::shown<QPushButton>(work.cam().boards().isolation(), u"sourceUpdate"_s));
    savePicture(work.window, u"mill-board-job"_s);

    // One file for the one side, as the machine changes its bits inside of it.
    const auto setup = jobs[0].setups[0].id; // somebody looked at how the blank is held
    QVERIFY(work.make(u"change_setup"_s, {{u"setup"_s, setup}, {u"workholding"_s, QJsonObject{{u"kind"_s, u"tape"_s}}}}) && work.settled());
    QVERIFY2(work.make(u"change_setup"_s, {{u"setup"_s, setup}, {u"confirmGrip"_s, true}}), qPrintable(work.project.problem()));
    QVERIFY(work.settled());
    for (auto *one : work.window.findChildren<ToolButton *>())
        if (one->defaultAction() && one->defaultAction()->objectName() == "cam-simulate"_L1)
            one->click();
    QVERIFY(QTest::qWaitFor([&work] { return !work.cam().simulation().run().isRunning(); }, 240000) && work.settled());
    work.post();
    QPushButton *save = nullptr;
    for (auto *one : work.cam().posts().dialog()->findChildren<QPushButton *>())
        if (one->text() == "Save files"_L1 && one->isVisible())
            save = one;
    QStringList said;
    for (const auto *one : work.cam().posts().dialog()->findChildren<QLabel *>())
        if (one->isVisible())
            said << one->text();
    QVERIFY2(save && save->isEnabled(), qPrintable(said.join(u" | "_s)));
    save->click();
    QVERIFY(work.settled());
    QTRY_COMPARE(work.cam().posts().dialog()->findChild<QLabel *>(u"postState"_s)->text(), u"1 file saved"_s);
}

// trace: R-ELEC-016.C4, R-CAM-038.C1, R-CAM-038.V1
// tests: R-ELEC-016/TC-3
void ViewportMillBoardTest::twoSidesMakeTwoSetups() {
    const Mill work;
    work.newBoard(60, 40, 2);
    QVERIFY(work.placeNew(u"resistor"_s, 0, 5) && work.placeNew(u"resistor"_s, 0, -5));
    QVERIFY(work.open() && work.settled());
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    const auto jobs = work.jobs();
    QCOMPARE(jobs.size(), 1);
    QCOMPARE(jobs[0].setups.size(), 2);
    QVERIFY(jobs[0].setups[0].isBottom != jobs[0].setups[1].isBottom);
}

// trace: R-CAM-038.C3
void ViewportMillBoardTest::aMachineIsFoundWithoutTheCamTab() {
    const Mill work(false);
    QVERIFY(board_mill::addMachine(work.folder.path(), true)); // marked since the folders were read last, and the CAM tab was not open
    work.nightLight();
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QCOMPARE(work.jobs().size(), 1);
    QCOMPARE(work.jobs()[0].machineName, u"Board mill"_s);
}

// trace: R-CAM-038.C3
void ViewportMillBoardTest::withoutAMarkedMachineItAsks() {
    const Mill work(false);
    work.nightLight();
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QVERIFY(work.jobs().isEmpty());
    QVERIFY(!work.isInCam());
    auto *choice = Mill::shown<QComboBox>(work.panel(), u"millMachine"_s);
    QVERIFY(choice);
    QCOMPARE(choice->currentIndex(), -1); // nothing is taken for granted
    QVERIFY2(choice->count() >= 2, qPrintable(QString::number(choice->count())));
    savePicture(work.window, u"mill-board-machine"_s);
    choice->setCurrentIndex(choice->findData(u"shapeoko-3-xl"_s));
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QCOMPARE(work.jobs().size(), 1);
    QCOMPARE(work.jobs()[0].machine, u"shapeoko-3-xl"_s);
}

// trace: R-ELEC-016.C6
// tests: R-ELEC-016/TC-3
void ViewportMillBoardTest::errorsAreListedAndNothingIsMade() {
    const Mill work;
    work.nightLight();
    QVERIFY(work.change(u"add_board_hole"_s, {{u"x"_s, 5}, {u"y"_s, -6}, {u"diameter"_s, 3.2}})); // a screw hole that cuts into the pads of the LED
    QVERIFY(work.settled());
    const auto found = work.view(u"board_check"_s)[u"errors"_s].toArray().size();
    QVERIFY(found > 0);
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QVERIFY(work.jobs().isEmpty());
    QVERIFY(!work.isInCam());
    QVERIFY2(Mill::text(work.panel(), u"millProblem"_s).contains(u"design check finds"_s), qPrintable(Mill::text(work.panel(), u"millProblem"_s)));
    QVERIFY(Mill::shown(work.panel(), u"checkFindings"_s));
    savePicture(work.window, u"mill-board-errors"_s);
}

// trace: R-ELEC-016.C6
// tests: R-ELEC-016/TC-3
void ViewportMillBoardTest::openConnectionsAreAskedAbout() {
    const Mill work;
    work.nightLight(false);
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QVERIFY(work.jobs().isEmpty());
    QVERIFY2(Mill::text(work.panel(), u"millProblem"_s).contains(u"not connected yet"_s), qPrintable(Mill::text(work.panel(), u"millProblem"_s)));
    QVERIFY(work.press(work.panel(), u"millConfirm"_s));
    QCOMPARE(work.jobs().size(), 1);
    QVERIFY(work.isInCam());
}

// trace: R-ELEC-016.C8, C9, R-CAM-038.C4, C7, SCR-ELEC-02.S9, SCR-CAM-05.S2
// tests: R-ELEC-016/TC-3
void ViewportMillBoardTest::updateJobKeepsWhatWasSet() {
    const Mill work;
    work.nightLight();
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    const auto drill = work.jobs()[0].setups[0].operations[2].id;
    QVERIFY(work.make(u"change_operation"_s, {{u"operation"_s, drill}, {u"settings"_s, QJsonObject{{u"feed"_s, 123}}}}));
    QVERIFY(work.change(u"add_board_hole"_s, {{u"x"_s, 30}, {u"y"_s, -20}, {u"diameter"_s, 1}}));
    QVERIFY(work.settled());

    // The job says it, its files are refused, and the button that makes it right is there.
    const auto &isolation = work.cam().boards().isolation();
    QVERIFY2(Mill::text(isolation, u"sourceState"_s).contains(u"older than the board"_s), qPrintable(Mill::text(isolation, u"sourceState"_s)));
    work.post();
    QVERIFY2(work.fixes().contains(u"Update job"_s), qPrintable(work.fixes().join(u", "_s)));
    work.cam().posts().dialog()->close();
    QVERIFY(work.settled());

    // On the board it reads Update job, and comes back to the same job.
    QVERIFY(work.press(isolation, u"sourceBoard"_s));
    QVERIFY(work.mode().isShown());
    QCOMPARE(work.mode().layout(), u"layout-1"_s);
    QCOMPARE(Mill::shown<QPushButton>(work.panel(), u"millBoard"_s)->text(), u"Update job"_s);
    QVERIFY(Mill::text(work.panel(), u"millState"_s).contains(u"older than the board"_s));
    savePicture(work.window, u"mill-board-update"_s);
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QVERIFY(work.isInCam());
    QCOMPARE(work.jobs().size(), 1);
    const auto operations = work.jobs()[0].setups[0].operations;
    QCOMPARE(operations.size(), 5);
    QCOMPARE(operations[2].id, drill);
    QCOMPARE(operations[2].settings[u"feed"_s].toDouble(), 123);
    QVERIFY(!Mill::shown<QPushButton>(isolation, u"sourceUpdate"_s));

    // Also from the job itself.
    QVERIFY(work.change(u"add_board_hole"_s, {{u"x"_s, 30}, {u"y"_s, 20}, {u"diameter"_s, 1}}));
    QVERIFY(work.settled());
    QVERIFY(work.press(isolation, u"sourceUpdate"_s));
    QVERIFY(!Mill::shown<QPushButton>(isolation, u"sourceUpdate"_s));

    // What an update changed by itself stands there: a typed depth that no longer goes through a thicker board.
    const auto changes = [&isolation] { return Mill::text(isolation, u"sourceChanges"_s); };
    QVERIFY2(changes().isEmpty(), qPrintable(changes()));
    QVERIFY(work.make(u"change_operation"_s, {{u"operation"_s, drill}, {u"settings"_s, QJsonObject{{u"depth"_s, 1.6}}}}));
    QVERIFY(work.change(u"set_board"_s, {{u"thickness"_s, 2.4}}));
    QVERIFY(work.settled());
    QVERIFY(work.press(isolation, u"sourceUpdate"_s));
    QVERIFY2(changes().contains(u"Holes"_s), qPrintable(changes()));
    savePicture(work.window, u"mill-board-changes"_s);

    // A job that fits the board is not made twice.
    QVERIFY(work.press(isolation, u"sourceBoard"_s));
    QCOMPARE(Mill::shown<QPushButton>(work.panel(), u"millBoard"_s)->text(), u"Go to the milling job"_s);
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QVERIFY(work.isInCam());
    QCOMPARE(work.jobs().size(), 1);
}

// trace: R-ELEC-016.C7, SCR-ELEC-02.E18, SCR-CAM-05.E4
// tests: R-ELEC-016/TC-4
void ViewportMillBoardTest::narrowGapsAreMarkedOnTheBoard() {
    const Mill work;
    for (const auto &one : QDir(work.space.path() + u"/bits"_s).entryList({u"*.json"_s}, QDir::Files))
        QVERIFY(QFile::remove(work.space.path() + u"/bits/"_s + one));
    QVERIFY(board_mill::fillWithBluntBit(work.space.path()));
    work.cam().bits().readAgain();
    QVERIFY(work.settled());
    QVERIFY2(board_mill::board(work.project), qPrintable(work.project.problem()));
    QVERIFY(work.open() && work.settled());
    QVERIFY(work.press(work.panel(), u"millBoard"_s) && work.press(work.panel(), u"millConfirm"_s));
    QCOMPARE(work.jobs().size(), 1);
    QCOMPARE(work.jobs()[0].setups[0].operations[0].toolName, u"Blunt V-bit"_s);
    QVERIFY(board_mill::closeTraces(work.project));
    QVERIFY(work.settled());
    QVERIFY(work.press(work.cam().boards().isolation(), u"sourceBoard"_s));
    QCOMPARE(work.paper().gaps().size(), 1);
    QVERIFY(QLineF(work.paper().gaps()[0].at, {-10, 1}).length() < 0.01); // worked out by hand: between 0.86 and 1.14
    QCOMPARE(work.paper().gaps()[0].text, u"0.28 mm gap, the bit needs 0.4 mm"_s);
    QVERIFY(Mill::text(work.panel(), u"millGaps"_s).contains(u"One gap"_s));
    savePicture(work.window, u"mill-board-gap"_s);
    // The finer bit is chosen where the job has it.
    QVERIFY(work.press(work.panel(), u"millFiner"_s));
    QVERIFY(work.isInCam());
    QVERIFY(work.cam().boards().isolation().isVisible());
    QVERIFY(work.press(work.cam().boards().isolation(), u"sourceBoard"_s));
    // The trace is gone, and its mark with it.
    const auto traces = work.view(u"board"_s)[u"traces"_s].toArray();
    QVERIFY(work.change(u"delete_board_items"_s, {{u"items"_s, QJsonArray{traces[1][u"id"_s]}}}));
    QVERIFY(work.settled());
    QVERIFY(work.paper().gaps().isEmpty());
    QVERIFY(!Mill::shown(work.panel(), u"millGaps"_s));
}

// trace: R-CAM-038.C6, C7, SCR-CAM-05.S3
// tests: R-CAM-038/TC-4
void ViewportMillBoardTest::aDeletedBoardKeepsItsJob() {
    const Mill work;
    work.nightLight();
    QVERIFY(work.press(work.panel(), u"millBoard"_s));
    QVERIFY(work.make(u"delete_part"_s, {{u"part"_s, u"part-1"_s}}));
    QVERIFY(work.settled());
    QCOMPARE(work.jobs().size(), 1);
    QCOMPARE(work.jobs()[0].setups[0].operations.size(), 5);
    const auto &isolation = work.cam().boards().isolation();
    const QWidget &where = isolation.isVisible() ? static_cast<const QWidget &>(isolation) : work.cam().overview();
    QVERIFY(where.isVisible());
    QVERIFY2(Mill::text(where, u"sourceState"_s).contains(u"Choose another board"_s), qPrintable(Mill::text(where, u"sourceState"_s)));
    QVERIFY(!Mill::shown(where, u"sourceOther"_s)); // there is none yet
    savePicture(work.window, u"mill-board-gone"_s);
    work.post();
    QVERIFY2(work.fixes().contains(u"Choose another board"_s), qPrintable(work.fixes().join(u", "_s)));
    work.cam().posts().dialog()->close();
    // Undo brings the board and the link back.
    work.project.undo();
    QVERIFY(work.settled());
    QVERIFY(Mill::text(where, u"sourceLine"_s).contains(u"linked"_s));
    work.project.redo();
    QVERIFY(work.make(u"add_layout"_s, {{u"type"_s, u"milled"_s}, {u"width"_s, 60}, {u"height"_s, 40}, {u"copper"_s, 1}}));
    QVERIFY(work.settled());
    auto *other = Mill::shown<QComboBox>(where, u"sourceOther"_s);
    QVERIFY(other);
    QCOMPARE(other->count(), 1);
    other->setCurrentIndex(0);
    emit other->activated(0);
    QVERIFY(work.settled());
    QCOMPARE(work.jobs().size(), 1);
    QVERIFY(Mill::text(where, u"sourceLine"_s).contains(u"linked"_s) || !work.cam().overview().findChild<QLabel *>(u"sourceState"_s)->text().isEmpty());
}

} // namespace

QTEST_MAIN(ViewportMillBoardTest)
#include "viewport_mill_board_test.moc"
