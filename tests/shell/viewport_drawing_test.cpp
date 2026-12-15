// Drawing in an open sketch with the pointer and the keys: the tools, the rules that come with the shapes, the areas they bound, and
// picking and dragging what is drawn (R-SKT-008 to R-SKT-011, SCR-SKETCH-01).
#include "interface_scale.h"
#include "sketch_bar.h"
#include "sketch_mode.h"
#include "view_modes.h"
#include "viewport_fixture.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QFont>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QRect>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Wider letters for the whole app at the present scale, as another system has, until the end of a test.
struct LettersOfTest {
    QFont usual = QApplication::font();
    LettersOfTest() = default;
    LettersOfTest(const LettersOfTest &) = delete;
    LettersOfTest &operator=(const LettersOfTest &) = delete;
    ~LettersOfTest() { QApplication::setFont(usual); }
    void use(int percent, const QWidget &view) const {
        auto font = usual;
        font.setPointSizeF(scaled(usual.pointSizeF()) * percent / 100);
        QApplication::setFont(font);
        QApplication::processEvents();
        for (auto *option : view.findChildren<QCheckBox *>())
            option->adjustSize(); // which has its size from the start
    }
};

// A window with an empty sketch on the Top plane, seen from above, 4 pixels to the millimetre.
struct Drawn : Opened {
    explicit Drawn(QSize size = {1280, 800}) : Opened("", size) {
        if (!QTest::qWaitForWindowActive(&window)) // a key reaches a tool only in the active window
            qWarning("the window did not become active");
        runCommand(project, "create_part", R"({"name":"Part 1"})");
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
        mode().open(u"sketch-1"_s);
        straight();
    }
    void straight() { view.setCamera({{0, 20, 0}, 0, 90, view.height() / 4.0, false}); }

    SketchMode &mode() { return window.findChild<WorkspaceFrame *>()->sketchMode(); }
    SketchBar &bar() { return *window.findChild<SketchBar *>(); }
    const SketchState &sketch() { return *mode().sketch(); }
    QPointF at(double x, double y) { return seen(mode().sketch()->place.at({x, y})); }
    void pick(double x, double y, Qt::KeyboardModifiers keys = {}) { click(at(x, y), keys); }
    void pull(double x, double y, double toX, double toY) { drag(Qt::LeftButton, at(x, y), at(toX, toY)); }
    void press(Qt::Key key, Qt::KeyboardModifiers keys = {}) { QTest::keyClick(window.focusWidget() ? window.focusWidget() : &view, key, keys); }
    void type(const QString &text, Qt::KeyboardModifiers keys = {}) {
        for (const auto letter : text)
            QTest::keyClick(window.focusWidget(), letter.toLatin1(), keys);
    }
    QString hint() const { return window.findChild<QLabel *>(u"hint"_s)->text(); }
    QList<QLineEdit *> fields() const {
        QList<QLineEdit *> found;
        for (auto *field : view.findChildren<QLineEdit *>(u"sketchValue"_s))
            if (field->isVisible())
                found << field;
        return found;
    }
    QString reason() const {
        const auto *label = view.findChild<QLabel *>(u"sketchReason"_s);
        return label->isVisible() ? label->text() : QString();
    }
    QAction *tool(const QString &name) { return bar().findChild<QAction *>(u"sketch-"_s + name); }

    QList<QJsonObject> shapes(const QString &kind, bool construction = false) {
        QList<QJsonObject> found;
        for (const auto &value : mode().sketch()->entities)
            if (const auto shape = value.toObject(); shape["kind"_L1].toString() == kind && shape["construction"_L1].toBool() == construction)
                found << shape;
        return found;
    }
    QJsonArray constraints() const {
        const auto text = project.query(u"sketch"_s, R"({"sketch":"sketch-1"})");
        return QJsonDocument::fromJson(text.value_or(QByteArray())).object()["constraints"_L1].toArray();
    }
    QStringList rules() {
        QStringList found;
        for (const auto &value : constraints())
            found << value["type"_L1].toString();
        found.sort();
        return found;
    }
    QString state() {
        const auto text = project.query(u"sketch_state"_s, R"({"sketch":"sketch-1"})");
        return QJsonDocument::fromJson(text.value_or(QByteArray())).object()["state"_L1].toString();
    }
    QStringList signs() {
        QStringList found;
        for (const auto &mark : mode().drawing().marks())
            found << mark.rule;
        return found;
    }
};

