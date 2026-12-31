// Cuts of a job in the window: the tool library, the bit that is recommended, what another one changes, the numbers of Gentle, Normal
// and Fast, and the tool numbers (R-CAM-005 TC-3, R-CAM-007 TC-4, R-CAM-008 TC-4, SCR-CAM-02, SCR-CAM-06).
#include "bit_editor.h"
#include "bit_library.h"
#include "cam_bits.h"
#include "cam_mode.h"
#include "cam_shop.h"
#include "cut_panel.h"
#include "job_overview.h"
#include "joinery_table.h"
#include "length_field.h"
#include "post_desk.h"
#include "project_types.h"
#include "rate_field.h"
#include "settings_dialog.h"
#include "setup_tree.h"
#include "tool_library_dialog.h"
#include "tool_register.h"
#include "viewport_fixture.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDate>
#include <QDir>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QRadioButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::run;

// The table top with a job on the Shapeoko, and a space folder with bits in its drawers.
struct Bench : cam_shop::Shop {
    QTemporaryDir space;

    explicit Bench(const QList<cam_bits::Drawer> &drawers = cam_bits::twelve()) {
        [&] {
            for (const auto &drawer : drawers)
                QVERIFY(cam_bits::fill(space.path(), drawer));
            app.settings.setSpaceFolder(space.path());
            go();
            QVERIFY(create());
        }();
    }
    CutPanel &cut() const { return mode().cut(); }
    template <typename Widget> Widget &part(const QString &name) const { return *cut().findChild<Widget *>(name); }
    QString says(const QString &name) const { return words(cut(), name); }
    bool press(const QString &name) const {
        auto *button = cut().findChild<QPushButton *>(name);
        if (!button || !button->isVisible() || !button->isEnabled())
            return false;
        button->click();
        return ready();
    }
    void pick(const QString &list, const QString &id) const {
        auto &box = part<QComboBox>(list);
        const int row = box.findData(id);
        QVERIFY2(row >= 0, qPrintable(id));
        box.setCurrentIndex(row);
        emit box.activated(row);
        QVERIFY(ready());
    }
    void begin(const QString &type) const {
        overview().findChild<QPushButton *>(u"camPlanCut"_s)->click();
        QVERIFY(ready());
        QVERIFY(cut().isVisible());
        pick(u"cutType"_s, type);
    }
    const QJsonObject operation(int number = 0) const { // NOLINT(readability-const-return-type): or [] would write into it
        return job()["setups"_L1].toArray().at(0)["operations"_L1].toArray().at(number).toObject();
    }
    QStringList operations() const {
        QStringList types;
        for (const auto &one : job()["setups"_L1].toArray().at(0)["operations"_L1].toArray())
            types << one["type"_L1].toString();
        return types;
    }
    QStringList tools() const {
        QStringList names;
        for (const auto &tool : job()["tools"_L1].toArray())
            names << u"T%1 %2"_s.arg(tool["number"_L1].toInt()).arg(tool["name"_L1].toString());
        return names;
    }
    ToolLibraryDialog *library() const { return window.findChild<ToolLibraryDialog *>(); }
};

bool isRead(const BitLibrary &bits) {
    return QTest::qWaitFor([&] { return !bits.isReading() && bits.state() != "waiting"_L1; }, 30000);
}

QTableWidget &tableOf(const ToolLibraryDialog &library, const QString &clause) { return *library.findChild<QTableWidget *>(clause); }

QString textIn(const QTableWidget &table, int row, int column) { return table.item(row, column)->text(); }

} // namespace

class ViewportCutTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void awayFromTheSpaceFolder();
    void theListsAreFilteredAndSorted();
    void aBitIsAddedToADrawer();
    void aSizeThatCannotBe();
    void theLibraryWithoutAProject();
    void theRecommendedBit();
    void theNumbersOfTheThreePresets();
    void fastSaysThatItIsAboveThePublishedFeed();
    void aNumberThatTheMachineCannotDo();
    void aBitWithoutAChipLoad();
    void theBitThatIsMissing();
    void aBitThatIsAddedForTheCut();
    void anotherBitForACut();
    void escapeAndUndo();
    void theToolsAreNumberedAgain();
};

