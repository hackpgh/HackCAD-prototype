// What of an open sketch can still move: the arrows beside what is selected, the sentence in the status bar and Lock position
// (R-SKT-020 to R-SKT-022, SCR-SKETCH-01.E7, E8 and I6).
#include "click_label.h"
#include "drawn_fixture.h"
#include "interface_scale.h"
#include "sketch_arrows.h"
#include "sketch_targets.h"
#include "theme.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QLineF>
#include <QMenu>
#include <QPolygonF>

#include <algorithm>
#include <cmath>
#include <set>

namespace {

const QByteArray SIDES = R"({"id":"line-1","kind":"line","start":[-25,-15],"end":[25,-15]},{"id":"line-2","kind":"line","start":[25,-15],"end":[25,15]},
    {"id":"line-3","kind":"line","start":[25,15],"end":[-25,15]},{"id":"line-4","kind":"line","start":[-25,15],"end":[-25,-15]})";
const QByteArray CORNERS = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},
    {"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},
    {"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},
    {"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},
    {"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-2"}]},
    {"id":"h-3","type":"horizontal","refs":[{"entity":"line-3"}]},{"id":"v-4","type":"vertical","refs":[{"entity":"line-4"}]})";
const QByteArray WIDTH = R"(,{"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":50})";
const QByteArray HEIGHT = R"(,{"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":30})";
const QByteArray LOCK = R"(,{"id":"k-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[-25,-15]})";

using Arrow = SketchArrows::Arrow;

double longness(const Arrow &arrow) { return QLineF(arrow.from, arrow.to).length(); }
bool isLevel(const Arrow &arrow) { return !arrow.isTurn && std::abs(arrow.from.y() - arrow.to.y()) < 0.5; }
bool isUpright(const Arrow &arrow) { return !arrow.isTurn && std::abs(arrow.from.x() - arrow.to.x()) < 0.5; }

struct Loose : Drawn {
    Loose() : Drawn({1440, 900}) {}

    // Draws the view, which also says where the arrows are.
    const std::vector<Arrow> &arrows() {
        view.offScreen();
        return mode().findChild<SketchArrows *>()->arrows();
    }
    const std::vector<SketchMarks::Mark> &marks() { return mode().marks().marks(); }
    void pickRectangle(Qt::KeyboardModifiers first = {}) {
        pick(8, -15, first);
        for (const auto &[x, y] : {std::pair{25, 5}, {8, 15}, {-25, 5}})
            pick(x, y, Qt::ShiftModifier);
        QVERIFY(mode().picks().items().size() >= 4);
    }
    void deselect() { // Esc with nothing selected would end the sketch
        if (!mode().picks().items().isEmpty())
            press(Qt::Key_Escape);
    }
    ClickLabel *message() { return window.findChild<ClickLabel *>(); }
    QMenu *menuAt(double x, double y) {
        for (auto *open : view.findChildren<QMenu *>(u"sketchMenu"_s))
            delete open;
        move(at(x, y));
        mouse(QEvent::MouseButtonPress, at(x, y), Qt::RightButton, Qt::RightButton);
        mouse(QEvent::MouseButtonRelease, at(x, y), Qt::RightButton, Qt::NoButton);
        return view.findChild<QMenu *>(u"sketchMenu"_s);
    }
    QAction *lockAt(double x, double y) {
        auto *menu = menuAt(x, y);
        return menu ? menu->findChild<QAction *>(u"lockPosition"_s) : nullptr;
    }
};

// Many rectangles that are free in all ways, and all that ties them.
std::pair<QByteArray, QByteArray> rectangles(int count) {
    QByteArray shapes, rules;
    for (int i = 0; i < count; ++i) {
        const double x = (i % 10) * 24 - 120, y = (i / 10) * 18 - 45;
        const auto corner = [&](double dx, double dy) { return u"[%1,%2]"_s.arg(x + dx).arg(y + dy); };
        const QString points[] = {corner(0, 0), corner(16, 0), corner(16, 10), corner(0, 10)};
        for (int side = 0; side < 4; ++side) {
            const auto id = u"s%1-%2"_s.arg(i).arg(side), next = u"s%1-%2"_s.arg(i).arg((side + 1) % 4);
            const QByteArray comma = shapes.isEmpty() ? "" : ",";
            shapes += comma + uR"({"id":"%1","kind":"line","start":%2,"end":%3})"_s.arg(id, points[side], points[(side + 1) % 4]).toUtf8();
            rules += comma + uR"({"id":"j%1","type":"coincident","refs":[{"entity":"%1","at":"end"},{"entity":"%2","at":"start"}]},
                {"id":"l%1","type":"%3","refs":[{"entity":"%1"}]})"_s.arg(id, next, side % 2 ? u"vertical"_s : u"horizontal"_s).toUtf8();
        }
    }
    return {shapes, rules};
}

} // namespace

class ViewportFreedomTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup() { setInterfaceScale(100); }
    void aShapeMovesAsAWhole();
    void onlyTheEdgeThatCanMove();
    void nothingAtWhatIsDefined();
    void asLongAtEveryZoom();
    void clicksGoThrough();
    void aLineThatTurns();
    void besideMarksAndEachOther();
    void insideTheView();
    void noFieldOfArrows();
    void largerWithTheLetters();
    void goesAlongWithADrag();
    void saysWhatCanMove();
    void theSentenceSelectsWhatIsFree();
    void theSentenceWithTheKeys();
    void aFreeSketchCanBeFinished();
    void lockPositionInTheMenu();
    void lockPositionIsOneStep();
    void manyShapesStayQuick();
};

VIEWPORT_INIT_TEST_CASE(ViewportFreedomTest)

// R-SKT-020 TC-1
void ViewportFreedomTest::aShapeMovesAsAWhole() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    QVERIFY(on.arrows().empty());
    on.pickRectangle();
    const auto arrows = on.arrows();
    QCOMPARE(arrows.size(), 2u);
    QCOMPARE(std::count_if(arrows.begin(), arrows.end(), isLevel), 1);
    QCOMPARE(std::count_if(arrows.begin(), arrows.end(), isUpright), 1);
    for (const auto &arrow : arrows) {
        QCOMPARE(arrow.entities.size(), 4); // of the shape, not of an edge
        const QRectF shape(on.at(-25, 15), on.at(25, -15));
        QVERIFY(!shape.intersects(arrow.shape.boundingRect()));
    }
    on.press(Qt::Key_Escape);
    QVERIFY(on.arrows().empty());
}

// R-SKT-020 TC-2
void ViewportFreedomTest::onlyTheEdgeThatCanMove() {
    Loose on;
    on.openWith(SIDES, CORNERS + LOCK + WIDTH);
    on.pickRectangle();
    const auto arrows = on.arrows();
    QCOMPARE(arrows.size(), 1u);
    QVERIFY(isUpright(arrows[0]));
    QCOMPARE(arrows[0].entities, QStringList{u"line-3"_s});

    // Once the height is held, they are gone, and the same is still selected. (A typed height comes with the Dimension tool.)
    QVERIFY2(runCommand(on.project, "add_rule", R"({"feature":"sketch-2","type":"lock","items":[]})"),
             qPrintable(on.project.problem()));
    QCOMPARE(on.mode().picks().items().size(), 4);
    QVERIFY(on.arrows().empty());
}

// R-SKT-020 TC-3
void ViewportFreedomTest::nothingAtWhatIsDefined() {
    Loose on;
    on.openWith(SIDES, CORNERS + LOCK + WIDTH + HEIGHT);
    for (const auto &[x, y] : {std::pair{8, -15}, {25, 5}, {8, 15}, {-25, 5}, {-25, -15}, {25, 15}}) {
        on.deselect();
        on.pick(x, y);
        QVERIFY(!on.mode().picks().items().isEmpty());
        QVERIFY(on.arrows().empty());
    }
    on.deselect();
    on.pickRectangle();
    QVERIFY(on.arrows().empty());
}

// R-SKT-020 TC-4, the first half
void ViewportFreedomTest::asLongAtEveryZoom() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    on.pickRectangle();
    const auto before = on.arrows();
    QCOMPARE(before.size(), 2u);
    for (const double zoom : {4.0, 16.0, 1.0, 0.5}) { // pixels to a millimetre
        on.view.setCamera({{0, 0, 0}, 0, 90, on.view.height() / zoom, false});
        const auto &now = on.arrows();
        QCOMPARE(now.size(), 2u);
        for (const auto &arrow : now)
            QVERIFY(std::abs(longness(arrow) - longness(before[0])) < 0.5);
    }
    // From the side it points along the plane, and keeps its length.
    on.view.setCamera({{0, 0, 0}, 30, 40, on.view.height() / 4.0, true});
    const auto &slanted = on.arrows();
    QCOMPARE(slanted.size(), 2u);
    for (const auto &arrow : slanted)
        QVERIFY(std::abs(longness(arrow) - longness(before[0])) < 0.5);
}

