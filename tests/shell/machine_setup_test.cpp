// The machine setup in a window: an incomplete machine opens at its first missing value and keeps what was typed, a copy has neither the
// travel nor the air-cut test, the test file, its report, and the way to the space library (R-CAM-029, R-CAM-030, DLG-CAM-04).
#include "../core/cam/tried_machine.h"
#include "cam_shop.h"
#include "dialogs.h"
#include "library_space.h"
#include "machine_desk.h"
#include "machine_library.h"
#include "settings.h"

#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QScrollArea>
#include <QScrollBar>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

/** The job panel with "Desk mill (test)", whose travel nobody has entered, in the member's library. */
struct Setting : cam_shop::Shop {
    QTemporaryDir files, space;
    mutable int opened = 0;

    Setting() {
        mode().machineSetup().setWork({.askFolder = [this](QWidget &, const QString &) { return files.path(); },
                                       .askCut = [](QWidget &, const QString &) { return false; },
                                       .askExisting = [](QWidget &, const QStringList &) { return PostDialog::Existing::Cancel; },
                                       .openFolder = [this](const QString &) { ++opened; }});
        [&] {
            auto machine = kept(u"old-mill"_s);
            machine["name"_L1] = u"Desk mill (test)"_s;
            QVERIFY(QFile::remove(path(u"old-mill"_s)));
            machine["id"_L1] = u"desk-mill"_s;
            QFile own(path(u"desk-mill"_s));
            QVERIFY(own.open(QIODevice::WriteOnly) && own.write(QJsonDocument(machine).toJson()) > 0);
            own.close();
            go();
            QVERIFY(openPanel());
        }();
    }
    QString path(const QString &id) const { return folder.filePath(u"machines/%1.json"_s.arg(id)); }
    QJsonObject kept(const QString &id) const {
        QFile file(path(id));
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
    }
    bool isOpen() const { return mode().machineSetup().dialog() != nullptr; }
    MachineSetupDialog &dialog() const { return *mode().machineSetup().dialog(); }
    template <typename Widget> Widget *item(const QString &name) const { return dialog().findChild<Widget *>(name); }

    bool finish(const QString &id) const {
        choose(u"jobMachine"_s, id);
        QTest::mouseClick(&in<QPushButton>(u"jobMachineSetup"_s), Qt::LeftButton);
        return ready() && isOpen();
    }
    bool begin() const {
        auto &list = in<QComboBox>(u"jobMachine"_s);
        list.setCurrentIndex(list.count() - 1);
        emit list.activated(list.count() - 1);
        return ready() && isOpen();
    }
    void click(const QString &name) const {
        auto *button = item<QAbstractButton>(name);
        QVERIFY2(button && button->isVisible() && button->isEnabled(), qPrintable(name));
        button->click();
        QVERIFY(ready());
    }
    void type(const QString &name, const QString &text) const {
        auto *field = item<QLineEdit>(name);
        QVERIFY2(field && field->isVisible() && field->isEnabled(), qPrintable(name));
        field->setFocus();
        field->selectAll();
        QTest::keyClicks(field, text);
    }
    void next() const { click(u"setupNext"_s); }
    QString text(const QString &name) const { return item<QLineEdit>(name)->text(); }
    QString said(const QString &name) const { return words(dialog(), name); }
    void close() const {
        click(u"setupClose"_s);
        QVERIFY(!isOpen());
    }
    /** From the travel of a copy of the Shapeoko to its air-cut test. */
    void fillIn() const {
        type(u"setup-travel.x"_s, u"800"_s);
        type(u"setup-travel.y"_s, u"810"_s);
        type(u"setup-travel.z"_s, u"70"_s);
        next();
        QCOMPARE(dialog().step(), 3);
        next();
        QCOMPARE(dialog().step(), 4);
        next();
        QCOMPARE(dialog().step(), 5);
    }
    QString number() const { return dialog().setup().machine()["airCutTest"_L1].toString(); }
    void answer(const QString &wrongWay = {}, const QString &width = u"50"_s) const {
        for (const auto &axis : {u"X"_s, u"Y"_s, u"Z"_s})
            click(u"airCutWay"_s + axis + (axis == wrongWay ? u"No"_s : u"Yes"_s));
        type(u"airCutNumber"_s, number());
        type(u"airCutHeight"_s, u"20"_s);
        click(u"airCutRoundYes"_s);
        type(u"airCutWidth"_s, width);
        type(u"airCutDepth"_s, u"50"_s);
        click(u"airCutCheck"_s);
    }
    QStringList testFiles() const { return QDir(files.path()).entryList(QDir::Files, QDir::Name); }
};

} // namespace