Vec2 point(const QJsonValue &value) { return {value[0].toDouble(), value[1].toDouble()}; }
double apart(const Vec2 &a, const Vec2 &b) { return length(a - b); }
// The direction of a line, in degrees.
double slope(const QJsonObject &line) {
    const auto way = point(line["end"_L1]) - point(line["start"_L1]);
    return std::atan2(way.y, way.x) * 57.29577951308232;
}

} // namespace

class ViewportDrawingTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aRectangleFromItsCentre();
    void linesAndAnArc();
    void anEllipseWithTypedAxes();
    void whatCannotBeSaysWhy();
    void nearlyLevelLinesAreLevel();
    void altLeavesTheRulesOut();
    void closedOutlinesAreShaded();
    void aCrossingIsShown();
    void movingTheViewKeepsTheShape();
    void keysEndOneThingAfterTheOther();
    void undoInTheMiddleOfAChain();
    void toolsAndTheirKeys();
    void theOtherShapes();
    void picksAndDrags();
    void construction();
    void reachGrowsWithTheScale();
    void theFieldsCoverNoButton();
    void nothingIsDrawnFromTheSide();
};

VIEWPORT_INIT_TEST_CASE(ViewportDrawingTest)

// R-SKT-008 TC-1
void ViewportDrawingTest::aRectangleFromItsCentre() {
    Drawn on;
    on.press(Qt::Key_R);
    QCOMPARE(on.mode().tool(), u"rectangle"_s);
    on.pick(0, 0, Qt::ControlModifier);
    on.mouse(QEvent::MouseMove, on.at(13, 9), Qt::NoButton, Qt::NoButton, Qt::ControlModifier);
    QCOMPARE(on.fields().size(), 2);
    QCOMPARE(on.fields()[0]->text(), u"26"_s);
    on.type(u"42"_s, Qt::ControlModifier);
    on.press(Qt::Key_Tab);
    on.type(u"42"_s);
    on.press(Qt::Key_Return);
    const auto lines = on.shapes(u"line"_s);
    QCOMPARE(lines.size(), 4);
    for (const auto &line : lines)
        for (const auto *end : {"start", "end"}) {
            const auto corner = point(line[QLatin1String(end)]);
            QVERIFY2(std::abs(std::abs(corner.x) - 21) < 1e-6 && std::abs(std::abs(corner.y) - 21) < 1e-6,
                     qPrintable(u"%1, %2"_s.arg(corner.x).arg(corner.y)));
        }
    QCOMPARE(on.rules().filter(u"length"_s).size(), 2);
    QCOMPARE(on.state(), u"defined"_s);
    QCOMPARE(on.mode().tool(), u"rectangle"_s); // ready for the next one
    QVERIFY(on.fields().isEmpty());
    on.project.undo(); // all of it is one step
    QVERIFY(on.sketch().entities.isEmpty());

    // The same without keys, with the option in the corner; the mouse gives no size.
    auto *option = on.view.findChild<QCheckBox *>(u"SCR-SKETCH-01.E12"_s);
    QVERIFY(option);
    QVERIFY(option->isVisible());
    option->click();
    on.pick(0, 0);
    on.pick(20, 10);
    QCOMPARE(on.shapes(u"line"_s).size(), 4);
    QVERIFY(on.rules().filter(u"length"_s).isEmpty());
    QCOMPARE(on.sketch().regions.size(), std::size_t(1));
}

// R-SKT-008 TC-2
void ViewportDrawingTest::linesAndAnArc() {
    Drawn on;
    on.press(Qt::Key_L);
    on.pick(0, 0);
    on.pick(40, 0);
    on.pull(40, 0, 50, 10);
    on.doubleClick(on.at(50, 40));
    const auto lines = on.shapes(u"line"_s), arcs = on.shapes(u"arc"_s);
    QCOMPARE(lines.size(), 2);
    QCOMPARE(arcs.size(), 1);
    QVERIFY(apart(point(lines[0]["end"_L1]), {40, 0}) < 0.3);
    QVERIFY(apart(point(lines[1]["start"_L1]), {50, 10}) < 0.3);
    QVERIFY(apart(point(lines[1]["end"_L1]), {50, 40}) < 0.3);
    QCOMPARE(on.rules().count(u"tangent"_s), 1);
    QCOMPARE(on.rules().count(u"coincident"_s), 2);
    QCOMPARE(on.mode().tool(), u"line"_s);
    QVERIFY(!on.mode().drawing().isDrawing());
    on.pick(-40, 20); // a new chain
    on.pick(-20, 30);
    QCOMPARE(on.shapes(u"line"_s).size(), 3);
    QCOMPARE(on.rules().count(u"coincident"_s), 2);
}

