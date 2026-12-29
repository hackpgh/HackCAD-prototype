// The parts in front of the selection: drawn see-through while they hide something of it, said in the status block, and what a click
// on them takes (R-VIEW-008 TC-1 and TC-2, SCR-SHELL-08 E5, UC-SHELL-05).
#include "assembly_mode.h"
#include "assembly_scene.h"
#include "assembly_work.h"
#include "boxes.h"
#include "interface_scale.h"
#include "see_through.h"
#include "selection.h"
#include "status_block.h"
#include "theme.h"
#include "waiting.h"
#include "workspace_frame.h"

#include "../core/timing.h"

#include <QAbstractButton>
#include <QAction>
#include <QElapsedTimer>
#include <QLabel>

using namespace Qt::StringLiterals;

namespace {

using Ids = std::set<std::string>;

// A table without a top, seen from the front: the front apron, the lift panel behind it, and the back apron, each a part. The front one
// is longer than the others, so that at its ends only the background is behind it.
struct Table : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    StatusBlock &block = *frame.findChild<StatusBlock *>();
    SeeThrough &seeThrough = *window.findChild<SeeThrough *>(u"SCR-SHELL-08.E5"_s);

    Table() : Opened("", {1700, 1000}) {
        if (!addBox(project, "Front apron", {-100, 0, 0}, {800, 20, 100}) || !addBox(project, "Lift panel", {100, 190, 20}, {400, 20, 100}) ||
            !addBox(project, "Back apron", {0, 380, 0}, {600, 20, 100}))
            qFatal("no table: %s", qPrintable(project.problem()));
        settleLayout();
        look(StandardView::front, {300, 200, 50}, 700, false);
        settleLayout();
    }
    // The same three parts placed in Assembly, where they were made.
    void assemble() {
        for (int part = 1; part <= 3; ++part)
            QVERIFY2(runCommand(project, "insert_instance", R"({"part":"part-)" + QByteArray::number(part) + R"(","at":[1,0,0,0,1,0,0,0,1,0,0,0]})"),
                     qPrintable(project.problem()));
        frame.setWorkspace(WorkspaceFrame::Assembly);
        settleLayout();
        look(StandardView::front, {300, 200, 50}, 700, false);
        settleLayout();
    }
    AssemblyWork &work() { return frame.modes().find<AssemblyMode>()->work(); }
    // The panel slides along the upper edge of the back of the front apron; a fourth part, when there is one, is fixed to it.
    void slides() {
        const auto edge = [](const char *place, const char *step, const char *line) {
            return R"({"place":")" + QByteArray(place) + R"(","on":"edge","name":{"feature":")" + step + R"(","path":")" + step + '/' + line + "/side+" + step +
                   R"(/region(line-1,line-2,line-3,line-4)/end"}})";
        };
        if (project.parts().size() > 3) {
            QVERIFY2(runCommand(project, "insert_instance", R"({"part":"part-4","at":[1,0,0,0,1,0,0,0,1,0,0,0]})"), qPrintable(project.problem()));
            QVERIFY2(runCommand(project, "add_mate", R"({"type":"fastened","moving":{"place":"inst-4"},"still":{"place":"inst-2"}})"), qPrintable(project.problem()));
        }
        QVERIFY2(runCommand(project, "add_mate", R"({"type":"slider","moving":)" + edge("inst-2", "extrude-2", "line-1") + R"(,"still":)" + edge("inst-1", "extrude-1", "line-3") + "}"),
                 qPrintable(project.problem()));
    }
    Vec3 shift(const QString &place) { return work().list().placementOf(place).shift; }
    // Where the view has it, also in the middle of a drag.
    Vec3 shown(const QString &place) {
        for (const auto &[id, body] : view.scene().bodies())
            if (assembly_scene::pathOf(id) == place)
                return body.at.shift;
        return {};
    }
    Vec3 middleOfThePanel() { return shift(u"inst-2"_s) + Vec3{300, 190, 70}; }
    // The places of what is see-through.
    Ids settledPlaces() {
        Ids places;
        for (const auto &id : settled())
            places.insert(id.substr(0, id.find(':')));
        return places;
    }
    void select(const std::string &body) { window.selection().set({Item{.body = body, .kind = Kind::body, .number = 0}}); }
    // What is see-through once the view was drawn and searched as it is now.
    Ids settled() {
        const bool drawn = drawnAnew(view);
        const bool ended = QTest::qWaitFor([this] { return !seeThrough.isLooking(); }, 20000);
        return drawn && ended ? view.inFront() : Ids{"not settled"};
    }
    QString words() const { return seeThrough.findChild<QLabel *>(u"seeThroughSentence"_s)->text(); }
    QString names() const { return seeThrough.findChild<QLabel *>(u"seeThroughNames"_s)->text(); }
    QImage picture() { return view.offScreen().convertToFormat(QImage::Format_RGB32); }
};

