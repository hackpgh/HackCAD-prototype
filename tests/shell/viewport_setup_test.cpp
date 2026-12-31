// The panel Add setup and what it leads to in the window: the turn of the blank in the view, in stills, in the panel and on the setup
// sheet, the registration pins, and the file of a side (R-CAM-017 to R-CAM-019, DLG-CAM-02, SCR-CAM-04).
#include "app_window.h"
#include "cam_bar.h"
#include "cam_job.h"
#include "cam_mode.h"
#include "cam_shop.h"
#include "cam_table.h"
#include "job_overview.h"
#include "joinery_table.h"
#include "length_field.h"
#include "setup_panel.h"
#include "setup_sheet.h"
#include "setup_sheet_dialog.h"
#include "setup_tree.h"
#include "setup_work.h"
#include "tool_button.h"
#include "turn_layer.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QContextMenuEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>

#include <algorithm>
#include <cmath>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::INCH;
using render::Vec3;

const QString OVER_X = u"Turn the blank over so that the front edge goes to the back."_s, OVER_Y = u"Turn the blank over so that the left edge goes to the right."_s;

struct Turning : cam_shop::Shop {
    explicit Turning(bool isStill = true) {
        go();
        [&] { QVERIFY(create()); }();
        turn().setWantsNoMotion([isStill] { return isStill; });
    }
    SetupPanel &setup() const { return mode().setups().panel(); }
    TurnLayer &turn() const { return mode().setups().layer(); }
    SetupTree &tree() const { return overview().setups(); }
    template <typename Widget> Widget &part(const QString &name) const { return *setup().findChild<Widget *>(name); }
    bool openSetup() const {
        button(u"cam-setup"_s).click();
        return ready() && setup().isVisible();
    }
    bool press(const QString &name) const {
        auto &wanted = part<QAbstractButton>(name);
        if (!wanted.isVisible() || !wanted.isEnabled())
            return false;
        wanted.click();
        return ready();
    }
    bool add(const QString &flip = u"flipX"_s) const { return openSetup() && press(flip) && press(u"setupOk"_s) && !setup().isVisible(); }
    CamJob cam() const { return CamJob::from(job()); }
    /** The menu of a setup in the list; the caller triggers its entries. */
    QMenu *menuOf(int row) const {
        tree().setCurrentItem(tree().topLevelItem(row));
        QContextMenuEvent wanted(QContextMenuEvent::Keyboard, {}, tree().mapToGlobal(QPoint(5, 5)));
        QApplication::sendEvent(&tree(), &wanted);
        return tree().findChild<QMenu *>(u"setupMenu"_s);
    }
    bool chooseFor(int row, const QString &entry) const {
        auto *menu = menuOf(row);
        for (auto *action : menu ? menu->actions() : QList<QAction *>()) {
            if (action->text() != entry || !action->isEnabled())
                continue;
            menu->close();
            action->trigger();
            return ready();
        }
        return false;
    }
};

bool isAt(const Vec3 &one, const Vec3 &other) { return render::length(one - other) < 1e-6; }

/** A point of the blank as somebody at the machine measures it from the zero of a setup. */
Vec3 measured(const BlankPlace &place, const Vec3 &point) {
    const auto from = point - place.origin;
    return {dot(place.x, from), dot(place.y, from), dot(place.z, from)};
}

} // namespace

class ViewportSetupTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theTurnIsShown();
    void lessMotionHasStills();
    void everyTurnIsTheSameEverywhere();
    void aPinOffTheAxis();
    void aMarginTooNarrow();
    void aSetupIsChanged();
    void cancelledNothingChanges();
    void aSideAsAFile();
    void noFileOfAnOpenModel();
};

VIEWPORT_INIT_TEST_CASE(ViewportSetupTest)