VIEWPORT_INIT_TEST_CASE(ViewportCutTest)

// trace: R-CAM-005.TC-3, C5, C6, C7, SCR-CAM-06.E1, SCR-CAM-06.E2
void ViewportCutTest::awayFromTheSpaceFolder() {
    const QTemporaryDir member, both;
    const auto space = both.filePath(u"space"_s);
    QVERIFY(cam_bits::fill(space));
    Settings settings;
    settings.setProfileFolder(member.path());
    settings.setSpaceFolder(space);
    {
        BitLibrary once(settings);
        once.readAgain();
        QVERIFY(isRead(once));
        QCOMPARE(once.state(), u"reached"_s);
    }
    QVERIFY(QDir().rename(space, both.filePath(u"away"_s)));

    BitLibrary bits(settings);
    ToolLibraryDialog library(bits);
    library.show();
    QVERIFY(isRead(bits));
    QCOMPARE(bits.state(), u"offline"_s);
    const auto &owned = tableOf(library, u"SCR-CAM-06.E1"_s), &rest = tableOf(library, u"SCR-CAM-06.E2"_s);
    QCOMPARE(owned.rowCount(), 12);
    QStringList drawers;
    for (int row = 0; row < owned.rowCount(); ++row)
        drawers << textIn(owned, row, 1);
    QCOMPARE(drawers, (QStringList{u"A1"_s, u"A2"_s, u"B1"_s, u"B1"_s, u"B2"_s, u"B3"_s, u"B3"_s, u"B4"_s, u"B5"_s, u"C1"_s, u"C1"_s, u"C2"_s}));
    QCOMPARE(rest.rowCount(), 6);
    QCOMPARE(textIn(rest, 0, 1), u"Not in the space"_s);
    QVERIFY(owned.mapTo(&library, QPoint()).y() < rest.mapTo(&library, QPoint()).y());
    const auto today = QLocale().toString(QDate::currentDate(), QLocale::LongFormat);
    const auto *state = library.findChild<QLabel *>(u"bitsState"_s);
    QVERIFY(state->isVisible());
    QCOMPARE(state->text(), u"The space folder cannot be reached. This is the copy of %1."_s.arg(today));
}

// trace: R-CAM-005.C7, SCR-CAM-06.A1
void ViewportCutTest::theListsAreFilteredAndSorted() {
    const QTemporaryDir member, space;
    QVERIFY(cam_bits::fill(space.path()));
    Settings settings;
    settings.setProfileFolder(member.path());
    settings.setSpaceFolder(space.path());
    BitLibrary bits(settings);
    ToolLibraryDialog library(bits);
    library.show();
    QVERIFY(isRead(bits));
    auto &owned = tableOf(library, u"SCR-CAM-06.E1"_s);
    QCOMPARE(owned.rowCount(), 12);
    const auto choose = [&](const QString &list, const QString &data) {
        auto &box = *library.findChild<QComboBox *>(list);
        box.setCurrentIndex(box.findData(data));
        emit box.activated(box.currentIndex());
    };
    choose(u"bitsOfType"_s, u"v_bit"_s);
    QCOMPARE(owned.rowCount(), 2);
    choose(u"bitsOfType"_s, u"flat"_s);
    choose(u"bitsOfSize"_s, u"1/8 in"_s);
    QCOMPARE(owned.rowCount(), 2);
    QCOMPARE(textIn(owned, 0, 0), u"1/8 in flat"_s);
    choose(u"bitsOfType"_s, {});
    choose(u"bitsOfSize"_s, {});

    // By size and not by the letters of the text: 1/16, 1/8, 1/4, 1/2 and 1 in.
    owned.sortByColumn(3, Qt::AscendingOrder);
    QCOMPARE(textIn(owned, 0, 3), u"1/16 in"_s);
    QCOMPARE(textIn(owned, 1, 3), u"1/8 in"_s);
    QCOMPARE(textIn(owned, 11, 3), u"1 in"_s);
    owned.setFocus();
    owned.selectRow(0);
    QTest::keyClick(&owned, Qt::Key_Down);
    QCOMPARE(library.findChild<QLabel *>(u"bitHeading"_s)->text(), textIn(owned, 1, 0));
}