QColor colourAt(const QImage &image, const QPointF &at) { return image.pixelColor(at.toPoint()); }

} // namespace

class ViewportSeeThroughTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }
    void cleanupTestCase() { useTheme(Theme::Light); }
    void onlyWhatIsInFront_data();
    void onlyWhatIsInFront();
    void followsTheCameraAndEnds();
    void answersInTime();
    void aClickGoesThroughToTheSelection();
    void inAssemblyThePanelIsDraggedThroughTheApron();
    void whileAJointMovesParts();
    void aDragShowsInEveryDisplay_data();
    void aDragShowsInEveryDisplay();
    void notInTheOtherLooksAndWorkspaces();
    void partsOfAFoldedGroupCountOneByOne();
    void aLongListNamesTwelve();
};

VIEWPORT_INIT_TEST_CASE(ViewportSeeThroughTest)

void ViewportSeeThroughTest::onlyWhatIsInFront_data() {
    QTest::addColumn<int>("theme");
    QTest::newRow("light") << int(Theme::Light);
    QTest::newRow("dark") << int(Theme::Dark);
    QTest::newRow("high contrast") << int(Theme::HighContrast);
}

// TC-1: C1, C2, C5
void ViewportSeeThroughTest::onlyWhatIsInFront() {
    QFETCH(int, theme);
    useTheme(Theme(theme));
    Table on;
    const auto colours = viewColours(on.view.palette());
    const auto before = on.picture();
    const double ratio = double(before.width()) / on.view.width();
    on.select("extrude-2");
    QCOMPARE(on.settled(), Ids{"extrude-1"});
    const auto during = on.picture();
    savePicture(on.window, u"in-front-%1"_s.arg(theme));
    on.block.pill().click();
    savePicture(on.window, u"in-front-open-%1"_s.arg(theme));
    on.block.pill().click();

    // A place where only the background is behind the apron: 12 % of the apron's own colour, give or take 2 %.
    const auto bare = on.seen({-50, 0, 50}) * ratio;
    const auto own = colourAt(before, bare), now = colourAt(during, bare), behind = colours.background;
    const int most = difference(own.rgb(), behind.rgb());
    QVERIFY(most > 20);
    const auto share = [&](auto part) { return double((now.*part)() - (behind.*part)()) / ((own.*part)() - (behind.*part)()); };
    const double alpha = std::abs(own.red() - behind.red()) == most ? share(&QColor::red) : std::abs(own.green() - behind.green()) == most ? share(&QColor::green) : share(&QColor::blue);
    QVERIFY2(std::abs(alpha - 0.12) <= 0.02 + 1.0 / most, qPrintable(QString::number(alpha))); // and the rounding of a colour

    // Its upper edge is a line with gaps, where it was whole.
    const auto gaps = [&](const QImage &image) {
        int count = 0;
        bool wasLine = true;
        const auto from = on.seen({-90, 0, 100}) * ratio, to = on.seen({-10, 0, 100}) * ratio;
        for (int x = int(from.x()); x < int(to.x()); ++x) {
            int strongest = 0;
            for (int y = int(from.y()) - 2; y <= int(from.y()) + 2; ++y)
                strongest = std::max(strongest, difference(image.pixel(x, y), colours.background.rgb()));
            const bool isLine = strongest > difference(colours.edge.rgb(), colours.background.rgb()) / 2;
            count += wasLine && !isLine;
            wasLine = isLine;
        }
        return count;
    };
    QCOMPARE(gaps(before), 0);
    QVERIFY2(gaps(during) >= 4, qPrintable(QString::number(gaps(during))));

    // The panel stands out of the apron's top and is solid, with the blue outline of a selection. From the back the
    // other apron is the one in front.
    const auto above = on.seen({300, 190, 110}) * ratio;
    QVERIFY(difference(during.pixel(above.toPoint()), colours.background.rgb()) > 20);
    QVERIFY(hasColour(during, on.seen({300, 190, 120}) * ratio, colours.accent, 2));
    on.look(StandardView::back, {300, 200, 50}, 700, false);
    QCOMPARE(on.settled(), Ids{"extrude-3"});

    // In words, with their number and names.
    QVERIFY(on.block.pill().isVisible());
    QCOMPARE(on.block.pill().text(), u"1 see-through"_s);
    QCOMPARE(on.words(), u"Parts in front are see-through: 1"_s);
    QCOMPARE(on.names(), u"Back apron"_s);
    QVERIFY(on.block.pill().accessibleName().contains(u"Parts in front are see-through: 1"_s) ||
            on.block.pill().accessibleDescription().contains(u"Parts in front are see-through: 1"_s));
}