// R-SKT-020 TC-4, the second half
void ViewportFreedomTest::clicksGoThrough() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    on.pickRectangle();
    // The view is moved until the shape fills it, so that an arrow has no place but over the shape.
    const double zoom = on.view.height() / 33.0;
    on.view.setCamera({{0, 0, 0}, 0, 90, on.view.height() / zoom, false});
    const auto arrows = on.arrows();
    const QRectF shape(on.at(-25, 15), on.at(25, -15));
    const auto over = std::find_if(arrows.begin(), arrows.end(), [&](const Arrow &one) { return shape.intersects(one.shape.boundingRect()); });
    QVERIFY(over != arrows.end());
    const auto place = on.mode().sketch()->entities;

    // A click on it, where no line is near, selects nothing, as at any empty place: the arrow is not there for the pointer.
    const auto middle = (over->from + over->to) / 2;
    on.click(middle);
    QVERIFY(on.mode().picks().items().isEmpty() || on.mode().picks().items().size() == 1);
    QCOMPARE(on.mode().sketch()->entities, place);

    // Where it lies over an edge, a drag moves the shape.
    on.deselect();
    on.straight();
    on.pickRectangle();
    const auto beside = on.arrows();
    const auto level = std::find_if(beside.begin(), beside.end(), isLevel);
    QVERIFY(level != beside.end());
    const auto mid = (level->from + level->to) / 2;
    const bool isAbove = mid.y() < on.at(0, 15).y();
    const double edge = on.at(0, isAbove ? 15 : -15).y();
    // Its nearest side is within reach of the edge, or a little beyond it: the drag begins where both are.
    const QPointF from(mid.x(), edge + (isAbove ? -7.0 : 7.0));
    const auto old = on.at(0, 0);
    on.drag(Qt::LeftButton, from, from + QPointF(60, 40));
    const auto first = entityOf(on.mode().sketch()->entities, u"line-1"_s);
    QVERIFY(point(first["start"_L1]).x > -25 + 10);
    QCOMPARE(on.at(0, 0), old);
}

// R-SKT-020 TC-5
void ViewportFreedomTest::aLineThatTurns() {
    Loose on;
    on.openWith(R"({"id":"line-1","kind":"line","start":[-20,0],"end":[20,10]})",
                R"({"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":41.23105625617661},
                   {"id":"k-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[-20,0]})");
    on.pick(0, 5);
    const auto arrows = on.arrows();
    QCOMPARE(arrows.size(), 1u);
    QVERIFY(arrows[0].isTurn);
    // All of it is as far from the end that stays.
    const auto pivot = on.at(-20, 0);
    QVERIFY(std::abs(QLineF(pivot, arrows[0].from).length() - QLineF(pivot, arrows[0].to).length()) < 0.5);
    QVERIFY(QLineF(pivot, arrows[0].from).length() < 90);
    QVERIFY2(on.hint().contains(u"can still turn"_s), qPrintable(on.hint()));
}

// The arrows keep clear of the marks of the rules, the sizes and each other.
void ViewportFreedomTest::besideMarksAndEachOther() {
    Loose on;
    on.openWith(SIDES + R"(,{"id":"circle-5","kind":"circle","center":[55,0],"radius":12},{"id":"line-6","kind":"line","start":[-60,-20],"end":[-40,20]})",
                CORNERS + WIDTH + HEIGHT);
    on.press(Qt::Key_A, Qt::ControlModifier);
    if (on.mode().picks().items().isEmpty())
        on.mode().selectFree();
    for (const int percent : {100, 200})
        for (const double zoom : {2.0, 4.0, 7.0}) {
            setInterfaceScale(percent);
            on.view.setCamera({{0, 0, 0}, 0, 90, on.view.height() / zoom, false});
            const auto &arrows = on.arrows();
            QVERIFY(arrows.size() >= 3);
            QVERIFY(!on.marks().empty());
            for (const auto &arrow : arrows) {
                for (const auto &mark : on.marks())
                    QVERIFY2(arrow.shape.intersected(QPolygonF(mark.box)).isEmpty(), qPrintable(mark.rule));
                for (const auto &other : arrows)
                    QVERIFY(&other == &arrow || arrow.shape.intersected(other.shape).isEmpty());
            }
        }
}

// With the shape partly out of view the arrows stand where they can be seen; with all of it outside there are none.
void ViewportFreedomTest::insideTheView() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    on.pickRectangle();
    const double height = on.view.height() / 8.0;
    for (const double x : {-60.0, -20.0, 0.0, 30.0, 70.0}) {
        on.view.setCamera({{x, 10, 0}, 0, 90, height, false});
        const auto &arrows = on.arrows();
        QVERIFY(!arrows.empty());
        for (const auto &arrow : arrows)
            QVERIFY(QRectF(on.view.rect()).contains(arrow.shape.boundingRect()));
    }
    on.view.setCamera({{500, 0, 0}, 0, 90, height, false});
    QVERIFY(on.arrows().empty());
    // Seen along the plane, nothing says where they point.
    on.view.setCamera({{0, 0, 0}, 0, 0, height, false});
    for (const auto &arrow : on.arrows())
        QVERIFY(QRectF(on.view.rect()).contains(arrow.shape.boundingRect()));
}