// trace: R-CAM-005.C1, C3, C5, SCR-CAM-06.E3
void ViewportCutTest::aBitIsAddedToADrawer() {
    const QTemporaryDir member;
    Settings settings;
    settings.setProfileFolder(member.path());
    settings.setSpaceFolder({});
    BitLibrary bits(settings);
    ToolLibraryDialog library(bits);
    library.show();
    QVERIFY(isRead(bits));
    QCOMPARE(library.findChild<QLabel *>(u"bitsState"_s)->text(), u"Connect the space library to see what is in the drawers: Settings, Files, Space folder."_s);
    QCOMPARE(tableOf(library, u"SCR-CAM-06.E1"_s).rowCount(), 0);
    QCOMPARE(tableOf(library, u"SCR-CAM-06.E2"_s).rowCount(), 18);
    QVERIFY(library.choose(u"carbide3d-201"_s));
    QVERIFY(library.findChild<QLabel *>(u"bitOrigin"_s)->text().contains(u"checked 2026-12-28"_s));
    QCOMPARE(library.findChild<QLineEdit *>(u"bit-diameter"_s)->text(), u"1/4"_s);
    auto &save = *library.findChild<QPushButton *>(u"saveBit"_s);
    QCOMPARE(save.text(), u"Add to library"_s);
    library.findChild<QLineEdit *>(u"bitName"_s)->setText(u"Everyday 1/4"_s);
    library.findChild<QLineEdit *>(u"bitDrawer"_s)->setText(u"D7"_s);
    save.click();
    QVERIFY(isRead(bits));
    const auto &owned = tableOf(library, u"SCR-CAM-06.E1"_s);
    QCOMPARE(owned.rowCount(), 1);
    QCOMPARE(textIn(owned, 0, 0), u"Everyday 1/4"_s);
    QCOMPARE(textIn(owned, 0, 1), u"D7"_s);
    QCOMPARE(save.text(), u"Save"_s);
    QCOMPARE(bits.find(u"carbide3d-201"_s)["diameter"_L1].toDouble(), 0.25);

    library.findChild<QPushButton *>(u"removeBit"_s)->click();
    QVERIFY(isRead(bits));
    QCOMPARE(owned.rowCount(), 0);
    QCOMPARE(tableOf(library, u"SCR-CAM-06.E2"_s).rowCount(), 18);
}

// trace: R-CAM-005.C2, SCR-CAM-06.S2
void ViewportCutTest::aSizeThatCannotBe() {
    const QTemporaryDir member;
    Settings settings;
    settings.setProfileFolder(member.path());
    settings.setSpaceFolder({});
    BitLibrary bits(settings);
    ToolLibraryDialog library(bits);
    library.show();
    QVERIFY(isRead(bits));
    QVERIFY(library.choose(u"carbide3d-201"_s));
    auto &problem = *library.findChild<QLabel *>(u"bitProblem"_s);
    auto &length = *library.findChild<QLineEdit *>(u"bit-cuttingLength"_s);
    length.setText(u"2"_s);
    library.findChild<QPushButton *>(u"saveBit"_s)->click();
    QVERIFY(isRead(bits));
    QVERIFY(problem.isVisible());
    QVERIFY2(problem.text().contains(u"cutting length cannot be longer than the reach"_s), qPrintable(problem.text()));
    QCOMPARE(tableOf(library, u"SCR-CAM-06.E1"_s).rowCount(), 0);
    QCOMPARE(length.text(), u"2"_s); // it stays to be put right
    length.setText(u"soon"_s);
    library.findChild<QPushButton *>(u"saveBit"_s)->click();
    QVERIFY(problem.text().contains(u"Cutting length"_s));
}

