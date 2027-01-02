// Holes, countersinks, engraving, V-carving and facing in the window: a cut of each kind from the toolbar, what its panel asks and says,
// a drill that does not have the size of the hole, and the sentence that explains every kind (R-CAM-013 to R-CAM-016, SCR-CAM-02).
#include "bit_editor.h"
#include "bit_words.h"
#include "cam_milling.h"
#include "cut_shape.h"
#include "rate_field.h"
#include "tool_library_dialog.h"

#include <QCheckBox>
#include <QFile>
#include <QSpinBox>
#include <QToolTip>

namespace {

using namespace Qt::StringLiterals;
using cam_milling::Milling;
using joinery_table::INCH;
using joinery_table::run;

const Vec3 HOLE{6 * INCH, 5.5 * INCH, 0.375 * INCH};
const Vec3 FAR_WALL{HOLE.x, HOLE.y + 3, 0.75 * INCH - 3}; ///< Of a hole of 6 mm.

/** A bit as a shop wrote it down, with a chip load for softwood. */
QJsonObject bit(const QString &type, double diameter, QJsonObject more = {}) {
    more["id"_L1] = u"own-%1"_s.arg(type);
    more["name"_L1] = u"Our %1"_s.arg(type);
    more["type"_L1] = type;
    more["unit"_L1] = u"mm"_s;
    more["diameter"_L1] = diameter;
    more["cuttingLength"_L1] = 40;
    more["reach"_L1] = 40;
    more["shank"_L1] = 6;
    more["flutes"_L1] = 2;
    more["cutting"_L1] = QJsonObject{{u"softwood"_s, QJsonObject{{u"chipLoad"_s, 0.05}, {u"speed"_s, 12000}}}};
    return more;
}

/** A hole in the middle of the shape that the other tests cut a pocket into. */
std::function<bool(Project &)> hole(const QJsonObject &sizes) {
    return [sizes](Project &project) {
        auto arguments = sizes;
        arguments["part"_L1] = u"part-1"_s;
        arguments["face"_L1] = QJsonObject{{u"feature"_s, u"extrude-1"_s}, {u"path"_s, u"extrude-1/region(line-1,line-2,line-3,line-4)/end"_s}};
        arguments["positions"_L1] = QJsonArray{QJsonObject{{u"x"_s, HOLE.x}, {u"y"_s, HOLE.y}}};
        return run(project, u"add_hole"_s, arguments) && project.waitForRebuild();
    };
}
QJsonObject plain(double diameter) { return {{u"kind"_s, u"simple"_s}, {u"size"_s, u"custom"_s}, {u"diameter"_s, diameter}, {u"through"_s, true}}; }

/** What the operation of this type keeps. */
const QJsonObject kept(const Milling &shop, const QString &type) { // NOLINT(readability-const-return-type): or [] would refer to what is gone
    for (const auto &one : shop.job()["setups"_L1][0]["operations"_L1].toArray())
        if (one["type"_L1].toString() == type)
            return one.toObject();
    return {};
}

} // namespace

class ViewportHoleCutTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void everyKindIsExplained();
    void theToolbarSaysTheSameAsThePanel();
    void aHoleFromTheToolbar();
    void aDrillOfAnotherSize();
    void aCountersinkTakesItsAngleFromTheModel();
    void theFeedOfATapIsItsPitch();
    void theWholeTopIsFaced();
    void whatTheModelAskedIsKept();
    void theWidthOfATipAndThePitch();
    void theWordsOfThePanelAreExplained();
};

VIEWPORT_INIT_TEST_CASE(ViewportHoleCutTest)

