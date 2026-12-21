// The point that a sketch counts from, as a member sets it in the view (R-SKT-056, SCR-SKETCH-01.E18, S13, I21, I22, DLG-SKETCH-06).
#include "dialogs.h"
#include "dimension_fixture.h"
#include "plane_sketch_fixture.h"
#include "sketch_origin_mark.h"
#include "sketch_rulers.h"

#include <QDialog>
#include <QFont>
#include <QGuiApplication>
#include <QMenu>
#include <QPushButton>

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace {

const QByteArray TOP = R"({"plane":"top"})";
// 100 x 60 with its bottom left corner at 10, 5; line-1 to line-4 from the bottom, counter-clockwise.
const QByteArray BESIDE = line("line-1", 10, 5, 110, 5) + "," + line("line-2", 110, 5, 110, 65) + "," + line("line-3", 110, 65, 10, 65) + "," + line("line-4", 10, 65, 10, 5);

bool isAt(const std::optional<Vec2> &a, const Vec2 &b, double by = 1e-6) { return a && std::hypot(a->x - b.x, a->y - b.y) <= by; }

struct Counted : OnAPlane {
    const std::optional<Vec2> &origin() { return sketch().origin; }
    QByteArray drawnShapes() { return QJsonDocument(sketch().entities).toJson() + QJsonDocument(constraints()).toJson(); }
    void set(double x, double y) {
        const auto number = [](double value) { return QByteArray::number(value, 'g', 17); };
        QVERIFY2(runCommand(project, "set_origin", R"({"feature":")" + sketch().id.toUtf8() + R"(","x":)" + number(x) + R"(,"y":)" + number(y) + "}"),
                 qPrintable(project.problem()));
    }

    // Looks straight at the plane, `units` of the view to the millimetre, at a point of the sketch.
    void lookAt(const Vec2 &middle, double units = 5) {
        auto camera = view.camera();
        camera.centre = place().at(middle);
        camera.perspective = false;
        camera.height = view.height() / units;
        view.setCamera(camera);
        layers();
    }
    // The entry of the menu of a right-click at a point of the sketch; the menu is closed again.
    QAction *entry(double x, double y, const QString &name) {
        for (auto *old : view.findChildren<QMenu *>(u"sketchMenu"_s))
            delete old;
        const auto place = at(x, y);
        move(place);
        mouse(QEvent::MouseButtonPress, place, Qt::RightButton, Qt::RightButton);
        mouse(QEvent::MouseButtonRelease, place, Qt::RightButton, Qt::NoButton);
        const auto *menu = view.findChild<QMenu *>(u"sketchMenu"_s);
        auto *found = menu ? menu->findChild<QAction *>(name) : nullptr;
        for (auto *open : view.findChildren<QMenu *>(u"sketchMenu"_s))
            open->close();
        return found;
    }
    void choose(double x, double y, const QString &name) {
        auto *action = entry(x, y, name);
        QVERIFY2(action && action->isEnabled(), qPrintable(action ? action->text() : name));
        action->trigger();
    }

    QDialog *dialog() const {
        for (auto *open : view.findChildren<QDialog *>(u"DLG-SKETCH-06"_s))
            if (open->isVisible())
                return open;
        return nullptr;
    }
    // Opens the dialog from the menu of a point.
    void ask(double x = 10, double y = 5) {
        choose(x, y, u"setOrigin"_s);
        QVERIFY(dialog());
        QApplication::processEvents(); // what the closing menu left behind
        QVERIFY(dialog());
        QVERIFY(windowHasKeys(*dialog()));
    }
    ValueField &field(int number) const { return *dialog()->findChild<ValueField *>(u"DLG-SKETCH-06.E%1"_s.arg(number)); }
    QPushButton &button(int number) const { return *dialog()->findChild<QPushButton *>(u"DLG-SKETCH-06.E%1"_s.arg(number)); }
    void write(int number, const QString &text) const {
        auto *line = field(number).line();
        line->setFocus();
        line->selectAll();
        QTest::keyClicks(line, text);
    }

    // The places in the view where the rulers write 0, in pixels of the screen; NaN where they do not.
    Vec2 zeros() {
        layers();
        Vec2 found{NAN, NAN};
        for (const auto &label : mode().rulers().labels())
            if (!label.isName && label.value == 0)
                (label.isAtBottom ? found.x : found.y) = label.line;
        return found;
    }
    // Where a point of the sketch is in a picture of the view.
    Vec2 pixel(const Vec2 &point) { return view.camera().project(place().at(point), view.pixelSize()).at; }
};

} // namespace

class ViewportSketchOriginTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void fromTheMenu();
    void whereItCannotBe();
    void typed();
    void refusedAndLeft();
    void aNewNameInTheDialog();
    void theDialogFollowsTheProject();
    void theMark();
    void whatCountsFromIt();
    void whatStaysAtThePlane();
    void aDimensionToIt();
    void onlyTheOriginMoves();
    void everyScaleAndFont();
};

VIEWPORT_INIT_TEST_CASE(ViewportSketchOriginTest)

// R-SKT-056 TC-1, TC-2; R-SKT-056.C3, C4; SCR-SKETCH-01.I21
void ViewportSketchOriginTest::fromTheMenu() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.lookAt({30, 20});
    QVERIFY(!on.origin());
    QVERIFY(!on.entry(0, 0, u"resetOrigin"_s)); // it is the plane's own
    // A point of a shape, also when the click is a little beside it.
    on.choose(10.4, 5.3, u"setOriginHere"_s);
    QVERIFY(isAt(on.origin(), {10, 5}));
    on.choose(10, 5, u"resetOrigin"_s);
    QVERIFY(!on.origin());
    // An empty place: the crossing of the grid next to it.
    on.choose(30.6, 24.5, u"setOriginHere"_s);
    QVERIFY(on.origin());
    const auto first = *on.origin();
    QVERIFY(std::hypot(first.x - 30.6, first.y - 24.5) < 8);
    QCOMPARE(std::remainder(first.x, 1.0), 0.0);
    QCOMPARE(std::remainder(first.y, 1.0), 0.0);
    // The crossings go with the origin: from a corner that is off the plane's grid they are off it as well.
    on.set(10.25, 5.5);
    on.lookAt({30, 20});
    on.choose(40.6, 34.4, u"setOriginHere"_s);
    QCOMPARE(std::remainder(on.origin()->x - 10.25, 1.0), 0.0);
    QCOMPARE(std::remainder(on.origin()->y - 5.5, 1.0), 0.0);
    // Each is one step back.
    on.project.undo();
    QVERIFY(isAt(on.origin(), {10.25, 5.5}));
    on.project.redo();
    QVERIFY(!isAt(on.origin(), {10.25, 5.5}));
}

// R-SKT-056.C3: no entry on a line, and a reason where one can do nothing.
void ViewportSketchOriginTest::whereItCannotBe() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.lookAt({30, 20});
    QVERIFY(!on.entry(40, 5, u"setOriginHere"_s));
    QVERIFY(!on.entry(40, 5, u"setOrigin"_s));
    const auto *here = on.entry(0, 0, u"setOriginHere"_s);
    QVERIFY(here && !here->isEnabled());
    QCOMPARE(here->text(), u"Set origin here · It is here already"_s);
    QVERIFY(on.entry(0, 0, u"setOrigin"_s)->isEnabled());

    // The plane seen from its side: a place in the view is no point of it.
    auto camera = on.view.camera();
    camera.elevation = 0;
    camera.azimuth = 0;
    on.view.setCamera(camera);
    on.layers();
    const auto *side = on.entry(0, 0, u"setOriginHere"_s);
    if (side && !side->isEnabled()) // else the click has found a point of a shape, which is a point from there as well
        QVERIFY(side->text().contains(u" · "_s));
}