class MachineSetupTest : public QObject {
    Q_OBJECT

private slots:
    // trace: R-CAM-029.TC-1, C7, C8, DLG-CAM-04.I1, I2, S1
    void an_incomplete_machine_opens_at_its_first_missing_value_and_keeps_what_was_typed() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        QCOMPARE(at.dialog().step(), 2);
        QVERIFY(at.item<QLineEdit>(u"setup-travel.x"_s)->hasFocus());
        QCOMPARE(at.text(u"setup-travel.x"_s), QString());
        QVERIFY(!at.item<QPushButton>(u"setupNext"_s)->isEnabled());
        QVERIFY(!at.said(u"setupWords-travel.x"_s).isEmpty());
        at.type(u"setup-travel.x"_s, u"800"_s);
        at.close();
        QCOMPARE(at.kept(u"desk-mill"_s)["travel"_L1]["x"_L1].toDouble(), 800.0);

        QVERIFY(at.finish(u"desk-mill"_s));
        QCOMPARE(at.dialog().step(), 2);
        QVERIFY(at.text(u"setup-travel.x"_s).startsWith("800"_L1));
        QVERIFY(at.item<QLineEdit>(u"setup-travel.y"_s)->hasFocus());
        QCOMPARE(at.text(u"setup-travel.y"_s), QString());
        at.close();
    }

    // trace: R-CAM-029.TC-2, C3, C4, DLG-CAM-04.E1
    void a_copy_has_neither_the_travel_nor_the_air_cut_test() {
        const Setting at;
        QVERIFY(at.begin());
        QCOMPARE(at.dialog().step(), 1);
        auto *start = at.item<QComboBox>(u"setupStart"_s);
        const int row = start->findText(u"Copy of Shapeoko 3 XL"_s);
        QVERIFY(row > 0);
        start->setCurrentIndex(row);
        emit start->activated(row);
        QVERIFY(at.ready());
        QVERIFY(at.said(u"setupStartNote"_s).contains("the air-cut test does not test them"_L1)); // the commands for a bit change
        at.type(u"setup-name"_s, u"Second mill"_s);
        at.next();
        QCOMPARE(at.dialog().step(), 2);
        for (const auto &axis : {u"x"_s, u"y"_s, u"z"_s})
            QCOMPARE(at.text(u"setup-travel."_s + axis), QString());
        QVERIFY(at.said(u"setupMissing"_s).isEmpty()); // that is on the last step
        const auto open = at.dialog().setup().answer()["open"_L1].toArray();
        QVERIFY(std::ranges::any_of(open, [](const QJsonValue &one) { return one["field"_L1].toString() == "airCut"_L1; }));
        at.close();

        QCOMPARE(at.in<QComboBox>(u"jobMachine"_s).currentText().section(u" ·"_s, 0, 0), u"Second mill"_s);
        QCOMPARE(at.in<QPushButton>(u"jobMachineSetup"_s).text(), u"Finish setup"_s);
    }

    // trace: R-CAM-029.C5, C6, DLG-CAM-04.S1
    void a_value_that_no_machine_has_is_refused() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        at.type(u"setup-travel.x"_s, u"5001"_s);
        QTest::keyClick(at.item<QLineEdit>(u"setup-travel.x"_s), Qt::Key_Tab);
        QVERIFY(at.ready());
        QVERIFY(at.said(u"setupWords-travel.x"_s).contains("5000"_L1));
        QVERIFY(!at.item<QPushButton>(u"setupNext"_s)->isEnabled());
        at.type(u"setup-travel.x"_s, u"800"_s);
        QTest::keyClick(at.item<QLineEdit>(u"setup-travel.x"_s), Qt::Key_Tab);
        QVERIFY(at.ready());
        QVERIFY(at.said(u"setupOther-travel.x"_s).contains("in"_L1));
        at.close();
    }

    // trace: R-ELEC-018.C1, DLG-CAM-04.E13
    void a_machine_has_its_own_hole_and_ring_for_a_jumper() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        for (const auto &[name, size] : {std::pair(u"setup-travel.x"_s, u"800"_s), std::pair(u"setup-travel.y"_s, u"810"_s), std::pair(u"setup-travel.z"_s, u"70"_s)})
            at.type(name, size);
        at.next();
        at.next(); // to the bits
        for (const auto &[name, size] : {std::pair(u"setup-jumperHole"_s, u"1"_s), std::pair(u"setup-jumperPad"_s, u"2.4"_s)}) {
            at.type(name, size);
            QTest::keyClick(at.item<QLineEdit>(name), Qt::Key_Tab);
            QVERIFY(at.ready());
        }
        at.close();
        QCOMPARE(at.kept(u"desk-mill"_s)["jumperHole"_L1].toDouble(), 1.0);
        QCOMPARE(at.kept(u"desk-mill"_s)["jumperPad"_L1].toDouble(), 2.4);
    }

    // trace: R-CAM-030.C4, C7, V1, R-CAM-029.V1, DLG-CAM-04.E8, E9, E10, S2
    void only_a_test_that_went_right_makes_the_machine_ready() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        QVERIFY(!at.item<QAbstractButton>(u"airCutWayXYes"_s)->isEnabled()); // nothing was run
        at.click(u"airCutSave"_s);
        QCOMPARE(at.testFiles().size(), 1);
        auto *lines = at.dialog().findChild<QScrollArea *>();
        if (qApp->devicePixelRatio() == 1.0) // the screen of the test is too narrow at 200 %
            QTRY_VERIFY(lines->widget()->width() <= lines->viewport()->width()); // no warning is cut off at the side
        QFile file(at.files.filePath(at.testFiles().first()));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto text = QString::fromUtf8(file.readAll());
        QVERIFY(!text.contains(QRegularExpression(u"^[^(;]*\\bM0?3\\b"_s, QRegularExpression::MultilineOption)));

        at.answer(u"X"_s);
        QVERIFY(at.said(u"airCutOutcome"_s).contains("X has been flipped. Run the test again before using this machine."_L1));
        const auto *outcome = at.item<QLabel>(u"airCutOutcome"_s);
        QTRY_COMPARE(outcome->visibleRegion().boundingRect().height(), outcome->height()); // also when it is below the edge of the window
        QVERIFY(!at.item<QAbstractButton>(u"airCutWayXYes"_s)->isEnabled()); // that test is used up
        const auto old = at.testFiles().first();
        at.click(u"airCutSave"_s);
        QCOMPARE(at.testFiles().size(), 2);
        QVERIFY(at.said(u"airCutOlder"_s).contains(old)); // the one not to run
        QVERIFY(at.testFiles().filter(at.number()).size() == 1);
        at.answer();
        at.next();
        QCOMPARE(at.dialog().step(), 6);
        QCOMPARE(at.said(u"setupResult"_s), u"Ready ✓"_s);
        QVERIFY(!at.item<QPushButton>(u"DLG-CAM-04.E11"_s)->isEnabled()); // there is no space
        at.next();
        QVERIFY(!at.isOpen());
        QCOMPARE(at.in<QPushButton>(u"jobMachineSetup"_s).text(), u"Change setup"_s);
        QVERIFY(!at.kept(u"desk-mill"_s)["airCut"_L1].toString().isEmpty());
    }

    // trace: R-CAM-030.C1, C9, DLG-CAM-04.E8, E9
    void the_dialog_tells_the_moves_of_the_file_in_their_order() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        at.click(u"airCutSave"_s);
        QFile file(at.files.filePath(at.testFiles().first()));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto moves = tried_machine::told(tried_machine::run(file.readAll().toStdString(), {}));
        QVERIFY(moves.size() > 10);
        const auto steps = at.said(u"airCutFirst"_s);
        QCOMPARE(QString::fromStdString(tried_machine::untold(steps.toStdString(), moves)), QString());
        QVERIFY(!steps.contains("6 seconds"_L1)); // a slow machine needs longer, and the file says how long
        QCOMPARE(QString::fromStdString(tried_machine::untold(steps.toStdString(), {"stop 3", "20 mm higher", "paper", "15 mm below its tip", "front-left corner", "only after the end of the file"})), QString());
        QVERIFY(at.said(u"airCutHow"_s).contains("less than 30 mm in any direction"_L1) && at.said(u"airCutHow"_s).contains("from its tip"_L1));
        QVERIFY(at.said(u"airCutMeasure"_s).contains("after the end of the file"_L1));
        const auto rules = steps + at.said(u"airCutStops"_s);
        for (const auto &rule : {"does not stand still after the first millimeter"_L1, "Take your hands away"_L1, "press resume"_L1, "more than 6 mm"_L1})
            QVERIFY2(rules.contains(rule), rule.data());
        QVERIFY(at.said(u"airCutMeasureZ"_s).contains("stop 2"_L1) && at.said(u"airCutMeasureZ"_s).contains("stop 3"_L1));
        QCOMPARE(at.said(u"airCutNumberFrom"_s), u"It is in the first line of the file on the controller."_s);
        at.close();
    }

    // trace: DLG-CAM-04.A1
    void every_step_opens_at_its_top_also_when_the_one_before_was_scrolled_down() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        auto *lines = at.dialog().findChild<QScrollArea *>();
        const auto *heading = at.item<QLabel>(u"setupHeading"_s);
        const auto isAtTop = [&] { return lines->verticalScrollBar()->value() == 0 && heading->visibleRegion().boundingRect().height() == heading->height(); };
        QTRY_VERIFY(isAtTop());
        at.type(u"setup-travel.x"_s, u"800"_s);
        at.type(u"setup-travel.y"_s, u"810"_s);
        at.type(u"setup-travel.z"_s, u"70"_s);
        for (int step = 3; step <= 6; ++step) {
            at.dialog().resize(at.dialog().width(), 260);
            QTRY_VERIFY(lines->verticalScrollBar()->maximum() > 0);
            lines->verticalScrollBar()->setValue(lines->verticalScrollBar()->maximum());
            at.next();
            QCOMPARE(at.dialog().step(), step);
            QTRY_VERIFY2(isAtTop(), qPrintable(u"step %1 at %2"_s.arg(step).arg(lines->verticalScrollBar()->value())));
            QTest::qWait(50); // and nothing moves it afterwards
            QVERIFY2(isAtTop(), qPrintable(u"step %1 later"_s.arg(step)));
        }
        at.click(u"setupBack"_s);
        QTRY_VERIFY(isAtTop());
        at.close();
    }

    // trace: R-CAM-030.C13, DLG-CAM-04.E8
    void a_bad_test_of_another_member_is_said_of_the_own_version() {
        Setting at;
        at.app.settings.setSpaceFolder(at.space.path());
        QVERIFY(at.ready());
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        at.click(u"airCutSave"_s);
        at.answer();
        const auto own = at.kept(u"desk-mill"_s);
        at.next();
        at.click(u"DLG-CAM-04.E11"_s);
        at.close();
        // Somebody else's test failed, and this member has a version beside the one of the space.
        QFile shared(at.space.filePath(u"machines/desk-mill.json"_s));
        QVERIFY(shared.open(QIODevice::ReadOnly));
        auto machine = QJsonDocument::fromJson(shared.readAll()).object();
        shared.close();
        machine["version"_L1] = 2;
        machine["airCut"_L1] = u"outstanding"_s;
        auto history = machine["history"_L1].toArray();
        history.append(QJsonObject{{u"version"_s, 2}, {u"who"_s, u"Grace"_s}, {u"date"_s, u"2027-01-02"_s}, {u"changes"_s, QJsonArray{QJsonObject{{u"what"_s, u"air-cut test"_s}, {u"old"_s, u"confirmed"_s}, {u"new"_s, u"failed: X went the wrong way"_s}}}}});
        machine["history"_L1] = history;
        QVERIFY(shared.open(QIODevice::WriteOnly | QIODevice::Truncate) && shared.write(QJsonDocument(machine).toJson()) > 0);
        shared.close();
        QFile mine(at.path(u"desk-mill"_s));
        QVERIFY(mine.open(QIODevice::WriteOnly) && mine.write(QJsonDocument(own).toJson()) > 0);
        mine.close();
        at.mode().machines().readAgain();
        QTRY_COMPARE(at.in<QPushButton>(u"jobMachineSetup"_s).text(), u"Finish setup"_s);
        QVERIFY(at.finish(u"desk-mill"_s));
        while (at.dialog().step() < 5)
            at.next();
        QVERIFY2(at.said(u"airCutState"_s).startsWith("Another member tested this machine, and the test failed: X went the wrong way (Grace, 2027-01-02)."_L1), qPrintable(at.said(u"airCutState"_s)));
        QVERIFY(!at.said(u"airCutState"_s).contains("is confirmed"_L1));
        at.close();
    }

    // trace: R-CAM-030.C12
    void a_test_that_nobody_reported_is_said_when_the_machine_is_opened_again() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        at.click(u"airCutSave"_s);
        at.close();
        QVERIFY(at.finish(u"desk-mill"_s));
        while (at.dialog().step() < 5)
            at.next();
        QVERIFY(at.said(u"airCutState"_s).contains("nobody has reported what it showed"_L1));
        at.answer();
        QVERIFY(!at.said(u"airCutState"_s).contains("reported"_L1));
        at.close();
    }

    // trace: R-CAM-030.C14
    void a_bad_result_that_cannot_be_saved_is_shown_and_the_machine_is_not_ready() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        at.click(u"airCutSave"_s);
        at.answer();
        at.click(u"airCutSave"_s);
        const QFileInfo machines(at.folder.filePath(u"machines"_s));
        const auto before = QFile::permissions(machines.filePath());
        QVERIFY(QFile::setPermissions(machines.filePath(), QFile::ReadOwner | QFile::ExeOwner));
        if (QFile probe(machines.filePath() + u"/probe"_s); probe.open(QIODevice::WriteOnly)) {
            probe.remove();
            QFile::setPermissions(machines.filePath(), before);
            QSKIP("this user may write everywhere");
        }
        at.answer(u"X"_s);
        QFile::setPermissions(machines.filePath(), before);
        QVERIFY(at.said(u"airCutOutcome"_s).contains("X has been flipped."_L1));
        QVERIFY(at.said(u"airCutProblem"_s).contains("until HackCAD is closed"_L1));
        QCOMPARE(at.kept(u"desk-mill"_s)["airCut"_L1].toString(), u"confirmed"_s); // the file could not change
        MachineLibrary library(at.app.settings);
        library.readAgain();
        QTRY_VERIFY(library.find(u"desk-mill"_s) && !library.isReading());
        QVERIFY(!library.find(u"desk-mill"_s)->missing.isEmpty());
        QTRY_VERIFY(at.in<QPushButton>(u"jobMachineSetup"_s).text() != u"Change setup"_s); // the panel behind the dialog knows it too
        at.close();
        QVERIFY(at.kept(u"desk-mill"_s)["airCut"_L1].toString() != u"confirmed"_s); // now it could be saved
    }

    // trace: R-CAM-030.C6, C7, DLG-CAM-04.E9, S3
    void a_machine_that_was_ready_can_fail_a_later_test_and_a_stopped_one_needs_no_sizes() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        at.click(u"airCutSave"_s);
        at.answer();
        QCOMPARE(at.kept(u"desk-mill"_s)["airCut"_L1].toString(), u"confirmed"_s);
        QVERIFY(!at.item<QAbstractButton>(u"airCutTooFar"_s)->isEnabled());
        at.click(u"airCutSave"_s);
        QCOMPARE(at.kept(u"desk-mill"_s)["airCut"_L1].toString(), u"confirmed"_s);
        at.item<QAbstractButton>(u"airCutTooFar"_s)->click();
        QVERIFY(!at.item<QAbstractButton>(u"airCutCheck"_s)->isEnabled()); // which test
        at.type(u"airCutNumber"_s, at.number());
        at.click(u"airCutCheck"_s);
        QCOMPARE(at.dialog().step(), 2);
        QVERIFY(at.said(u"setupProblem"_s).startsWith("The machine went much too far."_L1));
        QVERIFY(at.said(u"setupProblem"_s).contains("steps per millimeter"_L1));
        QVERIFY(at.kept(u"desk-mill"_s)["airCut"_L1].toString() != u"confirmed"_s);
        at.close();
    }

    // trace: R-CAM-030.C6, DLG-CAM-04.S3
    void a_square_of_a_wrong_size_leads_back_to_the_units() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        at.click(u"airCutSave"_s);
        at.answer({}, u"1.97"_s);
        QCOMPARE(at.dialog().step(), 2);
        QVERIFY(at.said(u"setupProblem"_s).startsWith("The square is 1.97 mm instead of 50 mm. The units are probably wrong."_L1));
        at.close();
        QVERIFY(at.kept(u"desk-mill"_s)["airCut"_L1].toString() != u"confirmed"_s);
    }

    // trace: R-CAM-030.C8, DLG-CAM-04.S4
    void a_machine_that_is_not_ready_says_what_is_missing() {
        const Setting at;
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        at.next();
        QCOMPARE(at.said(u"setupResult"_s), u"Not ready"_s);
        QVERIFY(at.said(u"setupMissing"_s).contains("You can plan and simulate with this machine, but not post"_L1));
        QVERIFY(at.said(u"setupMissing"_s).startsWith("Step 5: "_L1));
        at.close();
    }

    // trace: R-CAM-029.C9, C11, C12, DLG-CAM-04.E11
    void a_ready_machine_goes_to_the_space_with_the_name_of_the_member() {
        Setting at;
        at.app.settings.setSpaceFolder(at.space.path());
        QVERIFY(at.ready());
        QVERIFY(at.finish(u"desk-mill"_s));
        at.fillIn();
        at.click(u"airCutSave"_s);
        at.answer();
        at.next();
        at.click(u"DLG-CAM-04.E11"_s);
        QVERIFY2(at.said(u"setupShareNote"_s).startsWith("Saved to the space library."_L1), qPrintable(at.said(u"setupShareNote"_s)));
        QFile shared(at.space.filePath(u"machines/desk-mill.json"_s));
        QVERIFY(shared.open(QIODevice::ReadOnly));
        const auto machine = QJsonDocument::fromJson(shared.readAll()).object();
        QCOMPARE(machine["history"_L1].toArray().last()["who"_L1].toString(), LibrarySpace::who());
        QVERIFY(at.said(u"setupHistory"_s).contains(LibrarySpace::who()));
        at.close();
    }

    // trace: R-CAM-029.C8
    void closing_an_untouched_new_machine_leaves_nothing() {
        const Setting at;
        QVERIFY(at.begin());
        at.close();
        QCOMPARE(QDir(at.folder.filePath(u"machines"_s)).entryList(QDir::Files), QStringList{u"desk-mill.json"_s});
        QCOMPARE(at.in<QComboBox>(u"jobMachine"_s).currentData().toString(), u"shapeoko-3-xl"_s);
    }
};

QTEST_MAIN(MachineSetupTest)
#include "machine_setup_test.moc"