// R-SKT-009 TC-3
void ViewportDrawingTest::anEllipseWithTypedAxes() {
    Drawn on;
    on.tool(u"ellipse"_s)->trigger();
    QCOMPARE(on.hint(), u"Click the centre"_s);
    on.pick(0, 40);
    on.move(on.at(20, 40));
    on.type(u"50"_s);
    on.press(Qt::Key_Tab);
    on.type(u"30"_s);
    on.press(Qt::Key_Return);
    const auto made = on.shapes(u"ellipse"_s);
    QCOMPARE(made.size(), 1);
    const auto centre = point(made[0]["center"_L1]), focus = point(made[0]["focus"_L1]);
    QVERIFY(apart(centre, {0, 40}) < 0.3);
    QVERIFY(std::abs(made[0]["minorRadius"_L1].toDouble() - 15) < 1e-6);
    QVERIFY(std::abs(apart(focus, centre) - 20) < 1e-6);
    QVERIFY(std::abs(focus.y - centre.y) < 1e-6);
    QCOMPARE(on.rules().filter(QRegularExpression(u"axis|diameter|distance|radius"_s, QRegularExpression::CaseInsensitiveOption)).size(), 2);
}

// R-SKT-009 TC-4
void ViewportDrawingTest::whatCannotBeSaysWhy() {
    Drawn on;
    on.tool(u"polygon"_s)->trigger();
    on.pick(0, 0);
    on.move(on.at(15, 5));
    QCOMPARE(on.fields()[1]->text(), u"6"_s);
    QVERIFY(on.reason().isEmpty());
    on.press(Qt::Key_Tab);
    on.press(Qt::Key_Tab);
    on.type(u"2"_s);
    QCOMPARE(on.reason(), u"A polygon needs 3 to 64 sides"_s);
    on.press(Qt::Key_Return);
    QVERIFY(on.sketch().entities.isEmpty());
    on.tool(u"slot"_s)->trigger();
    on.pick(0, 0);
    on.move(on.at(15, 0));
    on.type(u"5"_s);
    on.press(Qt::Key_Tab);
    on.type(u"6"_s);
    QCOMPARE(on.reason(), u"A slot can't be shorter than it is wide"_s);
    on.press(Qt::Key_Return);
    QCOMPARE(on.reason(), u"A slot can't be shorter than it is wide"_s);
    QVERIFY(on.sketch().entities.isEmpty());
    on.press(Qt::Key_Backspace);
    on.type(u"4"_s);
    QVERIFY(on.reason().isEmpty());
    on.press(Qt::Key_Return);
    QCOMPARE(on.shapes(u"arc"_s).size(), 2);
}

// R-SKT-010 TC-1
void ViewportDrawingTest::nearlyLevelLinesAreLevel() {
    Drawn on;
    const auto end = [](double x, double y, double angle) { return Vec2{x + 60 * std::cos(angle / 57.29577951), y + 60 * std::sin(angle / 57.29577951)}; };
    on.press(Qt::Key_L);
    on.pick(-30, 10);
    const auto first = end(-30, 10, 2.9), second = end(-30, 50, 3.1);
    on.move(on.at(first.x, first.y));
    QCOMPARE(on.signs(), QStringList(u"horizontal"_s)); // before it is drawn
    QVERIFY(on.constraints().isEmpty());
    on.pick(first.x, first.y);
    QCOMPARE(on.rules(), QStringList(u"horizontal"_s));
    QCOMPARE(on.signs(), QStringList(u"horizontal"_s)); // and it stays to be seen
    QVERIFY(std::abs(slope(on.shapes(u"line"_s)[0])) < 1e-6);
    on.press(Qt::Key_Escape);
    on.project.undo(); // a new line would meet the first one at this angle too
    QVERIFY(on.sketch().entities.isEmpty());
    on.pick(-30, 50);
    on.move(on.at(second.x, second.y));
    QVERIFY(on.signs().isEmpty());
    on.pick(second.x, second.y);
    QVERIFY(on.rules().isEmpty());
    QVERIFY(std::abs(slope(on.shapes(u"line"_s)[0]) - 3.1) < 0.05);
}