// trace: SCR-CAM-06.I1, DLG-SHELL-03.E9
void ViewportCutTest::theLibraryWithoutAProject() {
    const QTemporaryDir member;
    Settings settings;
    settings.setProfileFolder(member.path());
    ProjectTypes types(settings);
    SettingsDialog dialog(settings, types);
    dialog.show();
    auto *button = dialog.findChild<QPushButton *>(u"openToolLibrary"_s);
    QVERIFY(button);
    button->click();
    const auto *library = dialog.findChild<ToolLibraryDialog *>();
    QVERIFY(library && library->isVisible());
    QVERIFY(QTest::qWaitFor([&] { return tableOf(*library, u"SCR-CAM-06.E2"_s).rowCount() == 18; }, 30000));
    QVERIFY(!library->findChild<QPushButton *>(u"useBit"_s)->isVisible());
    QVERIFY(!library->findChild<QWidget *>(u"SCR-CAM-06.E4"_s)->isVisible());
}

// trace: R-CAM-006.TC-4, C5, C8, SCR-CAM-02.E3, SCR-CAM-02.E4, R-CAM-008.C6
void ViewportCutTest::theRecommendedBit() {
    const Bench shop;
    shop.begin(u"pocket"_s);
    shop.pick(u"cutMaterial"_s, u"plywood"_s);
    shop.type(shop.part<LengthField>(u"cut-narrowest"_s), u"3/4 in"_s);
    shop.type(shop.part<LengthField>(u"cutDepth"_s), u"1/2 in"_s);
    QVERIFY(shop.says(u"cutBit"_s).startsWith("1/4 in"_L1));
    QVERIFY(shop.says(u"cutBitPlace"_s).startsWith("B"_L1));
    QVERIFY2(shop.says(u"SCR-CAM-02.E4"_s).contains(u"3/4 in"_s), qPrintable(shop.says(u"SCR-CAM-02.E4"_s)));
    QVERIFY(!shop.part<QWidget>(u"SCR-CAM-02.E6"_s).isVisible());
    // The lines of explanation have the height that their words need.
    for (const auto &line : {u"cutLine"_s, u"SCR-CAM-02.E4"_s, u"cutCareful"_s}) {
        const auto &label = shop.part<QLabel>(line);
        QTRY_VERIFY2(label.height() >= label.heightForWidth(label.width()), qPrintable(line));
    }

    // It is only recommended until somebody takes it.
    const auto name = shop.says(u"cutBit"_s);
    QVERIFY(shop.press(u"cutUseBit"_s));
    QVERIFY(!shop.part<QPushButton>(u"cutUseBit"_s).isVisible());
    QVERIFY(shop.press(u"cutOk"_s));
    QVERIFY(!shop.cut().isVisible());
    QCOMPARE(shop.operation()["toolName"_L1].toString(), name);
    QCOMPARE(shop.tools(), QStringList{u"T1 "_s + name});
    QCOMPARE(shop.words(shop.overview(), u"camTools"_s), u"T1 "_s + name);
    QCOMPARE(shop.job()["material"_L1]["id"_L1].toString(), u"plywood"_s);
}