// trace: R-CAM-018.C1, C2, C4, C5, DLG-CAM-02.I1
// tests: R-CAM-018/TC-1
void ViewportSetupTest::theTurnIsShown() {
    const Turning shop(false);
    auto &turn = shop.turn();
    QList<double> steps;
    connect(&turn, &TurnLayer::moved, &turn, [&](double degrees) { steps << degrees; });
    QElapsedTimer clock;
    shop.button(u"cam-setup"_s).click();
    QTRY_VERIFY_WITH_TIMEOUT(turn.isTurning(), 10000);
    clock.start();
    QTRY_VERIFY_WITH_TIMEOUT(!turn.isTurning(), 10000);
    QVERIFY2(TurnLayer::TURN >= 1000 && TurnLayer::TURN <= 2000 && clock.elapsed() >= 900, qPrintable(QString::number(clock.elapsed())));
    QVERIFY(shop.ready());
    QVERIFY(shop.part<QRadioButton>(u"flipX"_s).isChecked());
    QVERIFY(steps.size() > 3 && std::ranges::is_sorted(steps));
    QCOMPARE(steps.last(), 180.0);

    // At its end the marked front edge lies where the back edge was.
    QVERIFY(turn.picture());
    const auto &picture = *turn.picture();
    const auto front = std::ranges::find(picture.marks, u"front"_s, &TurnPicture::Mark::edge);
    QVERIFY(front != picture.marks.end());
    QCOMPARE(front->from.y, picture.low.y);
    for (const auto &end : {front->from, front->to})
        QVERIFY(std::abs(picture.turned(end, turn.degrees()).y - picture.high.y) < 1e-9);

    QCOMPARE(shop.words(shop.setup(), u"DLG-CAM-02.E5"_s), OVER_X);
    QCOMPARE(shop.words(shop.setup(), u"DLG-CAM-02.E4"_s), u"Pin holes line up ✓"_s);
    steps.clear();
    shop.part<QPushButton>(u"setupReplay"_s).click();
    QVERIFY(turn.isTurning());
    QTRY_VERIFY_WITH_TIMEOUT(!turn.isTurning(), 10000);
    QVERIFY(steps.size() > 3 && steps.first() < 90 && steps.last() == 180);

    QVERIFY(shop.press(u"setupOk"_s));
    QVERIFY(!shop.setup().isVisible());
    QVERIFY(!turn.picture());
    QCOMPARE(shop.tree().topLevelItemCount(), 2);
    shop.button(u"cam-setup-sheet"_s).click();
    settleLayout();
    auto *sheet = shop.window.findChild<SetupSheetDialog *>();
    QVERIFY(sheet && sheet->isVisible());
    const auto said = sheet->findChild<QWidget *>(u"SCR-CAM-04.E4"_s)->accessibleDescription();
    QVERIFY2(said.contains(OVER_X) && said.contains("Pin holes line up"_L1), qPrintable(said));
    QCOMPARE(SetupSheet::pages(shop.cam(), {.project = u"Table"_s, .date = u"today"_s, .report = {}, .saved = {}}, true).size(), 1);
    sheet->close();
}

// trace: R-CAM-018.C3, setupStills
// tests: R-CAM-018/TC-3
void ViewportSetupTest::lessMotionHasStills() {
    const Turning shop;
    int moves = 0;
    connect(&shop.turn(), &TurnLayer::moved, &shop.turn(), [&](double degrees) { moves += degrees != 0; });
    QVERIFY(shop.openSetup());
    auto &stills = shop.part<QWidget>(u"setupStills"_s);
    QVERIFY(stills.isVisible());
    QVERIFY(!shop.part<QPushButton>(u"setupReplay"_s).isVisible());
    const auto before = stills.grab().toImage();
    QTest::qWait(TurnLayer::TURN + 500);
    QCOMPARE(moves, 0);
    QVERIFY(!shop.turn().isTurning());
    QCOMPARE(stills.grab().toImage(), before);
    // Three pictures that differ.
    const int high = before.height() / 3;
    const auto third = [&](int i) { return before.copy(0, i * high + high / 4, before.width(), high * 3 / 4); };
    QVERIFY(third(0) != third(1) && third(1) != third(2) && third(0) != third(2));
}