// R-SKT-010 TC-2
void ViewportDrawingTest::altLeavesTheRulesOut() {
    Drawn on;
    runCommand(on.project, "draw_shape",
               R"({"feature":"sketch-1","shape":"line","points":[[40,40],[60,70]],"values":[null],"automatic":false,"reach":1})");
    QCOMPARE(on.shapes(u"line"_s).size(), 1);
    on.press(Qt::Key_L);
    const double rise = 60 * std::tan(1 / 57.29577951);
    on.pick(-20, 40 - rise, Qt::AltModifier);
    const auto last = on.at(40, 40) - QPointF(4, 0);
    on.mouse(QEvent::MouseMove, last, Qt::NoButton, Qt::NoButton, Qt::AltModifier);
    QVERIFY(on.signs().isEmpty());
    on.click(last, Qt::AltModifier);
    QVERIFY(on.rules().isEmpty());
    QCOMPARE(on.shapes(u"line"_s).size(), 2);
    QVERIFY(std::abs(slope(on.shapes(u"line"_s)[1]) - 1) < 0.05);
    on.press(Qt::Key_Escape);

    on.press(Qt::Key_R);
    on.click(on.at(60, 70) + QPointF(3, 0), Qt::AltModifier);
    on.pick(80, 40, Qt::AltModifier);
    QCOMPARE(on.rules().count(u"coincident"_s), 4);
    for (const auto &rule : on.constraints()) { // all of them tie the new lines to one another only
        for (const auto &ref : rule["refs"_L1].toArray())
            QVERIFY2(!QStringList({u"line-1"_s, u"line-2"_s}).contains(ref["entity"_L1].toString()), qPrintable(rule["type"_L1].toString()));
    }
}

// R-SKT-011 TC-3, SCR-SKETCH-01.E10
void ViewportDrawingTest::closedOutlinesAreShaded() {
    Drawn on;
    on.press(Qt::Key_L);
    on.pick(-20, 5);
    on.pick(20, 5);
    on.pick(20, 35);
    on.pick(-20, 35);
    QVERIFY(on.sketch().regions.empty());
    const auto inside = on.at(7, 13);
    const auto before = on.view.offScreen();
    const double ratio = double(before.width()) / on.view.width();
    on.pick(-20, 5);
    QCOMPARE(on.sketch().regions.size(), std::size_t(1));
    QVERIFY2(!on.mode().drawing().isDrawing(), "the outline is closed, so the lines end");
    const auto after = on.view.offScreen();
    const auto pixel = (inside * ratio).toPoint();
    QVERIFY(difference(before.pixel(pixel), after.pixel(pixel)) > 10);

    on.press(Qt::Key_Escape); // the tool ends
    QVERIFY(on.mode().tool().isEmpty());
    on.move(inside);
    QCOMPARE(on.mode().picks().region(), std::optional(std::size_t(0)));
    on.pick(0, 35);
    QCOMPARE(on.mode().picks().selected().size(), 1);
    on.press(Qt::Key_X);
    QCOMPARE(on.shapes(u"line"_s, true).size(), 1);
    QVERIFY(on.sketch().regions.empty());
    on.move(QPointF(5, on.view.height() / 2.0));
    const auto gone = on.view.offScreen();
    QVERIFY(difference(before.pixel(pixel), gone.pixel(pixel)) <= 3);
}

// R-SKT-011 TC-4, SCR-SKETCH-01.S5
void ViewportDrawingTest::aCrossingIsShown() {
    Drawn on;
    on.press(Qt::Key_L);
    on.pick(0, 0, Qt::AltModifier);
    on.pick(40, 30, Qt::AltModifier);
    on.pick(40, 0, Qt::AltModifier);
    on.pick(0, 30, Qt::AltModifier);
    on.pick(0, 0);
    QVERIFY(on.sketch().regions.empty());
    QCOMPARE(on.sketch().crossings.size(), 1);
    const auto crossing = on.sketch().crossings[0].toObject();
    QVERIFY(apart(point(crossing["at"_L1]), {20, 15}) < 0.3);
    QCOMPARE(crossing["entities"_L1].toArray().size(), 2);
    QCOMPARE(on.hint(), u"This outline crosses itself here"_s);
    on.settings.setGuided(false); // everybody sees it
    QCOMPARE(on.hint(), u"This outline crosses itself here"_s);
    const auto picture = on.view.offScreen();
    const double ratio = double(picture.width()) / on.view.width();
    const auto centre = on.at(20, 15);
    int red = 0;
    for (int degree = 0; degree < 360; degree += 10) {
        const QPointF on10 = centre + 10 * QPointF(std::cos(degree / 57.3), std::sin(degree / 57.3));
        red += hasColour(picture, on10 * ratio, QColor(0xc62828), 3, 60) || hasColour(picture, on10 * ratio, QColor(0xff8a80), 3, 60);
    }
    QVERIFY2(red > 20, qPrintable(QString::number(red)));
}