// trace: R-CAM-007.TC-4, TC-5, C1, C2, C11, C12, C14, SCR-CAM-02.E5, SCR-CAM-02.A1
void ViewportCutTest::theNumbersOfTheThreePresets() {
    Bench shop({});
    QVERIFY(run(shop.project, u"set_units"_s, {{u"units"_s, u"mm"_s}}));
    QVERIFY(cam_bits::write(shop.space.path(), {{u"id"_s, u"feeder"_s}, {u"name"_s, u"Feeder"_s}, {u"type"_s, u"flat"_s}, {u"unit"_s, u"mm"_s}, {u"diameter"_s, 6}, {u"cuttingLength"_s, 20},
                                                {u"reach"_s, 25}, {u"shank"_s, 6}, {u"flutes"_s, 2}, {u"drawer"_s, u"B3"_s},
                                                {u"cutting"_s, QJsonObject{{u"softwood"_s, QJsonObject{{u"chipLoad"_s, 0.05}, {u"depthPerPass"_s, 3}, {u"speed"_s, 18000}}}}}}));
    shop.begin(u"pocket"_s);
    shop.pick(u"cutMaterial"_s, u"softwood"_s);
    shop.type(shop.part<LengthField>(u"cutDepth"_s), u"9 mm"_s);
    QCOMPARE(shop.says(u"cutBit"_s), u"Feeder"_s);
    const auto numbers = [&] {
        QStringList texts;
        for (const auto &name : {u"cutSpeed"_s, u"cutFeed"_s, u"cutPlunge"_s}) {
            const auto &field = shop.part<RateField>(name);
            texts << (field.isVisible() ? field.text() : QString());
        }
        return texts << shop.says(u"cutChipLoad"_s);
    };
    QVERIFY(shop.part<QRadioButton>(u"preset-normal"_s).isChecked());
    QCOMPARE(numbers(), (QStringList{u"18000 rpm"_s, u"1800 mm/min"_s, u"540 mm/min"_s, u"0.050 mm"_s}));
    QCOMPARE(shop.says(u"cutPasses"_s), u"3 passes"_s);
    QCOMPARE(shop.part<QRadioButton>(u"preset-gentle"_s).accessibleName(), u"Gentle, 1260 mm/min"_s);
    QCOMPARE(shop.part<QRadioButton>(u"preset-fast"_s).accessibleName(), u"Fast, 2250 mm/min"_s);
    shop.part<QRadioButton>(u"preset-fast"_s).click();
    QVERIFY(shop.ready());
    // Nobody published these numbers, so it does not say so.
    QCOMPARE(shop.says(u"cutOver"_s), u"Fast: 25 % above what the chip load of this bit gives, which is 1800 mm/min at this spindle speed."_s);
    shop.part<QRadioButton>(u"preset-gentle"_s).click();
    QVERIFY(shop.ready());
    QCOMPARE(numbers(), (QStringList{u"18000 rpm"_s, u"1260 mm/min"_s, u"378 mm/min"_s, u"0.050 mm"_s}));
    QVERIFY(shop.part<LengthField>(u"cutPerPass"_s).length() < 3); // it cuts less at once
    QVERIFY(shop.says(u"cutCareful"_s).startsWith("Nobody has cut with these numbers here yet."_L1));

    QVERIFY(shop.press(u"cutUseBit"_s));
    QVERIFY(shop.press(u"cutOk"_s));
    QCOMPARE(shop.operation()["settings"_L1]["preset"_L1].toString(), u"gentle"_s);
}

// trace: R-CAM-007.TC-6, C15
void ViewportCutTest::fastSaysThatItIsAboveThePublishedFeed() {
    const Bench shop({{u"carbide3d-201"_s, u"1/4 in upcut"_s, u"B3"_s}});
    shop.begin(u"pocket"_s);
    shop.pick(u"cutMaterial"_s, u"plywood"_s);
    const auto &over = shop.part<QLabel>(u"cutOver"_s);
    const auto choose = [&](const QString &preset) {
        shop.part<QRadioButton>(u"preset-"_s + preset).click();
        QVERIFY(shop.ready());
    };
    QVERIFY(!over.isVisible());
    choose(u"fast"_s);
    QVERIFY(over.isVisible());
    QCOMPARE(over.text(), u"Fast: 25 % above the published feed, which is 100.1 in/min at this spindle speed."_s);
    QTRY_VERIFY(over.height() >= over.heightForWidth(over.width()));
    QVERIFY(over.mapTo(&shop.cut(), QPoint()).y() > shop.part<RateField>(u"cutFeed"_s).mapTo(&shop.cut(), QPoint()).y());
    QVERIFY(over.mapTo(&shop.cut(), QPoint()).y() < shop.part<RateField>(u"cutPlunge"_s).mapTo(&shop.cut(), QPoint()).y());
    choose(u"gentle"_s);
    QVERIFY(!over.isVisible());
    choose(u"normal"_s);
    QVERIFY(!over.isVisible());

    // A typed feed says it as well.
    auto &feed = shop.part<RateField>(u"cutFeed"_s);
    feed.setFocus();
    feed.selectAll();
    QTest::keyClicks(&feed, u"150"_s);
    QTest::keyClick(&feed, Qt::Key_Return);
    QVERIFY(shop.ready());
    QCOMPARE(over.text(), u"This feed is 50 % above the published one, which is 100.1 in/min at this spindle speed."_s);
}