// R-SKT-056 TC-2; DLG-SKETCH-06.E1 to E4, I1, I2, A1
void ViewportSketchOriginTest::typed() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.lookAt({30, 20});
    on.ask();
    QCOMPARE(on.field(1).line()->accessibleName(), u"X"_s);
    QCOMPARE(on.field(2).line()->accessibleName(), u"Y"_s);
    QVERIFY(on.field(1).line()->hasFocus());
    QVERIFY(!on.button(3).isEnabled()); // there is nothing to put back
    on.write(1, u"10"_s);
    QTest::keyClick(on.field(1).line(), Qt::Key_Tab);
    QVERIFY(on.field(2).line()->hasFocus());
    on.write(2, u"5"_s);
    on.button(4).click();
    QVERIFY(!on.dialog());
    QVERIFY(isAt(on.origin(), {10, 5}));

    QVERIFY(runCommand(on.project, "add_parameter", R"({"name":"width","formula":"60","kind":"length"})"));
    on.ask();
    QVERIFY(on.button(3).isEnabled());
    on.write(1, u"width / 2"_s);
    QTest::keyClick(on.field(1).line(), Qt::Key_Return);
    QVERIFY(!on.dialog());
    QVERIFY(isAt(on.origin(), {30, 5}));
    on.project.undo(); // one step
    QVERIFY(isAt(on.origin(), {10, 5}));

    on.ask();
    on.button(3).click();
    QVERIFY(!on.dialog());
    QVERIFY(!on.origin());

    // Another unit: a number counts in it, and a value that nobody changed stays exactly as it was.
    on.set(10.123456, 5);
    QVERIFY(runCommand(on.project, "set_units", R"({"units":"in_decimals"})"));
    on.ask(10.123456, 5);
    on.write(2, u"1"_s);
    QTest::keyClick(on.field(2).line(), Qt::Key_Return);
    QVERIFY2(isAt(on.origin(), {10.123456, 25.4}, 1e-9), qPrintable(u"%1, %2"_s.arg(on.origin()->x, 0, 'g', 12).arg(on.origin()->y, 0, 'g', 12)));
}

// R-SKT-056 TC-2; DLG-SKETCH-06.S1, I2
void ViewportSketchOriginTest::refusedAndLeft() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.lookAt({30, 20});
    on.set(10, 5);
    const auto before = on.project.query(u"sketch"_s, on.asked());
    on.ask();
    on.write(2, u"abc +"_s);
    on.button(4).click();
    QVERIFY(on.dialog());
    QVERIFY(!on.field(2).problem().isEmpty());
    QVERIFY(on.field(2).line()->hasFocus());
    QCOMPARE(on.project.query(u"sketch"_s, on.asked()), before);
    QTest::keyClick(on.field(2).line(), Qt::Key_Escape); // the text
    if (on.dialog())
        QTest::keyClick(on.field(2).line(), Qt::Key_Escape); // the dialog
    QVERIFY(!on.dialog());
    QCOMPARE(on.project.query(u"sketch"_s, on.asked()), before);

    // Done with nothing changed makes no step: undo takes the origin away.
    on.ask();
    on.button(4).click();
    QVERIFY(!on.dialog());
    on.project.undo();
    QVERIFY(!on.origin());
    on.project.redo();

    // Another window or the view gets the keys.
    on.ask();
    on.write(1, u"77"_s);
    on.window.activateWindow();
    QTRY_VERIFY(!on.dialog());
    QVERIFY(isAt(on.origin(), {10, 5}));
}

// DLG-SKETCH-06: a name that the project does not have asks for its value, and is made in the same step.
void ViewportSketchOriginTest::aNewNameInTheDialog() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.lookAt({30, 20});
    on.ask();
    on.write(1, u"=inset"_s);
    inTheDialog([](QDialog &question) {
        QCOMPARE(question.objectName(), u"DLG-PARAM-01"_s);
        auto *line = question.findChildren<QLineEdit *>().first();
        line->selectAll();
        QTest::keyClicks(line, u"12"_s);
        QTest::keyClick(line, Qt::Key_Return);
    });
    QTest::keyClick(on.field(1).line(), Qt::Key_Return);
    QVERIFY(!on.dialog());
    QVERIFY(isAt(on.origin(), {12, 0}));
    on.project.undo();
    QVERIFY(!on.origin());
    QVERIFY(readParameters(on.project).isEmpty());
}