// #152, #153, #154: the view turns, pans and zooms in the middle of a shape, and the shape is still there.
void ViewportDrawingTest::movingTheViewKeepsTheShape() {
    Drawn on;
    on.press(Qt::Key_C);
    on.pick(5, 10);
    on.wheel(on.at(0, 0), 1);
    on.drag(Qt::MiddleButton, {300, 300}, {340, 320});
    on.view.modes().set(ViewMode::Pan);
    on.drag(Qt::LeftButton, {300, 300}, {320, 340});
    QCOMPARE(on.mode().tool(), u"circle"_s);
    QVERIFY(on.mode().drawing().isDrawing());
    on.view.modes().set(ViewMode::Orbit);
    on.drag(Qt::LeftButton, {300, 300}, {360, 350});
    on.view.modes().set(ViewMode::Select);
    QVERIFY(on.mode().drawing().isDrawing());
    QVERIFY(on.sketch().entities.isEmpty());
    auto camera = on.view.camera();
    camera.tilt = 20;
    camera.perspective = true;
    on.view.setCamera(camera);
    on.pick(5, 22); // through a tilted view, the place in the sketch counts
    const auto made = on.shapes(u"circle"_s);
    QCOMPARE(made.size(), 1);
    QVERIFY(apart(point(made[0]["center"_L1]), {5, 10}) < 0.3);
    QVERIFY(std::abs(made[0]["radius"_L1].toDouble() - 12) < 0.3);
}

// SCR-SKETCH-01.I2
void ViewportDrawingTest::keysEndOneThingAfterTheOther() {
    Drawn on;
    on.press(Qt::Key_C);
    on.pick(0, 0);
    on.move(on.at(10, 0));
    on.type(u"7"_s);
    QCOMPARE(on.fields()[0]->text(), u"7"_s);
    on.press(Qt::Key_L); // a letter in a field is no tool (UXR-SKETCH-002 C3)
    QCOMPARE(on.mode().tool(), u"circle"_s);
    on.press(Qt::Key_Escape); // the size of the mouse again
    QCOMPARE(on.fields()[0]->text(), u"20"_s);
    on.press(Qt::Key_Escape); // no shape
    QVERIFY(!on.mode().drawing().isDrawing());
    QCOMPARE(on.mode().tool(), u"circle"_s);
    on.press(Qt::Key_Escape); // no tool
    QVERIFY(on.mode().tool().isEmpty());
    QVERIFY(on.mode().sketch());
    QVERIFY(on.sketch().entities.isEmpty());

    on.press(Qt::Key_L);
    on.pick(0, 0);
    on.pick(20, 15);
    on.press(Qt::Key_Return); // ends the lines, and keeps those that are drawn
    QVERIFY(!on.mode().drawing().isDrawing());
    on.pick(40, 0);
    on.press(Qt::Key_R); // another tool drops what is not finished
    QCOMPARE(on.mode().tool(), u"rectangle"_s);
    QVERIFY(!on.mode().drawing().isDrawing());
    QCOMPARE(on.shapes(u"line"_s).size(), 1);
    on.press(Qt::Key_R); // the same one again is off
    QVERIFY(on.mode().tool().isEmpty());
    on.press(Qt::Key_Return);
    QVERIFY(!on.mode().sketch());
}