void ViewportFreedomTest::noFieldOfArrows() {
    Loose on;
    const auto [shapes, rules] = rectangles(50);
    on.openWith(shapes, rules);
    on.mode().selectFree();
    QCOMPARE(on.mode().picks().items().size(), 200);
    const auto count = on.arrows().size();
    QVERIFY(count > 0 && count <= std::size_t(SketchArrows::MOST));
    // What was selected last comes first.
    on.pick(-112, -45, Qt::ShiftModifier); // not any more
    on.pick(-112, -45, Qt::ShiftModifier); // and again
    const auto &arrows = on.arrows();
    QVERIFY(std::any_of(arrows.begin(), arrows.end(), [](const Arrow &arrow) { return arrow.entities.contains(u"s0-0"_s); }));
}

void ViewportFreedomTest::largerWithTheLetters() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    on.pickRectangle();
    const auto before = longness(on.arrows().at(0));
    setInterfaceScale(200);
    QVERIFY(std::abs(longness(on.arrows().at(0)) - 2 * before) < 1);
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        const auto colours = viewColours(themePalette(theme));
        QVERIFY(contrast(colours.sketchFree, colours.background) >= 3);
    }
}

// R-SKT-020 C4
void ViewportFreedomTest::goesAlongWithADrag() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    on.pickRectangle();
    const auto before = on.arrows();
    const auto from = on.at(8, 15);
    on.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    for (int i = 1; i <= 10; ++i)
        on.mouse(QEvent::MouseMove, from + QPointF(8, 4) * i, Qt::NoButton, Qt::LeftButton);
    const auto during = on.arrows();
    QCOMPARE(during.size(), before.size());
    QVERIFY(QLineF(before[0].from, during[0].from).length() > 40);
    on.mouse(QEvent::MouseButtonRelease, from + QPointF(80, 40), Qt::LeftButton, Qt::NoButton);
    QCOMPARE(on.arrows().size(), before.size());
}

// UXR-SKETCH-004: plain words, with the name of the thing
void ViewportFreedomTest::saysWhatCanMove() {
    Loose on;
    on.openWith(SIDES + R"(,{"id":"circle-5","kind":"circle","center":[55,0],"radius":12})",
                CORNERS + R"(,{"id":"h-5","type":"vertical_distance","refs":[{"entity":"line-1","at":"start"},{"entity":"circle-5","at":"center"}],"value":15})" + LOCK + WIDTH);
    on.pick(67, 0);
    QVERIFY2(on.hint().startsWith(u"Circle 1 can still move left and right · Not set yet: "_s), qPrintable(on.hint()));
    on.press(Qt::Key_Escape);
    on.pick(8, 15);
    QVERIFY2(on.hint().startsWith(u"Top edge can still move up and down"_s), qPrintable(on.hint()));
    on.press(Qt::Key_Escape);
    on.pick(8, -15);
    QVERIFY2(on.hint().startsWith(u"Bottom edge is fully defined"_s), qPrintable(on.hint()));
    on.press(Qt::Key_Escape);
    on.pickRectangle();
    QVERIFY2(on.hint().startsWith(u"Rectangle 1 stays in place · Not set yet: height"_s), qPrintable(on.hint()));
}