// trace: R-CAM-007.C9, C10, C5
void ViewportCutTest::aNumberThatTheMachineCannotDo() {
    const Bench shop;
    shop.begin(u"pocket"_s);
    shop.pick(u"cutMaterial"_s, u"softwood"_s);
    QVERIFY(shop.press(u"cutUseBit"_s));
    auto &speed = shop.part<RateField>(u"cutSpeed"_s);
    const auto before = speed.rate();
    const auto enter = [&](RateField &field, const QString &text) {
        field.setFocus();
        field.selectAll();
        QTest::keyClicks(&field, text);
        QTest::keyClick(&field, Qt::Key_Return);
        QVERIFY(shop.ready());
    };
    enter(speed, u"60000"_s);
    QVERIFY(speed.problem().contains(u"30000"_s) || speed.problem().contains(u"30,000"_s));
    QCOMPARE(speed.rate(), before);
    shop.part<QPushButton>(u"cutOk"_s).click();
    QVERIFY(shop.cut().isVisible());
    QVERIFY(shop.says(u"cutProblem"_s).startsWith("Spindle speed"_L1));
    enter(speed, u"16000"_s);
    QVERIFY(speed.problem().isEmpty());
    QCOMPARE(speed.rate(), std::optional(16000.0));
    QVERIFY(shop.press(u"cutOk"_s));
    QCOMPARE(shop.operation()["settings"_L1]["spindleSpeed"_L1].toDouble(), 16000.0);
}

// trace: R-CAM-007.C7, C8
void ViewportCutTest::aBitWithoutAChipLoad() {
    const Bench shop({{u"carbide3d-302"_s, u"60° V-bit"_s, u"A1"_s}});
    shop.begin(u"engrave"_s);
    shop.pick(u"cutMaterial"_s, u"brass"_s);
    QVERIFY(shop.press(u"cutUseBit"_s));
    QCOMPARE(shop.part<RateField>(u"cutFeed"_s).rate(), std::nullopt);
    QVERIFY2(shop.says(u"cutAsk"_s).startsWith(u"60° V-bit has no chip load for brass."_s), qPrintable(shop.says(u"cutAsk"_s)));
}

// trace: R-CAM-008.C1, C3, C4, C5, SCR-CAM-02.E6, SCR-CAM-02.S2, SCR-CAM-02.A2
void ViewportCutTest::theBitThatIsMissing() {
    const Bench shop;
    shop.begin(u"countersink"_s);
    shop.type(shop.part<LengthField>(u"cut-hole"_s), u"0.201 in"_s); // for a #10 screw
    shop.type(shop.part<LengthField>(u"cut-head"_s), u"0.385 in"_s);
    auto &angle = shop.part<QLineEdit>(u"cut-angle"_s);
    angle.setText(u"82"_s);
    emit angle.editingFinished();
    QVERIFY(shop.ready());
    QVERIFY(shop.part<QWidget>(u"SCR-CAM-02.E6"_s).isVisible());
    QVERIFY(!shop.part<QWidget>(u"SCR-CAM-02.E3"_s).isVisible());
    QVERIFY2(shop.says(u"cutNeeds"_s).contains(u"82°"_s), qPrintable(shop.says(u"cutNeeds"_s)));
    const auto effect = shop.says(u"cutEffect-carbide3d-301"_s);
    QVERIFY2(effect.contains(u"0.01 in"_s), qPrintable(effect));
    const auto &instead = shop.part<QPushButton>(u"cutInstead-carbide3d-301"_s);
    QCOMPARE(instead.text(), u"Use 90° V-bit · Safe choice"_s);

    // Nothing is taken by itself: without an answer the cut waits for its bit.
    QVERIFY(shop.press(u"cutOk"_s));
    QCOMPARE(shop.operation()["state"_L1].toString(), u"needs_bit"_s);
    QVERIFY(shop.tools().isEmpty());
    auto &tree = shop.overview().setups();
    tree.setCurrentItem(tree.topLevelItem(0)->child(0));
    QTest::keyClick(&tree, Qt::Key_Return);
    QVERIFY(shop.ready());
    QVERIFY(shop.press(u"cutInstead-carbide3d-301"_s));
    QCOMPARE(shop.says(u"cutBit"_s), u"90° V-bit"_s);
    QVERIFY(shop.press(u"cutOk"_s));
    QCOMPARE(shop.operation()["toolName"_L1].toString(), u"90° V-bit"_s);
    QVERIFY(shop.operation()["state"_L1].toString() != u"needs_bit"_s);
}