// TC-2: C3, C4
void ViewportSeeThroughTest::followsTheCameraAndEnds() {
    Table on;
    const auto before = on.picture();
    on.select("extrude-2");
    QCOMPARE(on.settled(), Ids{"extrude-1"});
    on.view.setCamera({{300, 200, 50}, 180, 0, 700, false});
    QCOMPARE(on.settled(), Ids{"extrude-3"});

    // The upper edge of the front apron stops hiding the foot of the panel at about 25 degrees of elevation.
    const auto from = [&](double elevation) {
        on.view.setCamera({{300, 200, 50}, 0, elevation, 700, false});
        return on.settled();
    };
    double low = 0, high = 60;
    while (high - low > 0.05) {
        const double middle = (low + high) / 2;
        QVERIFY(from(0).contains("extrude-1") && from(60).empty()); // nothing is remembered from the last one
        (from(middle).empty() ? high : low) = middle;
    }
    QVERIFY2(high > 15 && high < 35, qPrintable(QString::number(high)));
    int changes = 0;
    bool was = from(high - 0.25).contains("extrude-1");
    for (int i = 0; i < 12; ++i) {
        const bool is = from(high + (i % 2 == 0 ? 0.25 : -0.25)).contains("extrude-1");
        changes += is != was;
        was = is;
    }
    QVERIFY2(changes <= 1, qPrintable(QString::number(changes)));

    on.look(StandardView::front, {300, 200, 50}, 700, false);
    QCOMPARE(on.settled(), Ids{"extrude-1"});
    on.click({30, 300}); // empty space
    QVERIFY(on.selected().empty());
    QVERIFY(on.view.inFront().empty()); // at once
    QVERIFY(!on.block.pill().isVisible());
    on.move({-10, -10});
    QCOMPARE(on.picture(), before);
}

// C3: 100 ms from the change until the view is told
void ViewportSeeThroughTest::answersInTime() {
    Table on;
    on.select("extrude-2");
    QCOMPARE(on.settled(), Ids{"extrude-1"});
    bool isFront = true;
    const double time = timing::best_within(100, [&] {
        isFront = !isFront;
        const Ids wanted{isFront ? "extrude-1" : "extrude-3"};
        QElapsedTimer clock;
        clock.start();
        on.view.setCamera({{300, 200, 50}, isFront ? 0.0 : 180.0, 0, 700, false});
        const bool came = QTest::qWaitFor([&] { return on.view.inFront() == wanted; }, 20000);
        return came ? double(clock.nsecsElapsed()) / 1e6 : 1e9;
    });
    qInfo("%.1f ms", time);
    QVERIFY2(time <= 100, qPrintable(QString::number(time)));
}

// C6: of what is under a see-through part, what is selected; else the see-through part itself
void ViewportSeeThroughTest::aClickGoesThroughToTheSelection() {
    Table on;
    on.select("extrude-2");
    QCOMPARE(on.settled(), Ids{"extrude-1"});
    on.click(on.seen({300, 190, 60})); // the panel is behind the apron here
    QCOMPARE(on.selected().front().body, "extrude-2");
    QCOMPARE(on.selected().front().kind, Kind::face);
    on.click(on.seen({50, 0, 50})); // only the back apron is behind it here
    QCOMPARE(on.selected().front().body, "extrude-1");
}