// tests: R-CAM-016/TC-1
// trace: R-CAM-016.C1, C4
void ViewportHoleCutTest::everyKindIsExplained() {
    QFile file(QStringLiteral(HACKCAD_DATA "/../include/hackcad/hc_schema.json"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto types = QJsonDocument::fromJson(file.readAll()).object()["$defs"_L1]["operation_type"_L1]["enum"_L1].toArray();
    QCOMPARE(types.size(), cutKinds().size());
    for (const auto &type : types) {
        const auto *kind = cutKind(type.toString());
        QVERIFY2(kind, qPrintable(type.toString()));
        QVERIFY2(!kind->name.isEmpty() && !kind->line.isEmpty() && kind->line.size() <= 90, qPrintable(kind->line));
        QVERIFY2(!kind->line.contains(u". "_s), "one sentence");
    }
    QVERIFY(!cutKind(u"made_up"_s));
}

// tests: R-CAM-016/TC-2
// trace: R-CAM-016.C2, UXR-CAM-002.C1
void ViewportHoleCutTest::theToolbarSaysTheSameAsThePanel() {
    const Milling shop(hole(plain(12)));
    for (const auto &kind : cutKinds()) {
        if (kind.pick.isEmpty() || kind.id == "peck_drill"_L1) // Drill comes up by itself where a hole is deep
            continue;
        auto &button = shop.button(u"cam-%1"_s.arg(QString(kind.id).replace('_'_L1, '-'_L1)));
        QVERIFY2(button.isEnabled() && button.isVisible(), qPrintable(kind.id));
        QCOMPARE(button.defaultAction()->toolTip(), u"%1\n%2"_s.arg(kind.name, kind.line));
        QVERIFY2(button.focusPolicy() & Qt::TabFocus, qPrintable(kind.id));
    }
    shop.button(u"cam-bore"_s).click();
    QVERIFY(shop.ready());
    QCOMPARE(shop.cut().type(), u"bore"_s);
    QCOMPARE(shop.words(shop.cut(), u"cutLine"_s), cutKind(u"bore"_s)->line);
    QVERIFY(shop.bar().reason(u"cam-relief"_s).isEmpty()); // it makes a body, so it needs no job
}

// trace: R-CAM-013.C1, SCR-CAM-02.I1
void ViewportHoleCutTest::aHoleFromTheToolbar() {
    const Milling shop(hole(plain(6)), {bit(u"drill"_s, 6, {{u"angle"_s, 118}})});
    QVERIFY(shop.row(u"spot"_s) && shop.row(u"drill"_s));
    QVERIFY(run(shop.project, u"delete_operation"_s, {{u"operation"_s, shop.id(u"drill"_s)}}));
    QVERIFY(shop.ready());
    shop.button(u"cam-drill"_s).click();
    QVERIFY(shop.ready());
    QVERIFY2(shop.words(shop.cut(), u"cutShape"_s).startsWith("Nothing to cut is chosen yet."_L1), qPrintable(shop.words(shop.cut(), u"cutShape"_s)));
    shop.view().setCamera({HOLE, 0, 60, 20, false});
    settleLayout();
    shop.click(shop.seen(FAR_WALL)); // which is seen through the mouth of the hole
    QVERIFY(shop.press(shop.cut(), u"cutUseSelection"_s));
    QCOMPARE(shop.words(shop.cut(), u"cutShape"_s), u"Cuts 1 shape(s) of the model."_s);
    QVERIFY2(shop.press(shop.cut(), u"cutUseBit"_s), qPrintable(shop.words(shop.cut(), u"cutNeeds"_s)));
    QCOMPARE(shop.words(shop.cut(), u"cutBit"_s).contains("Our drill"_L1), true);
    shop.type(shop.part<LengthField>(u"cutBelow"_s), u"1 mm"_s);
    QVERIFY2(shop.press(shop.cut(), u"cutOk"_s), qPrintable(shop.words(shop.cut(), u"cutProblem"_s)));
    QVERIFY(shop.drawn(u"drill"_s).cuts);
    QCOMPARE(kept(shop, u"drill"_s)["settings"_L1]["below"_L1].toDouble(), 1.0);
}

// tests: R-CAM-013/TC-6
// trace: R-CAM-013.C7, C8, C9
void ViewportHoleCutTest::aDrillOfAnotherSize() {
    const Milling shop(hole(plain(6)), {bit(u"drill"_s, 6.35, {{u"angle"_s, 118}}), bit(u"flat"_s, 3.175)});
    shop.open(u"drill"_s);
    QVERIFY(shop.press(shop.cut(), u"cutFromLibrary"_s));
    auto &library = *shop.window.findChild<ToolLibraryDialog *>();
    QVERIFY(library.choose(u"own-drill"_s));
    QVERIFY(shop.press(library, u"useBit"_s));
    const auto says = shop.words(shop.cut(), u"cutDifference"_s);
    QVERIFY2(says.contains("0.35 mm"_L1) || says.contains("in"_L1), qPrintable(says));
    // It can be kept like this, and has no path until somebody agrees.
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QVERIFY(!shop.drawn(u"drill"_s).cuts);
    shop.open(u"drill"_s);
    auto &accept = shop.part<QCheckBox>(u"cutAccept"_s);
    QVERIFY(accept.isVisible() && !accept.isChecked());
    QVERIFY2(shop.cut().findChild<QPushButton *>(u"cutInstead-own-flat"_s), qPrintable(shop.words(shop.cut(), u"cutNeeds"_s))); // it circles
    accept.click();
    QVERIFY(shop.ready());
    QVERIFY2(shop.press(shop.cut(), u"cutOk"_s), qPrintable(shop.words(shop.cut(), u"cutProblem"_s)));
    QVERIFY(std::abs(kept(shop, u"drill"_s)["settings"_L1]["acceptedDifference"_L1].toDouble() - 0.35) < 1e-6);
    QVERIFY(shop.drawn(u"drill"_s).cuts);
    shop.open(u"drill"_s);
    QVERIFY(shop.part<QCheckBox>(u"cutAccept"_s).isChecked());
}

// trace: R-CAM-014.C1, SCR-CAM-02.E2
void ViewportHoleCutTest::aCountersinkTakesItsAngleFromTheModel() {
    const Milling shop(hole({{u"kind"_s, u"countersink"_s}, {u"size"_s, u"custom"_s}, {u"diameter"_s, 4.8}, {u"head"_s, 9.8}, {u"sinkAngle"_s, 82}, {u"through"_s, true}}),
                       {bit(u"countersink"_s, 12.7, {{u"angle"_s, 82}})});
    const auto asked = kept(shop, u"countersink"_s)["need"_L1].toObject();
    shop.open(u"countersink"_s);
    QCOMPARE(shop.part<QLineEdit>(u"cut-angle"_s).text().first(2), u"82"_s);
    QVERIFY(!shop.part<LengthField>(u"cut-head"_s).text().isEmpty());
    QVERIFY2(shop.press(shop.cut(), u"cutUseBit"_s), qPrintable(shop.words(shop.cut(), u"cutNeeds"_s)));
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QVERIFY(shop.drawn(u"countersink"_s).cuts);
    QCOMPARE(kept(shop, u"countersink"_s)["need"_L1].toObject(), asked); // nobody typed an angle
}

// tests: R-CAM-013/TC-5
// trace: R-CAM-013.C5
void ViewportHoleCutTest::theFeedOfATapIsItsPitch() {
    const Milling shop(hole(plain(4.2)), {bit(u"tap"_s, 5, {{u"pitch"_s, 0.8}})});
    shop.button(u"cam-tap"_s).click();
    QVERIFY(shop.ready());
    shop.type(shop.part<LengthField>(u"cut-hole"_s), u"5 mm"_s);
    QVERIFY(shop.press(shop.cut(), u"cutOtherBit"_s));
    auto &library = *shop.window.findChild<ToolLibraryDialog *>();
    QVERIFY(library.choose(u"own-tap"_s));
    QVERIFY(shop.press(library, u"useBit"_s));
    const auto &feed = shop.part<RateField>(u"cutFeed"_s);
    QVERIFY(feed.isReadOnly());
    QVERIFY(feed.toolTip().contains("pitch of the tap"_L1));
    QVERIFY(!shop.part<RateField>(u"cutPlunge"_s).isVisible());
    QVERIFY(feed.rate() && shop.part<RateField>(u"cutSpeed"_s).rate());
    QVERIFY(std::abs(*feed.rate() - 0.8 * *shop.part<RateField>(u"cutSpeed"_s).rate()) < 1e-6);
}

// trace: R-CAM-015.C1, C2, C4, SCR-CAM-02.E2
void ViewportHoleCutTest::theWholeTopIsFaced() {
    const Milling shop([](Project &project) {
        return hole(plain(12))(project) && joinery_table::board(project, 2, u"Rough board"_s, {0, 0, 0}, {20, 14, 0.85}) && project.waitForRebuild();
    });
    QVERIFY(run(shop.project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"blank"_s, QJsonObject{{u"kind"_s, u"body"_s}, {u"body"_s, u"extrude-2"_s}}}}));
    QVERIFY(shop.ready());
    shop.button(u"cam-face"_s).click();
    QVERIFY(shop.ready());
    QCOMPARE(shop.words(shop.cut(), u"cutShape"_s), u"Cuts the whole top of the part."_s);
    QVERIFY2(shop.press(shop.cut(), u"cutUseBit"_s), qPrintable(shop.words(shop.cut(), u"cutNeeds"_s)));
    auto &layers = shop.part<QSpinBox>(u"cutLayers"_s);
    QCOMPARE(layers.text(), u"as the bit needs"_s);
    layers.setValue(2);
    QVERIFY(shop.ready());
    QVERIFY2(shop.press(shop.cut(), u"cutOk"_s), qPrintable(shop.words(shop.cut(), u"cutProblem"_s)));
    QCOMPARE(kept(shop, u"face"_s)["settings"_L1]["passes"_L1].toInt(), 2);
    QVERIFY(shop.drawn(u"face"_s).cuts);
    QVERIFY(shop.row(u"face"_s)->text(0).startsWith("1 "_L1)); // before everything that goes down from the top
}