// trace: R-CAM-008.C2, SCR-CAM-06.I2
void ViewportCutTest::aBitThatIsAddedForTheCut() {
    const Bench shop;
    shop.begin(u"countersink"_s);
    shop.type(shop.part<LengthField>(u"cut-head"_s), u"1/2 in"_s);
    auto &angle = shop.part<QLineEdit>(u"cut-angle"_s);
    angle.setText(u"82°"_s);
    emit angle.editingFinished();
    QVERIFY(shop.ready());
    QVERIFY(shop.press(u"cutAddBit"_s));
    auto *library = shop.library();
    QVERIFY(library && library->isVisible());
    QCOMPARE(library->findChild<QComboBox *>(u"bitType"_s)->currentData().toString(), u"countersink"_s);
    const auto field = [&](const char *name) { return library->findChild<QLineEdit *>(QLatin1StringView(name)); };
    QCOMPARE(field("bit-angle")->text(), u"82"_s);
    QCOMPARE(field("bit-diameter")->text(), u"1/2"_s);
    field("bitName")->setText(u"82° countersink"_s);
    field("bitDrawer")->setText(u"C4"_s);
    field("bit-cuttingLength")->setText(u"1/4"_s);
    field("bit-reach")->setText(u"1"_s);
    field("bit-shank")->setText(u"1/4"_s);
    library->findChild<QPushButton *>(u"saveBit"_s)->click();
    QVERIFY(shop.ready());
    QVERIFY2(library->findChild<QLabel *>(u"bitProblem"_s)->isHidden(), qPrintable(library->findChild<QLabel *>(u"bitProblem"_s)->text()));
    auto &use = *library->findChild<QPushButton *>(u"useBit"_s);
    QVERIFY(use.isVisible() && use.isEnabled());
    use.click();
    QVERIFY(shop.ready());
    QCOMPARE(shop.says(u"cutBit"_s), u"82° countersink"_s);
    QVERIFY(!shop.part<QWidget>(u"SCR-CAM-02.E6"_s).isVisible());
}

// trace: SCR-CAM-06.I1, SCR-CAM-02.E3
void ViewportCutTest::anotherBitForACut() {
    const Bench shop;
    shop.begin(u"pocket"_s);
    shop.type(shop.part<LengthField>(u"cutDepth"_s), u"1/4 in"_s);
    QVERIFY(shop.press(u"cutOtherBit"_s));
    auto *library = shop.library();
    QVERIFY(library && library->isVisible());
    const auto &use = *library->findChild<QPushButton *>(u"useBit"_s);
    QVERIFY(library->choose(u"carbide3d-111"_s)); // the space does not have it
    QVERIFY(!use.isEnabled());
    QVERIFY(library->choose(u"carbide3d-102"_s));
    QVERIFY(use.isEnabled());
    library->findChild<QPushButton *>(u"useBit"_s)->click();
    QVERIFY(shop.ready());
    QCOMPARE(shop.says(u"cutBit"_s), u"1/8 in flat"_s);
    QVERIFY(shop.says(u"SCR-CAM-02.E4"_s).startsWith("Recommended is "_L1));
    QCOMPARE(shop.part<QPushButton>(u"cutUseBit"_s).text(), u"Use the recommended bit"_s);
}