// TC-2: C6, C4 in Assembly
void ViewportSeeThroughTest::inAssemblyThePanelIsDraggedThroughTheApron() {
    Table on;
    on.assemble();
    on.work().choose({u"inst-2"_s});
    const auto front = on.settled();
    QCOMPARE(front.size(), std::size_t(1));
    QCOMPARE(front.begin()->substr(0, 7), "inst-1:");
    QCOMPARE(on.names(), on.work().list().instance(u"inst-1"_s)->name);
    const auto at = on.seen({300, 190, 60});
    on.click(at);
    QCOMPARE(on.work().chosen(), QStringList{u"inst-2"_s});
    on.drag(Qt::LeftButton, at, at + QPointF(120, 0));
    QVERIFY(on.work().list().placementOf(u"inst-2"_s).shift.x > 10);
    QVERIFY(std::abs(on.work().list().placementOf(u"inst-1"_s).shift.x) < 1e-9);
    on.click(on.seen({-50, 0, 50})); // the apron where nothing is behind it
    QCOMPARE(on.work().chosen(), QStringList{u"inst-1"_s});
    QCOMPARE(on.settled(), Ids{});
}

// C3, C4 and R-ASM-005: what is in front follows each solved place while the button is held, and what moves along counts as well.
void ViewportSeeThroughTest::whileAJointMovesParts() {
    Table on;
    QVERIFY(addBox(on.project, "Handle", {250, 170, 40}, {100, 10, 40}));
    on.assemble();
    on.slides();
    on.look(StandardView::front, {600, 200, 50}, 1200, false);
    on.work().choose({u"inst-2"_s});
    QCOMPARE(on.settledPlaces(), (Ids{"inst-1", "inst-4"}));
    const auto still = on.shift(u"inst-1"_s), handle = on.shift(u"inst-4"_s);

    const auto grip = on.seen(on.middleOfThePanel()), beyond = on.seen(on.middleOfThePanel() + Vec3{700, 0, 0});
    const auto to = [&](const QPointF &at) {
        on.mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::LeftButton);
        const double wanted = (at.x() - grip.x()) / (beyond.x() - grip.x()) * 700;
        return QTest::qWaitFor([&] { return std::abs(on.shown(u"inst-2"_s).x - wanted) < 2; }, 20000);
    };
    on.mouse(QEvent::MouseButtonPress, grip, Qt::LeftButton, Qt::LeftButton);
    QVERIFY(to((grip + beyond) / 2)); // still behind the end of the apron
    QCOMPARE(on.settledPlaces(), (Ids{"inst-1", "inst-4"}));
    QVERIFY(to(beyond)); // past it
    QCOMPARE(on.settledPlaces(), Ids{"inst-4"}); // the handle has come along
    QCOMPARE(on.words(), u"Parts in front are see-through: 1"_s);
    QVERIFY(std::abs(on.shown(u"inst-4"_s).x - handle.x - 700) < 2);
    QVERIFY(to((grip + beyond) / 2)); // and back
    QCOMPARE(on.settledPlaces(), (Ids{"inst-1", "inst-4"}));
    QVERIFY(to(beyond));
    on.mouse(QEvent::MouseButtonRelease, beyond, Qt::LeftButton, Qt::NoButton);
    QCOMPARE(on.settledPlaces(), Ids{"inst-4"});
    QVERIFY(on.shift(u"inst-1"_s) == still);
    QVERIFY(std::abs(on.shift(u"inst-4"_s).x - handle.x - 700) < 2);
}

void ViewportSeeThroughTest::aDragShowsInEveryDisplay_data() { everyDisplay(); }