void ViewportDrawingTest::undoInTheMiddleOfAChain() {
    Drawn on;
    on.press(Qt::Key_L);
    on.pick(-30, 0);
    on.pick(-10, 10);
    on.pick(10, 0);
    on.pick(30, 25);
    QCOMPARE(on.shapes(u"line"_s).size(), 3);
    on.project.undo();
    QCOMPARE(on.shapes(u"line"_s).size(), 2);
    QVERIFY(on.mode().drawing().isDrawing());
    on.pick(40, 45); // goes on from the end that is there now
    const auto lines = on.shapes(u"line"_s);
    QCOMPARE(lines.size(), 3);
    QVERIFY(apart(point(lines[2]["start"_L1]), point(lines[1]["end"_L1])) < 1e-6);
    QCOMPARE(on.rules().count(u"coincident"_s), 2);
    for (int i = 0; i < 3; ++i)
        on.project.undo();
    QVERIFY(on.mode().sketch());
    QVERIFY(on.sketch().entities.isEmpty());
    on.project.undo(); // the sketch itself
    QVERIFY(!on.mode().sketch());
    QVERIFY(on.mode().tool().isEmpty());
}

// UXR-SKETCH-002, SCR-SKETCH-01.I3
void ViewportDrawingTest::toolsAndTheirKeys() {
    Drawn on;
    QCOMPARE(on.hint(), u"Pick a tool and draw your first shape"_s);
    const std::initializer_list<std::pair<Qt::Key, QString>> keys{{Qt::Key_L, u"line"_s}, {Qt::Key_R, u"rectangle"_s}, {Qt::Key_C, u"circle"_s}, {Qt::Key_A, u"arc"_s}};
    for (const auto &[key, name] : keys) {
        on.press(key);
        QCOMPARE(on.mode().tool(), name);
        QVERIFY(on.tool(name)->isChecked());
        QVERIFY2(on.tool(name)->toolTip().contains(u"(%1"_s.arg(QChar(int(key)))), qPrintable(on.tool(name)->toolTip()));
        QVERIFY(on.hint().startsWith(u"Click"_s));
    }
    on.press(Qt::Key_Q);
    QCOMPARE(on.mode().tool(), u"rectangle"_s);
    QVERIFY(!on.tool(u"arc"_s)->isChecked());
    for (const auto *name : {"slot", "polygon", "ellipse"})
        QVERIFY(on.tool(QLatin1String(name))->isEnabled());
    for (const auto *name : {"spline", "text", "project", "offset", "trim", "fillet", "mirror", "pattern", "dimension", "constrain"}) {
        const auto *action = on.tool(QLatin1String(name));
        QVERIFY2(action, name);
        QVERIFY(!action->isEnabled());
        QVERIFY2(action->toolTip().endsWith(u"comes in a later version"_s), qPrintable(action->toolTip()));
    }
    QVERIFY(!on.tool(u"construction"_s)->isEnabled());
    QVERIFY(on.tool(u"construction"_s)->toolTip().endsWith(u"Select lines or curves first"_s));
    on.mode().finish();
    on.press(Qt::Key_C); // in the model, the letter is not for a sketch
    QVERIFY(on.mode().tool().isEmpty());
}

// R-SKT-008 C3 to C5, R-SKT-009 C1, C3, with the mouse only
void ViewportDrawingTest::theOtherShapes() {
    Drawn on;
    on.press(Qt::Key_A);
    on.pick(-40, 0);
    on.pick(-30, 10);
    on.pick(-20, 0);
    auto arcs = on.shapes(u"arc"_s);
    QCOMPARE(arcs.size(), 1);
    QVERIFY(apart(point(arcs[0]["center"_L1]), {-30, 0}) < 0.4);
    on.pick(30, 0, Qt::ControlModifier); // centre, start and end, and the way that the pointer goes: clockwise over the top
    on.pick(20, 0);
    for (int degree = 180; degree >= 0; degree -= 15)
        on.move(on.at(30 + 10 * std::cos(degree / 57.29577951), 10 * std::sin(degree / 57.29577951)));
    on.pick(40, 0);
    arcs = on.shapes(u"arc"_s);
    QCOMPARE(arcs.size(), 2);
    QVERIFY(apart(point(arcs[1]["center"_L1]), {30, 0}) < 0.3);
    double from = arcs[1]["startAngle"_L1].toDouble(), to = arcs[1]["endAngle"_L1].toDouble();
    while (to <= from)
        to += 2 * 3.14159265358979;
    QVERIFY2(std::sin((from + to) / 2) > 0.9, "the arc goes over the top");
    on.tool(u"slot"_s)->trigger();
    on.pull(-40, 30, -20, 30); // the two centres with a drag
    on.pick(-20, 35);
    QCOMPARE(on.shapes(u"arc"_s).size(), 4);
    QCOMPARE(on.shapes(u"line"_s, true).size(), 1);
    on.tool(u"polygon"_s)->trigger();
    on.pick(10, 45);
    on.move(on.at(20, 45));
    on.press(Qt::Key_Tab);
    on.press(Qt::Key_Tab);
    on.type(u"5"_s);
    on.press(Qt::Key_Return);
    QCOMPARE(on.shapes(u"line"_s).size(), 7);
    QCOMPARE(on.shapes(u"circle"_s, true).size(), 1);
    on.tool(u"ellipse"_s)->trigger();
    on.pick(45, 45);
    on.pick(60, 45);
    on.pick(45, 52);
    QCOMPARE(on.shapes(u"ellipse"_s).size(), 1);
    QCOMPARE(on.sketch().regions.size(), std::size_t(3));
    QVERIFY(!on.view.offScreen().isNull());
}