// The picture, the words, the pins and the zero of the new setup come from different places in the program. Here they are held against each
// other: what the picture shows after the turn, measured on the table, is what the setup's own axes say.
// trace: R-CAM-017.C1, C5, R-CAM-018.C1, C4
void ViewportSetupTest::everyTurnIsTheSameEverywhere() {
    const Turning shop;
    for (const auto &[button, sentence] : {std::pair{u"flipX"_s, OVER_X}, std::pair{u"flipY"_s, OVER_Y}}) {
        QVERIFY(shop.add(button));
        const auto job = shop.cam();
        const auto &first = *job.setups[0].place, &second = *job.setups[1].place;
        const auto picture = TurnPicture::from(job.setups[1].turn);
        QVERIFY(picture);
        QCOMPARE(picture->sentence, sentence);
        QVERIFY(isAt(picture->low, first.low) && isAt(picture->high, first.high));
        const auto zero = picture->turned(second.origin, 180);
        for (const auto &corner : {picture->low, picture->high, Vec3{picture->low.x, picture->high.y, picture->low.z}, picture->low * 0.7 + picture->high * 0.3}) {
            const auto lies = picture->turned(corner, 180) - zero; // on the table, along the axes of the machine
            QVERIFY2(isAt({dot(first.x, lies), dot(first.y, lies), dot(first.z, lies)}, measured(second, corner)), qPrintable(sentence));
        }
        const auto pins = job.setups[1].turn["pins"_L1].toArray();
        QCOMPARE(pins.size(), 2);
        for (int i = 0; i < 2; ++i) {
            const auto from = measured(second, picture->pins[i].at);
            QVERIFY(std::abs(from.x - pins[i]["x"_L1].toDouble()) < 1e-6 && std::abs(from.y - pins[i]["y"_L1].toDouble()) < 1e-6);
            QVERIFY2(isAt(picture->turned(picture->pins[i].at, 90 * 2), {picture->pins[i].at.x, picture->pins[i].at.y, picture->low.z + picture->high.z - picture->pins[i].at.z}),
                     "a pin on the axis stays where it is");
        }
        for (const auto &mark : picture->marks) {
            const auto from = measured(first, mark.from), to = measured(second, mark.from);
            if (mark.edge == "front"_L1 && button == "flipX"_L1)
                QVERIFY(std::abs(from.y - measured(first, first.low).y) < 1e-6 && to.y > measured(second, second.high).y);
            if (mark.edge == "left"_L1 && button == "flipY"_L1)
                QVERIFY(std::abs(from.x - measured(first, first.low).x) < 1e-6 && to.x > measured(second, second.high).x);
        }
        const auto steps = SetupSheet::steps(job, 1, {}).join(u'\n');
        QVERIFY2(steps.contains(sentence) && !steps.contains(sentence == OVER_X ? OVER_Y : OVER_X), qPrintable(steps));
        QVERIFY(joinery_table::run(shop.project, u"delete_setup"_s, {{u"setup"_s, job.setups[1].id}}));
        QVERIFY(shop.ready());
    }
}