// R-VIEW-007 C2 while parts move, with the lighter meshes and after them: where the panel is shows through the apron.
void ViewportSeeThroughTest::aDragShowsInEveryDisplay() {
    QFETCH(int, display);
    Table on;
    on.assemble();
    on.slides();
    on.look(StandardView::front, {600, 200, 50}, 1200, false);
    on.view.setDisplay(render::Display(display));
    on.work().choose({u"inst-2"_s});
    on.settled();
    const auto grip = on.seen(on.middleOfThePanel()), to = on.seen(on.middleOfThePanel() + Vec3{190, 0, 0});
    // Its right edge arrives where only the apron was. The line is wide enough to be found from both sides of it.
    const auto arrives = on.middleOfThePanel() + Vec3{200 + 190, 0, 0};
    const auto before = on.picture();
    const double ratio = double(before.width()) / on.view.width();
    const auto differs = [&](const QImage &image) {
        const auto at = on.seen(arrives) * ratio;
        int most = 0;
        for (int x = int(at.x()) - 4; x <= int(at.x()) + 4; ++x)
            most = std::max(most, difference(image.pixel(x, int(at.y())), before.pixel(x, int(at.y()))));
        return most > 30;
    };
    on.mouse(QEvent::MouseButtonPress, grip, Qt::LeftButton, Qt::LeftButton);
    on.mouse(QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton);
    QVERIFY(QTest::qWaitFor([&] { return std::abs(on.shown(u"inst-2"_s).x - on.shift(u"inst-2"_s).x - 190) < 2; }, 20000));
    QVERIFY(differs(on.picture())); // while it moves
    on.settled();
    on.mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    on.settled();
    QVERIFY(differs(on.picture()));
    savePicture(on.window, u"dragged-%1"_s.arg(display));
}

// C4: in both shaded looks of Model and Assembly only
void ViewportSeeThroughTest::notInTheOtherLooksAndWorkspaces() {
    Table on;
    on.select("extrude-2");
    for (const auto &[action, isOn] : {std::pair("displayShaded", true), {"displayXray", false}, {"displayShadedEdges", true}, {"displayWireframe", false}}) {
        on.window.findChild<QAction *>(QLatin1StringView(action))->trigger();
        QCOMPARE(on.settled().size(), std::size_t(isOn));
        QCOMPARE(on.block.pill().isVisible(), isOn);
    }
    on.window.findChild<QAction *>(u"displayShaded"_s)->trigger();
    QCOMPARE(on.settled().size(), std::size_t(1));
    on.frame.setWorkspace(WorkspaceFrame::Print);
    settleLayout();
    QCOMPARE(on.view.inFront(), Ids{});
}

// The parts of a folded sub-assembly fade one by one: only those that hide something of the selection.
void ViewportSeeThroughTest::partsOfAFoldedGroupCountOneByOne() {
    Table on;
    on.assemble();
    QVERIFY(runCommand(on.project, "create_assembly", R"({"name":"Aprons","instances":["inst-1","inst-3"]})"));
    settleLayout();
    on.look(StandardView::front, {300, 200, 50}, 700, false);
    on.work().choose({u"inst-2"_s});
    const auto front = on.settled();
    QCOMPARE(front.size(), std::size_t(1));
    QVERIFY2(front.begin()->find("/inst-1:") != std::string::npos, front.begin()->c_str());
    QCOMPARE(on.words(), u"Parts in front are see-through: 1"_s);
    QVERIFY(!on.names().isEmpty());
    on.click(on.seen({50, 0, 50})); // the group, and nothing of it is see-through for the rest of it
    QCOMPARE(on.work().chosen().size(), 1);
    QVERIFY(on.work().chosen().front() != u"inst-2"_s);
    QCOMPARE(on.settled(), Ids{});
}

// Fifteen parts in front: the list names twelve of them and counts the rest.
void ViewportSeeThroughTest::aLongListNamesTwelve() {
    Table on;
    for (int slat = 1; slat <= 14; ++slat)
        QVERIFY2(addBox(on.project, "Slat " + QByteArray::number(slat), {100, 20.0 + 10 * slat, 20}, {400, 5, 100}), qPrintable(on.project.problem()));
    on.select("extrude-2");
    QCOMPARE(on.settled().size(), std::size_t(15));
    QCOMPARE(on.words(), u"Parts in front are see-through: 15"_s);
    QCOMPARE(on.names().split(u", "_s).size(), 13);
    QVERIFY2(on.names().endsWith(u", 3 more"_s), qPrintable(on.names()));
}

QTEST_MAIN(ViewportSeeThroughTest)
#include "viewport_see_through_test.moc"