// SCR-SKETCH-01.E3, I2, S8
void ViewportDrawingTest::picksAndDrags() {
    Drawn on;
    on.press(Qt::Key_L);
    on.pick(-20, 10);
    on.pick(20, 10); // level
    on.press(Qt::Key_Escape);
    on.press(Qt::Key_C);
    on.pick(0, 40);
    on.pick(8, 40);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());

    on.pick(5, 10);
    QCOMPARE(on.mode().picks().selected(), QSet<QString>{u"line-1"_s});
    on.pick(0, 48, Qt::ShiftModifier);
    QCOMPARE(on.mode().picks().selected().size(), 2);
    on.pick(0, 48, Qt::ShiftModifier);
    QCOMPARE(on.mode().picks().selected().size(), 1);
    on.pick(50, 60); // on nothing
    QVERIFY(on.mode().picks().selected().isEmpty());
    on.pick(5, 10);
    on.press(Qt::Key_Escape); // first the selection, then the sketch
    QVERIFY(on.mode().picks().selected().isEmpty());
    QVERIFY(on.mode().sketch());

    on.pull(20, 10, 30, 20); // one end: the line stays level
    auto line = on.shapes(u"line"_s)[0];
    QVERIFY2(std::abs(slope(line)) < 1e-6, qPrintable(QString::number(slope(line))));
    QVERIFY(apart(point(line["end"_L1]), {30, 20}) < 0.5);
    on.project.undo(); // a drag is one step
    QVERIFY(apart(point(on.shapes(u"line"_s)[0]["end"_L1]), {20, 10}) < 0.3);
    on.pull(0, 10, 5, 0); // the line itself keeps its length
    line = on.shapes(u"line"_s)[0];
    QVERIFY(apart(point(line["start"_L1]), {-15, 0}) < 0.5);
    QVERIFY(apart(point(line["end"_L1]), {25, 0}) < 0.5);
    on.pull(0, 40, 10, 45);
    QVERIFY(apart(point(on.shapes(u"circle"_s)[0]["center"_L1]), {10, 45}) < 0.5);

    // Esc in the middle puts it back.
    const auto from = on.at(10, 45);
    on.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    on.mouse(QEvent::MouseMove, from + QPointF(60, 0), Qt::NoButton, Qt::LeftButton);
    QVERIFY(apart(point(on.shapes(u"circle"_s)[0]["center"_L1]), {25, 45}) < 0.5);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().sketch());
    QVERIFY(apart(point(on.shapes(u"circle"_s)[0]["center"_L1]), {10, 45}) < 0.5);
    on.mouse(QEvent::MouseButtonRelease, from + QPointF(60, 0), Qt::LeftButton, Qt::NoButton);

    // What the rules do not let move stays, and the hint bar says why.
    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[10,10]}],
        "constraints":[{"id":"constraint-1","type":"lock","refs":[{"entity":"point-1"}],"locked":[10,10]}]})"));
    on.mode().finish();
    on.mode().open(u"sketch-2"_s);
    on.straight();
    on.pull(10, 10, 30, 10);
    QCOMPARE(on.hint(), u"That move isn't possible with the rules you have"_s);
    QVERIFY(apart(point(on.shapes(u"point"_s)[0]["position"_L1]), {10, 10}) < 1e-6);
    on.project.undo(); // the sketch itself: a drag that moved nothing is no step
    QVERIFY(!on.mode().sketch() || on.mode().sketch()->id != u"sketch-2"_s);
}