// trace: R-CAM-017.C5, C6, DLG-CAM-02.E3, E4, S2
// tests: R-CAM-017/TC-2
void ViewportSetupTest::aPinOffTheAxis() {
    const Turning shop;
    QVERIFY(shop.add());
    const auto setup = shop.cam().setups[1];
    auto pins = setup.turn["pins"_L1].toArray();
    QJsonArray moved;
    for (int i = 0; i < 2; ++i)
        moved.append(QJsonObject{{u"x"_s, pins[i]["x"_L1]}, {u"y"_s, pins[i]["y"_L1].toDouble() - (i == 0 ? 0.5 * INCH : 0)}, {u"diameter"_s, 6.35}});
    QVERIFY(joinery_table::run(shop.project, u"change_setup"_s, {{u"setup"_s, setup.id}, {u"pins"_s, moved}}));
    QVERIFY(shop.ready());
    const auto note = shop.words(shop.overview(), u"camJobNote"_s);
    QVERIFY2(note.contains("but not post"_L1) && note.contains("Pin 1 lands 1.0 in from its hole"_L1), qPrintable(note));
    QVERIFY(shop.chooseFor(1, u"Change setup…"_s));
    QVERIFY(shop.setup().isVisible());
    const auto check = shop.words(shop.setup(), u"DLG-CAM-02.E4"_s);
    QVERIFY2(check.contains(u"Pin 1 lands 1.0 in from its hole"_s) && !check.contains(u'✓'), qPrintable(check));
    QVERIFY(shop.press(u"setupOnAxis"_s));
    QCOMPARE(shop.words(shop.setup(), u"DLG-CAM-02.E4"_s), u"Pin holes line up ✓"_s);
    QVERIFY(!shop.part<QPushButton>(u"setupOnAxis"_s).isVisible());
    QVERIFY(shop.press(u"setupOk"_s));
    QVERIFY(!shop.words(shop.overview(), u"camJobNote"_s).contains("Pin 1"_L1));
}

// trace: R-CAM-017.C3, DLG-CAM-02.S1
void ViewportSetupTest::aMarginTooNarrow() {
    const Turning shop;
    auto blank = shop.cam().blank;
    blank[u"margin"_s] = 10;
    QVERIFY(joinery_table::run(shop.project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"blank"_s, blank}}));
    QVERIFY(shop.ready());
    QVERIFY(shop.openSetup());
    const auto why = shop.words(shop.setup(), u"setupProblem"_s);
    QVERIFY2(why.contains("The margin must be at least"_L1), qPrintable(why));
    QVERIFY(!shop.part<QPushButton>(u"setupOk"_s).isEnabled());
    QVERIFY(shop.press(u"setupUseMargin"_s));
    QVERIFY2(shop.words(shop.setup(), u"setupProblem"_s).isEmpty(), qPrintable(shop.words(shop.setup(), u"setupProblem"_s)));
    QCOMPARE(shop.words(shop.setup(), u"DLG-CAM-02.E4"_s), u"Pin holes line up ✓"_s);
    QVERIFY(shop.press(u"setupOk"_s));
    QCOMPARE(shop.cam().setups.size(), 2);
    QVERIFY(shop.cam().blank["margin"_L1].toDouble() >= 12.35);
    // One step back takes both away, the setup and the margin.
    shop.project.undo();
    QVERIFY(shop.ready());
    QCOMPARE(shop.cam().setups.size(), 1);
    QCOMPARE(shop.cam().blank["margin"_L1].toDouble(), 10.0);
}