// trace: SCR-CAM-02.I2
void ViewportCutTest::escapeAndUndo() {
    const Bench shop;
    shop.begin(u"pocket"_s);
    QTest::keyClick(&shop.window, Qt::Key_Escape);
    QVERIFY(shop.ready());
    QVERIFY(!shop.cut().isVisible());
    QCOMPARE(shop.operations(), QStringList{u"contour"_s}); // which came from the model

    // The cut and the material of the job are one step.
    shop.begin(u"pocket"_s);
    shop.pick(u"cutMaterial"_s, u"mdf"_s);
    QVERIFY(shop.press(u"cutUseBit"_s));
    QVERIFY(shop.press(u"cutOk"_s));
    QCOMPARE(shop.job()["material"_L1]["id"_L1].toString(), u"mdf"_s);
    shop.project.undo();
    QVERIFY(shop.ready());
    QVERIFY(shop.job()["material"_L1]["id"_L1].toString() != u"mdf"_s);
    QCOMPARE(shop.operations(), QStringList{u"contour"_s}); // which came from the model
}

// trace: R-CAM-008.TC-4, C7, C8, C9, SCR-CAM-06.E4, SCR-CAM-02.I3
void ViewportCutTest::theToolsAreNumberedAgain() {
    Bench shop;
    const auto add = [&](const QString &type, const QString &bit) {
        return run(shop.project, u"add_operation"_s, {{u"setup"_s, u"setup-1"_s}, {u"type"_s, type}, {u"bit"_s, shop.mode().bits().find(bit)}});
    };
    shop.mode().bits().readAgain();
    QVERIFY(isRead(shop.mode().bits()));
    for (const auto &[type, bit] : {std::pair{u"pocket"_s, u"carbide3d-201"_s}, {u"v_carve"_s, u"carbide3d-302"_s}, {u"pocket"_s, u"carbide3d-102"_s}, {u"pocket"_s, u"carbide3d-112"_s},
                                    {u"countersink"_s, u"carbide3d-301"_s}})
        QVERIFY(add(type, bit));
    for (int i = int(shop.operations().size()) - 1; i >= 0; --i)
        if (shop.operation(i)["toolName"_L1].toString() == "1/16 in flat"_L1)
            QVERIFY(run(shop.project, u"delete_operation"_s, {{u"operation"_s, shop.operation(i)["id"_L1]}}));
    QVERIFY(shop.ready());
    QCOMPARE(shop.tools(), (QStringList{u"T1 1/4 in flat upcut"_s, u"T2 60° V-bit"_s, u"T3 1/8 in flat"_s, u"T5 90° V-bit"_s}));
    QCOMPARE(shop.words(shop.overview(), u"camToolGap"_s), u"Tool numbers skip from T3 to T5"_s);
    QJsonArray machines; // as the tab asks: the files belong to the machine too
    for (const auto &machine : shop.mode().machines().machines())
        machines.append(machine.read);
    const auto read = shop.project.query(u"jobs"_s, QJsonDocument(QJsonObject{{u"machines"_s, machines}}).toJson()).value_or(QByteArray());
    PostedFiles files;
    files.key = QJsonDocument::fromJson(read)["jobs"_L1][0]["postKey"_L1].toString();
    shop.mode().posts().remember(shop.job()["id"_L1].toString(), files);
    QVERIFY(shop.ready());
    QVERIFY(shop.words(shop.overview(), u"camPostedOld"_s).isEmpty());

    shop.overview().findChild<QPushButton *>(u"camRenumber"_s)->click();
    QVERIFY(shop.ready());
    const QStringList numbered{u"T1 1/4 in flat upcut"_s, u"T2 1/8 in flat"_s, u"T3 90° V-bit"_s, u"T4 60° V-bit"_s}; // in the order of the cuts
    QCOMPARE(shop.tools(), numbered); // which the setup sheet will print
    QCOMPARE(shop.words(shop.overview(), u"camTools"_s), numbered.join(u'\n'));
    auto &tree = shop.overview().setups();
    const auto row = shop.operations().indexOf(u"countersink"_s);
    QVERIFY2(tree.topLevelItem(0)->child(int(row))->text(0).contains(u"T3 90° V-bit"_s), qPrintable(tree.topLevelItem(0)->child(int(row))->text(0)));
    QCOMPARE(shop.words(shop.overview(), u"camPostedOld"_s), u"The posted files no longer match this job. Post them again before you cut."_s);
    QVERIFY(!shop.overview().findChild<QPushButton *>(u"camRenumber"_s)->isVisible());
}

QTEST_MAIN(ViewportCutTest)
#include "viewport_cut_test.moc"