// The panel shows no row for some of what an operation asks, and must not drop it when something else is changed.
void ViewportHoleCutTest::whatTheModelAskedIsKept() {
    const Milling shop(hole(plain(12)));
    QVERIFY(run(shop.project, u"add_operation"_s, {{u"setup"_s, u"setup-1"_s}, {u"type"_s, u"engrave"_s}, {u"need"_s, QJsonObject{{u"line"_s, 0.5}, {u"corner"_s, 0.25}}}}));
    QVERIFY(shop.ready());
    shop.open(u"engrave"_s);
    shop.part<QLineEdit>(u"cutName"_s).setText(u"Numbers"_s);
    QVERIFY(shop.press(shop.cut(), u"cutOk"_s));
    QCOMPARE(kept(shop, u"engrave"_s)["name"_L1].toString(), u"Numbers"_s);
    QCOMPARE(kept(shop, u"engrave"_s)["need"_L1].toObject(), (QJsonObject{{u"line"_s, 0.5}, {u"corner"_s, 0.25}}));
}

// trace: SCR-CAM-06.E3
void ViewportHoleCutTest::theWidthOfATipAndThePitch() {
    const Milling shop(hole(plain(12)), {bit(u"tap"_s, 5, {{u"pitch"_s, 0.8}})});
    shop.button(u"cam-tap"_s).click();
    QVERIFY(shop.ready());
    QVERIFY(shop.press(shop.cut(), u"cutOtherBit"_s));
    auto &library = *shop.window.findChild<ToolLibraryDialog *>();
    QVERIFY(library.choose(u"carbide3d-302"_s));
    QVERIFY(library.findChild<QWidget *>(u"bit-tipWidth"_s)->isVisible() && !library.findChild<QWidget *>(u"bit-pitch"_s)->isVisible());
    QVERIFY(library.choose(u"own-tap"_s));
    auto &pitch = *library.findChild<QLineEdit *>(u"bit-pitch"_s);
    QVERIFY(pitch.isVisible() && !library.findChild<QWidget *>(u"bit-tipWidth"_s)->isVisible());
    QVERIFY2(pitch.text().startsWith("0.8"_L1), qPrintable(pitch.text()));
}

// trace: UXR-CAM-002.C1
void ViewportHoleCutTest::theWordsOfThePanelAreExplained() {
    const Milling shop(hole(plain(12)));
    QVERIFY(windowHasKeys(shop.window));
    shop.button(u"cam-face"_s).click();
    QVERIFY(shop.ready());
    QVERIFY(shop.press(shop.cut(), u"cutUseBit"_s));
    for (const auto &[name, words] : {std::pair{u"cutStepover"_s, u"overlaps the one before"_s}, {u"cutLayers"_s, u"In how many layers"_s}, {u"cutChipLoad"_s, u"each cutting edge takes off"_s}}) {
        QToolTip::hideText();
        shop.part<QLineEdit>(u"cutName"_s).setFocus();
        shop.part<QWidget>(name).setFocus(Qt::TabFocusReason);
        QVERIFY2(QTest::qWaitFor([&words] { return QToolTip::text().contains(words); }, 3000), qPrintable(name));
    }
}

QTEST_MAIN(ViewportHoleCutTest)
#include "viewport_hole_cut_test.moc"