// R-SKT-021 TC-3
void ViewportFreedomTest::theSentenceSelectsWhatIsFree() {
    Loose on;
    on.openWith(SIDES + R"(,{"id":"circle-5","kind":"circle","center":[55,0],"radius":12})",
                CORNERS + LOCK + WIDTH + HEIGHT + R"(,{"id":"k-5","type":"lock","refs":[{"entity":"circle-5","at":"center"}],"locked":[55,0]})");
    auto *message = on.message();
    QVERIFY(message && message->isVisible());
    QVERIFY2(message->text().contains(u"iameter"_s), qPrintable(message->text()));
    QTest::mouseClick(message, Qt::LeftButton);
    QCOMPARE(on.mode().picks().selected(), QSet<QString>{u"circle-5"_s});

    // The rule that clashes is refused; the sentence stays until Esc.
    on.press(Qt::Key_Escape);
    on.pick(8, -15);
    on.press(Qt::Key_V, Qt::ShiftModifier);
    QVERIFY2(message->text().startsWith(u"Two rules disagree"_s), qPrintable(message->text()));
    QVERIFY(message->focusPolicy() == Qt::NoFocus);
    on.press(Qt::Key_Escape);
    QVERIFY2(message->text().contains(u"iameter"_s), qPrintable(message->text()));

    // Nothing more to set.
    QVERIFY(runCommand(on.project, "add_rule", R"({"feature":"sketch-2","type":"lock","items":[]})"));
    QVERIFY2(message->text().startsWith(u"Fully defined"_s), qPrintable(message->text()));
    on.mode().finish();
    QVERIFY(!message->text().contains(u"defined"_s));
}

void ViewportFreedomTest::theSentenceWithTheKeys() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    auto *message = on.message();
    QVERIFY(message->focusPolicy() & Qt::TabFocus);
    message->setFocus(Qt::TabFocusReason);
    QTest::keyClick(message, Qt::Key_Return);
    QCOMPARE(on.mode().picks().selected().size(), 4);
    QCOMPARE(on.window.focusWidget(), &on.view);
}

// R-SKT-021 C7
void ViewportFreedomTest::aFreeSketchCanBeFinished() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    QCOMPARE(on.state(), u"free"_s);
    QCOMPARE(on.sketch().regions.size(), 1u);
    on.mode().finish();
    QVERIFY(!QApplication::activeModalWidget());
    QVERIFY(!on.mode().sketch());
}

// R-SKT-022 TC-5
void ViewportFreedomTest::lockPositionInTheMenu() {
    Loose on;
    on.openWith(SIDES, CORNERS + LOCK + WIDTH + HEIGHT);
    const auto *lock = on.lockAt(8, 15);
    QVERIFY(lock && !lock->isEnabled());
    QVERIFY2(lock->text().contains(u"Already in place"_s), qPrintable(lock->text()));

    Loose free;
    free.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    lock = free.lockAt(8, 15);
    QVERIFY(lock && lock->isEnabled());
    QCOMPARE(lock->text(), u"Lock position"_s);
    free.press(Qt::Key_Escape);
    lock = free.lockAt(0, 0); // at no shape: for all of the sketch
    QVERIFY(lock && lock->isEnabled());
}

// R-SKT-022 C6
void ViewportFreedomTest::lockPositionIsOneStep() {
    Loose on;
    on.openWith(SIDES, CORNERS + WIDTH + HEIGHT);
    const auto before = on.mode().sketch()->entities;
    const auto rows = on.mode().rules().rows().size();
    on.lockAt(8, 15)->trigger();
    QCOMPARE(on.mode().rules().rows().size(), rows + 1);
    QCOMPARE(on.mode().sketch()->entities, before);
    QCOMPARE(on.state(), u"defined"_s);
    on.project.undo();
    QCOMPARE(on.mode().rules().rows().size(), rows);
}

void ViewportFreedomTest::manyShapesStayQuick() {
    Loose on;
    const auto [shapes, rules] = rectangles(50);
    on.openWith(shapes, rules);
    on.arrows();
    QElapsedTimer clock;
    const auto picture = [&] {
        clock.start();
        for (int i = 0; i < 10; ++i)
            on.arrows();
        return clock.nsecsElapsed() / 1e7;
    };
    const auto without = picture();
    on.mode().selectFree();
    const auto with = picture();
    const auto from = on.at(-112, -45);
    on.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    clock.start();
    for (int i = 1; i <= 20; ++i)
        on.mouse(QEvent::MouseMove, from + QPointF(i, i), Qt::NoButton, Qt::LeftButton);
    const auto step = clock.nsecsElapsed() / 2e7;
    const auto dragged = picture();
    on.mouse(QEvent::MouseButtonRelease, from + QPointF(20, 20), Qt::LeftButton, Qt::NoButton);
    qInfo() << "a picture" << without << "ms, with arrows" << with << "ms, while dragged" << dragged << "ms, a step of the drag" << step << "ms";
    QVERIFY(with - without < 50); // far above what is measured, as the computer may be busy
}

QTEST_MAIN(ViewportFreedomTest)
#include "viewport_freedom_test.moc"