void ViewportSketchOriginTest::theDialogFollowsTheProject() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.lookAt({30, 20});
    on.set(10, 5);
    on.ask();
    on.project.undo();
    QVERIFY(!on.dialog()); // it showed a point that is not the origin any more
    on.ask();
    on.mode().finish();
    QVERIFY(!on.dialog());
}

// R-SKT-056.C7; SCR-SKETCH-01.E18, S13
void ViewportSketchOriginTest::theMark() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.lookAt({10, 5});
    const auto plain = on.layers().layers.size();
    QVERIFY(!on.mode().originMark().letter());
    on.set(10, 5);
    const auto drawn = on.layers();
    QCOMPARE(drawn.layers.size(), plain + 1); // the small cross at the plane's 0,0
    const auto letter = on.mode().originMark().letter();
    QVERIFY(letter);
    const auto at = on.pixel({10, 5});
    const double unit = drawn.scale;
    QVERIFY(letter->from.x >= at.x + 4 * unit && letter->to.x < at.x + 40 * unit);
    QVERIFY(letter->from.y >= at.y + 4 * unit && letter->to.y < at.y + 40 * unit);
    // Under the shapes, as the mark is.
    const auto label = std::find_if(drawn.labels.begin(), drawn.labels.end(), [&](const render::Label &one) { return one.at.x == letter->from.x && one.at.y == letter->from.y; });
    QVERIFY(label != drawn.labels.end());
    QVERIFY(label->under < drawn.layers.size());
    on.project.undo();
    QCOMPARE(on.layers().layers.size(), plain);
    QVERIFY(!on.mode().originMark().letter());
}

// R-SKT-056 TC-1, TC-5; R-SKT-056.C7, C8: the grid and the rulers count from it, on each plane and on a face.
void ViewportSketchOriginTest::whatCountsFromIt() {
    Counted on;
    on.box();
    for (const auto &where : {TOP, QByteArray(R"({"plane":"front"})"), QByteArray(R"({"plane":"right","offset":15})"), TOP_FACE}) {
        on.sketchOn(where, BESIDE);
        QVERIFY(!on.origin());
        on.lookAt({10.25, 5.5});
        const auto before = on.zeros(), own = on.pixel({});
        QVERIFY2(std::abs(before.x - own.x) < 0.01 && std::abs(before.y - own.y) < 0.01, where);
        const auto plane = on.place();
        on.set(10.25, 5.5);
        const auto now = on.zeros(), local = on.pixel({10.25, 5.5});
        QVERIFY2(std::abs(now.x - local.x) < 0.01 && std::abs(now.y - local.y) < 0.01, where);
        QCOMPARE(on.place(), plane); // C8: the placement stays
        const auto counted = on.sketch().counted();
        QCOMPARE(counted.x, plane.x);
        QVERIFY(length(counted.origin - plane.at({10.25, 5.5})) < 1e-9);
    }
}

// R-SKT-056 TC-5; R-SKT-047.C4: the arrows of the selected sketch stay at the 0,0 of the plane.
void ViewportSketchOriginTest::whatStaysAtThePlane() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.set(10, 5);
    const auto id = on.sketch().id;
    const auto zero = on.place().origin;
    on.mode().finish();
    on.window.findChild<WorkspaceFrame *>()->setWorkspace(WorkspaceFrame::Model);
    on.window.selection().set({{id.toStdString(), Kind::body, 0}});
    on.view.capture();
    const auto &shown = on.view.findChild<SketchInPlace *>()->shown();
    QCOMPARE(shown.size(), std::size_t{1});
    QVERIFY(length(shown.front().origin - zero) < 1e-9);
}