// R-SKT-008 C10, SCR-SKETCH-01.I3
void ViewportDrawingTest::construction() {
    Drawn on;
    on.press(Qt::Key_C);
    on.pick(0, 20);
    on.pick(10, 20);
    on.press(Qt::Key_Escape);
    on.pick(10, 20);
    QVERIFY(on.tool(u"construction"_s)->isEnabled());
    on.tool(u"construction"_s)->trigger();
    QCOMPARE(on.shapes(u"circle"_s, true).size(), 1);
    QCOMPARE(on.mode().picks().selected().size(), 1);
    QVERIFY(on.sketch().regions.empty());
    on.press(Qt::Key_X);
    QCOMPARE(on.shapes(u"circle"_s, true).size(), 0);
    QCOMPARE(on.sketch().regions.size(), std::size_t(1));
    on.project.undo();
    QCOMPARE(on.shapes(u"circle"_s, true).size(), 1);
}

// #157: at 200 % a point catches from twice as far, and the pointer still means the same place.
void ViewportDrawingTest::reachGrowsWithTheScale() {
    for (const int percent : {100, 200}) {
        Drawn on;
        setInterfaceScale(percent);
        QTest::qWait(50);
        on.straight();
        on.press(Qt::Key_L);
        on.pick(30, 10);
        on.pick(50, 40);
        on.press(Qt::Key_Escape);
        on.pick(-30, 0);
        on.click(on.at(30, 10) - QPointF(12, 0)); // 12 pixels from the first line
        QCOMPARE(on.shapes(u"line"_s).size(), 2);
        const auto end = point(on.shapes(u"line"_s)[1]["end"_L1]);
        QCOMPARE(on.rules().count(u"coincident"_s), percent == 200 ? 1 : 0);
        QVERIFY(apart(end, percent == 200 ? Vec2{30, 10} : Vec2{27, 10}) < 0.4);
        setInterfaceScale(100);
    }
}

// #163, SCR-SKETCH-01.E4: the fields stay in the view, beside the pointer, and off everything that can be pressed over the view, in
// letters of any width.
void ViewportDrawingTest::theFieldsCoverNoButton() {
    const LettersOfTest letters;
    for (const int wider : {100, 130})
        for (const int percent : {100, 200}) {
            Drawn on;
            setInterfaceScale(percent);
            const auto back = qScopeGuard([] { setInterfaceScale(100); });
            letters.use(wider, on.view);
            QTest::qWait(50);
            on.straight();
            on.press(Qt::Key_R);
            on.pick(-10, 10);
            const auto *frame = on.view.findChild<QWidget *>(u"SCR-SKETCH-01.E4"_s);
            QVERIFY(frame);
            const auto buttons = on.view.findChildren<QAbstractButton *>();
            for (int x = 10; x < on.view.width(); x += 45)
                for (int y = 10; y < on.view.height(); y += 45) {
                    on.mouse(QEvent::MouseMove, QPointF(x, y), Qt::NoButton, Qt::NoButton);
                    if (on.view.isOnCorner(QPointF(x, y)))
                        continue; // the widget in the corner has the pointer
                    const auto place = frame->geometry();
                    const auto where = u"at %1 % with letters of %2 % and the pointer at %3, %4"_s.arg(percent).arg(wider).arg(x).arg(y);
                    QVERIFY2(frame->isVisible(), qPrintable(where));
                    QVERIFY2(on.view.rect().contains(place), qPrintable(where));
                    QVERIFY2(!place.contains(x, y), qPrintable(where));
                    for (const auto *button : buttons)
                        if (button->isVisible()) {
                            const QRect covered(button->mapTo(&on.view, QPoint()), button->size());
                            const auto name = button->text().isEmpty() ? button->accessibleName() : button->text();
                            QVERIFY2(!place.intersects(covered), qPrintable(name + u" under the fields "_s + where));
                        }
                }
        }
}

void ViewportDrawingTest::nothingIsDrawnFromTheSide() {
    Drawn on;
    on.press(Qt::Key_L);
    on.view.setCamera({{0, 0, 0}, 0, 0, 200, false});
    on.click(on.view.rect().center() + QPointF(20, 5));
    QVERIFY(!on.mode().drawing().isDrawing());
    QCOMPARE(on.hint(), u"The sketch is seen from the side. Turn the view to draw in it"_s);
}

QTEST_MAIN(ViewportDrawingTest)
#include "viewport_drawing_test.moc"