// trace: DLG-CAM-02.E1, E3
void ViewportSetupTest::aSetupIsChanged() {
    const Turning shop;
    QVERIFY(shop.add());
    QVERIFY(shop.chooseFor(1, u"Change setup…"_s));
    QCOMPARE(shop.part<QPushButton>(u"setupOk"_s).text(), u"Save"_s);
    QVERIFY(shop.words(shop.setup(), u"setupPin1Side"_s) == "from the left edge"_L1 && shop.words(shop.setup(), u"setupPin2Side"_s) == "from the right edge"_L1);
    QVERIFY(std::abs(shop.part<LengthField>(u"setupPin1"_s).length() - 0.25 * INCH) < 1e-6);
    // Away from the edge there is less than 3 mm left of the part's side: typed places are looked at like all others.
    shop.type(shop.part<LengthField>(u"setupPin2"_s), u"0.1 in"_s);
    const auto why = shop.words(shop.setup(), u"setupProblem"_s);
    QVERIFY2(why.contains("Pin 2"_L1) && !shop.part<QPushButton>(u"setupOk"_s).isEnabled(), qPrintable(u"a pin that breaks out of the edge: %1 | %2 | %3"_s.arg(why, shop.words(shop.setup(), u"DLG-CAM-02.E4"_s), QString::number(shop.part<LengthField>(u"setupPin2"_s).length()))));
    shop.type(shop.part<LengthField>(u"setupPin2"_s), u"0.25 in"_s);
    QVERIFY(shop.part<QPushButton>(u"setupOk"_s).isEnabled());
    // In the part: allowed, and said.
    shop.type(shop.part<LengthField>(u"setupPin2"_s), u"3 in"_s);
    QVERIFY2(shop.words(shop.setup(), u"setupPinNotes"_s).contains("Pin 2 stands in the part"_L1), qPrintable(shop.words(shop.setup(), u"setupPinNotes"_s)));
    QVERIFY(shop.press(u"flipY"_s));
    QCOMPARE(shop.words(shop.setup(), u"DLG-CAM-02.E5"_s), OVER_Y);
    QVERIFY(shop.words(shop.setup(), u"setupPin1Side"_s) == "from the front edge"_L1);
    QVERIFY(shop.press(u"setupOk"_s));
    const auto after = shop.cam().setups[1];
    QCOMPARE(after.flip, u"y"_s);
    QCOMPARE(after.turn["sentence"_L1].toString(), OVER_Y);
    // The same side up needs no pins.
    QVERIFY(shop.chooseFor(1, u"Change setup…"_s));
    QVERIFY(shop.press(u"flipNone"_s));
    QVERIFY(!shop.part<LengthField>(u"setupPin1"_s).isVisible());
    QVERIFY(shop.press(u"setupOk"_s));
    QVERIFY(shop.cam().setups[1].turn["pins"_L1].toArray().isEmpty());
}

// trace: DLG-CAM-02.I1
void ViewportSetupTest::cancelledNothingChanges() {
    const Turning shop;
    const auto before = shop.job();
    QVERIFY(shop.openSetup());
    QVERIFY(!shop.overview().isVisible());
    QTest::keyClick(&shop.part<QRadioButton>(u"flipX"_s), Qt::Key_Escape);
    QVERIFY(shop.ready());
    QVERIFY(!shop.setup().isVisible() && shop.overview().isVisible());
    QVERIFY(!shop.turn().picture());
    QCOMPARE(shop.job(), before);
}

// trace: R-CAM-019.C1, SCR-CAM-01.E8
void ViewportSetupTest::aSideAsAFile() {
    const Turning shop;
    QVERIFY(shop.add());
    const auto path = shop.folder.filePath(u"side"_s);
    shop.mode().setups().setAskFile([&](QWidget &, const QString &suggested) { return path + u'.' + QFileInfo(suggested).suffix(); });
    for (const auto &[entry, kind, start] : {std::tuple{u"Export side as DXF…"_s, u"dxf"_s, "SECTION"_L1}, std::tuple{u"Export side as SVG…"_s, u"svg"_s, "<svg"_L1}}) {
        QVERIFY(shop.chooseFor(1, entry));
        QFile file(path + u'.' + kind);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto text = QString::fromUtf8(file.readAll());
        QVERIFY(text.contains(start) && text.contains("OUTLINE-THROUGH"_L1));
    }
    QVERIFY(shop.chooseFor(0, u"Export side as DXF…"_s));
    QFile first(path + u".dxf"_s);
    QVERIFY(first.open(QIODevice::ReadOnly));
    QVERIFY(first.readAll().contains("PINS"));
}

// A side whose cuts have no shape is refused with words, and no file is asked for.
// trace: R-CAM-019.C5
void ViewportSetupTest::noFileOfAnOpenModel() {
    const Turning shop;
    QVERIFY(joinery_table::run(shop.project, u"delete_operation"_s, {{u"operation"_s, shop.job()["setups"_L1][0]["operations"_L1][0]["id"_L1]}}));
    QVERIFY(shop.ready());
    bool isAsked = false;
    shop.mode().setups().setAskFile([&](QWidget &, const QString &) {
        isAsked = true;
        return QString();
    });
    QVERIFY(shop.chooseFor(0, u"Export side as DXF…"_s));
    QVERIFY(!isAsked);
}

QTEST_MAIN(ViewportSetupTest)
#include "viewport_setup_test.moc"