// R-SKT-056 TC-3, TC-5; R-SKT-056.C6: a dimension to the origin counts from the point that it had then.
void ViewportSketchOriginTest::aDimensionToIt() {
    Measuring on;
    on.openWith(BESIDE);
    QVERIFY(runCommand(on.project, "set_origin", R"({"feature":"sketch-2","x":10,"y":5})"));
    auto camera = on.view.camera();
    camera.centre = on.sketch().place.at({60, 35});
    on.view.setCamera(camera);
    on.tool(u"dimension"_s)->trigger();
    on.click(on.at(110, 65)); // the corner across
    on.move(on.at(10, 5));
    on.click(on.at(10, 5)); // the end of a line comes before the mark
    on.press(Qt::Key_Escape);
    on.press(Qt::Key_Escape);

    QVERIFY(runCommand(on.project, "set_origin", R"({"feature":"sketch-2","x":-20,"y":5})")); // where no shape has a point
    on.tool(u"dimension"_s)->trigger();
    on.click(on.at(110, 65));
    on.click(on.at(-20, 5));
    on.point(45, 90); // above both: the distance across
    QVERIFY2(on.first() == u"130"_s, qPrintable(on.first() + u" / "_s + on.hint()));
    on.click(on.at(45, 90));
    QVERIFY(on.line());
    on.press(Qt::Key_Return);
    QCOMPARE(on.sizes(), QStringList{u"130"_s});
    // It keeps its point when the origin goes elsewhere.
    QVERIFY(runCommand(on.project, "set_origin", R"({"feature":"sketch-2"})"));
    QCOMPARE(on.sizes(), QStringList{u"130"_s});
}

// R-SKT-056.C5: the shapes, their rules and the place stay as they are.
void ViewportSketchOriginTest::onlyTheOriginMoves() {
    Counted on;
    on.sketchOn(TOP, BESIDE);
    on.lookAt({30, 20});
    QVERIFY(runCommand(on.project, "lock_position", R"({"feature":"sketch-2","items":[{"entity":"line-1"}]})"));
    const auto before = on.drawnShapes();
    on.choose(110, 65, u"setOriginHere"_s);
    QVERIFY(isAt(on.origin(), {110, 65}));
    QCOMPARE(on.drawnShapes(), before);
    on.lookAt({110, 65});
    on.choose(110, 65, u"resetOrigin"_s);
    QVERIFY(!on.origin());
    QCOMPARE(on.drawnShapes(), before);
}

// The dialog shows all that it says at every size and with a wide font, inside the screen and beside the click.
void ViewportSketchOriginTest::everyScaleAndFont() {
    const auto usual = QGuiApplication::font();
    auto wide = usual;
    wide.setLetterSpacing(QFont::PercentageSpacing, 180);
    for (const int percent : {100, 200})
        for (const auto &font : {usual, wide}) {
            QApplication::setFont(font);
            Counted on;
            on.setScale(percent);
            on.sketchOn(TOP, BESIDE);
            on.lookAt({30, 20});
            on.set(10, 5);
            on.lookAt({70, 5}); // the origin left of the middle: the window is wider than some screens
            on.ask();
            const auto &dialog = *on.dialog();
            QApplication::processEvents();
            const auto screen = dialog.screen()->availableGeometry();
            const auto frame = dialog.frameGeometry();
            const QString size = u"%1 %, %2 x %3 at %4, %5 on %6 x %7"_s.arg(percent).arg(frame.width()).arg(frame.height()).arg(frame.x()).arg(frame.y()).arg(screen.width()).arg(screen.height());
            QVERIFY2(screen.contains(dialog.frameGeometry()), qPrintable(size));
            QVERIFY2(dialog.width() >= 300 * percent / 100, qPrintable(size));
            for (const auto *part : dialog.findChildren<QWidget *>())
                if (part->isVisible() && !part->isWindow() && (qobject_cast<const QLabel *>(part) || qobject_cast<const QPushButton *>(part))) {
                    const auto needed = qobject_cast<const QPushButton *>(part) ? QSize(part->sizeHint().width(), part->fontMetrics().height()) : part->hasHeightForWidth() ? QSize(part->minimumSizeHint().width(), part->heightForWidth(part->width())) : part->sizeHint();
                    QVERIFY2(part->width() >= needed.width() && part->height() >= needed.height(), qPrintable(size + u" cuts %1: %2 x %3 of %4 x %5"_s.arg(part->accessibleName()).arg(part->width()).arg(part->height()).arg(needed.width()).arg(needed.height())));
                }
            QVERIFY(on.mode().originMark().letter());
            on.dialog()->reject();
        }
    QApplication::setFont(usual);
    setInterfaceScale(100);
}

QTEST_MAIN(ViewportSketchOriginTest)
#include "viewport_sketch_origin_test.moc"
