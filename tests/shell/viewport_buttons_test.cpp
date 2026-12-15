// The buttons "Pan" and "Orbit" in the corner of the 3D view, without a display (R-VIEW-013).
#include "viewport_fixture.h"
#include "theme.h"
#include "view_cube.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QAccessible>
#include <QLabel>

using namespace Qt::StringLiterals;

namespace {

// A block of 100 mm, seen from the front with its top face selected, and the buttons of the corner.
struct Corner : Opened {
    QAbstractButton *pan = window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E9"_s);
    QAbstractButton *orbit = window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E10"_s);
    QAbstractButton *projection = window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E2"_s);
    QAbstractButton *swap = window.findChild<QAbstractButton *>(u"SCR-SHELL-06.E8"_s);
    QWidget *cube = window.findChild<QWidget *>(u"SCR-SHELL-06.E1"_s);
    QLabel *hint = window.findChild<QLabel *>(u"hint"_s);
    std::vector<Item> top;

    explicit Corner(QSize size = {1280, 800}) : Opened(R"("width":100,"depth":100,"distance":100)", size) {
        look(StandardView::top, {50, 50, 50}, 300);
        click(seen({50, 50, 100}));
        top = selected();
        front();
    }
    void front() { look(StandardView::front, {50, 50, 50}, 300); }
    bool found() const { return swap && pan && orbit && projection && cube && hint && top.size() == 1 && top[0].kind == Kind::face; }
    void press(Qt::Key key) { QTest::keyClick(&window, key); }
    Qt::CursorShape pointer() const { return view.cursor().shape(); }
    QRect placeOf(const QWidget *widget) const { return {widget->mapTo(&view, QPoint()), widget->size()}; }
    bool isUpright() const { // a vertical edge of the block is still vertical in the picture
        auto flat = view.camera();
        flat.perspective = false;
        return std::abs(flat.project({100, 0, 0}, size()).at.x - flat.project({100, 0, 100}, size()).at.x) < 0.01;
    }
    void buildSketch() { window.tools().build(u"sketch"_s, [] {}, [] {}); }
};

// For a failed check: where a point of the model is in the picture, and where it should be.
QByteArray where(const QPointF &wanted, const Vec2 &got) {
    return u"at %1, %2 instead of %3, %4: %5 pixels off"_s.arg(got.x).arg(got.y).arg(wanted.x()).arg(wanted.y()).arg(apart(wanted, got)).toUtf8();
}
QByteArray numbers(const render::Camera &camera) {
    return u"azimuth %1, elevation %2, centre %3, %4, %5, height %6"_s.arg(camera.azimuth).arg(camera.elevation)
        .arg(camera.centre.x).arg(camera.centre.y).arg(camera.centre.z).arg(camera.height).toUtf8();
}

bool isSame(const render::Camera &a, const render::Camera &b) {
    return length(a.centre - b.centre) < 1e-9 && a.azimuth == b.azimuth && a.elevation == b.elevation && a.height == b.height;
}

// The app's font, put back at the end.
struct AppFont {
    const QFont usual = QApplication::font();
    void enlarge(double by) const {
        auto font = usual;
        font.setPointSizeF(font.pointSizeF() * by);
        QApplication::setFont(font);
    }
    ~AppFont() { QApplication::setFont(usual); }
};

} // namespace

class ViewportButtonsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }

    void panAndOrbitWithTheLeftButton();
    void aPressBesideAnEdgeTakesTheEdge();
    void nothingIsSelected();
    void cubeAndProjectionWorkInAMode();
    void theOtherWaysToMoveGoOn();
    void hintsAndWaysOut();
    void escEndsTheButtonFirst();
    void escDuringADrag();
    void namesKeysAndToolTips();
    void fitsIntoASmallWindow();
    void checkedIsSeenInBothThemes();
};

VIEWPORT_INIT_TEST_CASE(ViewportButtonsTest)

// R-VIEW-013 TC-1
void ViewportButtonsTest::panAndOrbitWithTheLeftButton() {
    Corner on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    const auto cube = on.placeOf(on.cube), pan = on.placeOf(on.pan), orbit = on.placeOf(on.orbit), projection = on.placeOf(on.projection);
    QVERIFY(pan.top() > cube.bottom() && orbit.top() == pan.top() && orbit.left() > pan.right());
    QVERIFY(projection.top() > pan.bottom() && projection.top() > orbit.bottom());
    QVERIFY(std::abs(orbit.right() - cube.right()) <= 1 && std::abs(projection.right() - cube.right()) <= 1);

    QTest::mouseClick(on.pan, Qt::LeftButton);
    QVERIFY(on.pan->isChecked() && !on.orbit->isChecked());
    const Vec3 grabbed{80, 0, 70}; // on the front face, well inside its outline: rounding may put a press on the outline beside it
    const auto from = on.seen(grabbed);
    on.move(from);
    QCOMPARE(on.pointer(), Qt::OpenHandCursor);
    QVERIFY(!on.view.hovered());
    const auto before = on.view.camera();
    on.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    QCOMPARE(on.pointer(), Qt::ClosedHandCursor);
    for (int i = 1; i <= 10; ++i) { // from the first pixel on
        const auto at = from + QPointF(5 * i, 3 * i);
        on.mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::LeftButton);
        const auto there = on.view.camera().project(grabbed, on.size()).at;
        QVERIFY2(apart(at, there) < 1, where(at, there));
        QCOMPARE(on.pointer(), Qt::ClosedHandCursor);
    }
    on.mouse(QEvent::MouseButtonRelease, from + QPointF(50, 30), Qt::LeftButton, Qt::NoButton);
    QCOMPARE(on.pointer(), Qt::OpenHandCursor);
    QCOMPARE(on.view.camera().azimuth, before.azimuth);
    QCOMPARE(on.view.camera().elevation, before.elevation);
    QVERIFY(on.pan->isChecked());
    QVERIFY(!on.view.hovered());

    on.front();
    QTest::mouseClick(on.orbit, Qt::LeftButton);
    QVERIFY(on.orbit->isChecked() && !on.pan->isChecked());
    on.move({300, 200});
    QCOMPARE(on.pointer(), Qt::BitmapCursor);
    const auto start = on.seen(grabbed);
    on.drag(Qt::LeftButton, start, start + QPointF(50, 20));
    QVERIFY2(std::abs(on.view.camera().azimuth - before.azimuth) > 5, numbers(on.view.camera()));
    QVERIFY2(std::abs(on.view.camera().elevation - before.elevation) > 2, numbers(on.view.camera()));
    const auto there = on.view.camera().project(grabbed, on.size()).at;
    QVERIFY2(apart(start, there) < 1, where(start, there)); // about the point of the press
    QVERIFY2(on.isUpright(), numbers(on.view.camera()));
    QVERIFY(!on.view.hovered());
    on.click(on.seen({50, 0, 50})); // another face
    QVERIFY(!on.view.hovered());
    QCOMPARE(on.selected(), on.top);
    QVERIFY(on.orbit->isChecked());

    QTest::mouseClick(on.orbit, Qt::LeftButton);
    on.move({300, 200});
    QCOMPARE(on.pointer(), Qt::ArrowCursor);
}

// R-VIEW-002.C4: a member who aims at an edge is as often beside the model as on it. The edge is under the pointer either way.
void ViewportButtonsTest::aPressBesideAnEdgeTakesTheEdge() {
    const struct {
        Vec3 point;
        QPointF outward;
    } places[] = {{{100, 0, 100}, {0.3, -0.3}}, {{100, 0, 100}, {2.5, -2.5}}, {{100, 0, 50}, {0.3, 0}}, {{100, 0, 50}, {4, 0}}, {{0, 0, 50}, {-4, 0}}};
    Corner on;
    QVERIFY(on.found());
    for (const bool orbit : {false, true}) {
        (orbit ? on.orbit : on.pan)->click();
        for (const auto &[point, outward] : places) {
            on.front();
            const auto from = on.seen(point) + outward, by = QPointF(200, 60);
            QVERIFY(!on.view.scene().surface(on.view.camera(), on.size(), {from.x(), from.y()})); // beside the model
            on.drag(Qt::LeftButton, from, from + by);
            const auto there = on.view.camera().project(point, on.size()).at;
            const auto expected = from - outward + (orbit ? QPointF() : by);
            // An orbit turns what lies beside the point of the press a little around it.
            QVERIFY2(apart(expected, there) < (orbit ? 8 : 1), (orbit ? "orbit, " : "pan, ") + where(expected, there));
        }
    }
    on.orbit->click();
    on.pan->click();
    on.front();
    const auto centre = on.seen({50, 50, 50}); // far from any edge it is the depth of the centre, as before
    on.drag(Qt::LeftButton, {60, 60}, {160, 100});
    const auto there = on.view.camera().project({50, 50, 50}, on.size()).at;
    QVERIFY2(apart(centre + QPointF(100, 40), there) < 1, where(centre + QPointF(100, 40), there));
}

// C4, also for what is not in the test case: a double click, a box, with Shift, beside the model, and with Alt, which is the middle button.
void ViewportButtonsTest::nothingIsSelected() {
    for (const bool orbit : {false, true}) {
        Corner on;
        QVERIFY(on.found());
        on.move(on.seen({50, 0, 50}));
        QVERIFY(on.view.hovered());
        (orbit ? on.orbit : on.pan)->click();
        QVERIFY(!on.view.hovered()); // the highlight from before goes too
        on.doubleClick(on.seen({50, 0, 50}));
        QCOMPARE(on.selected(), on.top);
        on.click(on.seen({50, 0, 50}), Qt::ShiftModifier);
        QCOMPARE(on.selected(), on.top);
        on.click({20, 20});
        QCOMPARE(on.selected(), on.top);
        on.click(on.seen({50, 0, 50}), Qt::AltModifier);
        QCOMPARE(on.selected(), on.top);
        on.drag(Qt::LeftButton, {20, 20}, {on.size().width - 20, on.size().height - 20});
        QCOMPARE(on.selected(), on.top);
        QVERIFY(!on.view.hovered());

        on.front();
        const auto before = on.view.camera();
        on.drag(Qt::LeftButton, on.seen({50, 0, 50}), on.seen({50, 0, 50}) + QPointF(40, 0), Qt::AltModifier);
        QVERIFY(on.view.camera().azimuth != before.azimuth); // orbits as the middle button does, also with Pan on
        QCOMPARE(on.selected(), on.top);

        (orbit ? on.orbit : on.pan)->click();
        on.front();
        on.click(on.seen({50, 0, 50}));
        QVERIFY(on.selected() != on.top && on.selected().size() == 1);
    }
}

void ViewportButtonsTest::cubeAndProjectionWorkInAMode() {
    Corner on;
    QVERIFY(on.found());
    on.pan->click();
    const bool perspective = on.view.camera().perspective;
    QTest::mouseClick(on.projection, Qt::LeftButton);
    QVERIFY(on.view.camera().perspective != perspective);
    QVERIFY(on.pan->isChecked());

    on.front();
    on.move({200, 200});
    QCOMPARE(on.pointer(), Qt::OpenHandCursor);
    const auto &cube = static_cast<const ViewCube &>(*on.cube);
    const auto place = cube.placeOf(render::corner(1, -1, 1));
    QVERIFY(place);
    const auto at = cube.mapTo(&on.view, *place);
    on.move(at);
    QCOMPARE(on.pointer(), Qt::ArrowCursor); // a press there does not pan
    on.drag(Qt::LeftButton, at, at);
    QTRY_VERIFY(!on.view.isMoving());
    QVERIFY(degrees(on.view.camera().back(), {1, -1, 1}) < 0.01);
    QVERIFY(on.pan->isChecked());
    QCOMPARE(on.selected(), on.top);
    for (const auto *button : {on.pan, on.orbit, on.projection})
        QCOMPARE(button->cursor().shape(), Qt::ArrowCursor);
}

// R-VIEW-013 TC-2, C8
void ViewportButtonsTest::theOtherWaysToMoveGoOn() {
    Corner on;
    QVERIFY(on.found());
    on.pan->click();
    const auto at = on.seen({50, 0, 50});
    const auto before = on.view.camera();
    on.wheel(at, 1);
    QVERIFY(on.view.camera().height < before.height);
    on.pinch(at, -0.2);
    QVERIFY(!on.view.hovered());
    on.front();
    on.drag(Qt::MiddleButton, at, at + QPointF(40, 0));
    QVERIFY(on.view.camera().azimuth != before.azimuth);
    QCOMPARE(on.pointer(), Qt::OpenHandCursor);
    const auto turned = on.view.camera();
    on.drag(Qt::MiddleButton, at, at + QPointF(40, 0), Qt::ShiftModifier);
    QCOMPARE(on.view.camera().azimuth, turned.azimuth);
    QVERIFY(length(on.view.camera().centre - turned.centre) > 1);
    on.fingers(at, {30, 0}, Qt::AltModifier);
    QVERIFY(on.view.camera().azimuth != turned.azimuth);
    QVERIFY(on.pan->isChecked());
    QVERIFY(!on.view.hovered());
    QCOMPARE(on.selected(), on.top);
}

// R-VIEW-013 TC-2, C6 and C7
void ViewportButtonsTest::hintsAndWaysOut() {
    Corner on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    const auto usual = on.hint->text();
    on.pan->click();
    QCOMPARE(on.hint->text(), u"Drag to pan · Esc to stop"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(!on.pan->isChecked());
    QCOMPARE(on.selected(), on.top);
    QCOMPARE(on.hint->text(), usual);

    on.orbit->click();
    QCOMPARE(on.hint->text(), u"Drag to orbit · Esc to stop"_s);
    on.settings.setGuided(false); // the way out is always said
    QCOMPARE(on.hint->text(), u"Drag to orbit · Esc to stop"_s);
    on.settings.setGuided(true);
    on.buildSketch();
    QVERIFY(on.orbit->isChecked());
    on.window.tools().start(u"sketch"_s);
    QCOMPARE(on.window.tools().active(), u"sketch"_s);
    QVERIFY(!on.orbit->isChecked());
    QVERIFY(on.hint->text() != u"Drag to orbit · Esc to stop"_s);
    on.window.tools().endActive();

    on.pan->click();
    QVERIFY(on.pan->isChecked());
    on.pan->click();
    QVERIFY(!on.pan->isChecked());

    on.pan->click();
    on.window.frame().setWorkspace(WorkspaceFrame::Assembly);
    QVERIFY(!on.pan->isChecked());
    on.window.frame().setWorkspace(WorkspaceFrame::Model);
    QVERIFY(!on.pan->isChecked());

    on.orbit->click();
    on.project.create(u"print3d"_s); // another project
    QVERIFY(!on.orbit->isChecked());
}

// With a tool on, Esc first ends the button, then the tool, then the selection, wherever the focus is.
void ViewportButtonsTest::escEndsTheButtonFirst() {
    Corner on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.window.tools().build(u"extrude"_s, [] {}, [] {});
    on.window.tools().start(u"extrude"_s);
    QCOMPARE(on.window.tools().active(), u"extrude"_s);
    on.pan->setFocus(Qt::TabFocusReason);
    QTest::keyClick(on.pan, Qt::Key_Space);
    QVERIFY(on.pan->isChecked());
    QTest::keyClick(on.pan, Qt::Key_Escape);
    QVERIFY(!on.pan->isChecked());
    QCOMPARE(on.window.tools().active(), u"extrude"_s);
    QTest::keyClick(on.pan, Qt::Key_Escape);
    QCOMPARE(on.window.tools().active(), QString());
    QCOMPARE(on.selected(), on.top);
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_Escape);
    QVERIFY(on.selected().empty());
}

void ViewportButtonsTest::escDuringADrag() {
    Corner on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.pan->click();
    const auto at = on.seen({50, 0, 50});
    on.mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
    on.mouse(QEvent::MouseMove, at + QPointF(20, 0), Qt::NoButton, Qt::LeftButton);
    on.press(Qt::Key_Escape);
    const auto there = on.view.camera();
    on.mouse(QEvent::MouseMove, at + QPointF(60, 0), Qt::NoButton, Qt::LeftButton);
    on.mouse(QEvent::MouseButtonRelease, at + QPointF(60, 0), Qt::LeftButton, Qt::NoButton);
    QVERIFY(isSame(on.view.camera(), there));
    QCOMPARE(on.selected(), on.top);
    QCOMPARE(on.pointer(), Qt::ArrowCursor);
}

// R-VIEW-013 TC-2, C9
void ViewportButtonsTest::namesKeysAndToolTips() {
    Corner on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    for (auto *button : {on.pan, on.orbit}) {
        auto *spoken = QAccessible::queryAccessibleInterface(button);
        QVERIFY(spoken);
        QCOMPARE(spoken->text(QAccessible::Name), button == on.pan ? u"Pan"_s : u"Orbit"_s);
        QCOMPARE(button->text(), button == on.pan ? u"Pan"_s : u"Orbit"_s);
        QVERIFY(button->toolTip().contains(u"left"_s));
        QVERIFY(spoken->state().checkable && !spoken->state().checked);
        button->click();
        QVERIFY(spoken->state().checked);
        button->click();
        QVERIFY(!spoken->state().checked);
    }
    on.view.setFocus();
    QList<QWidget *> order;
    for (int i = 0; i < 6 && !order.contains(on.projection); ++i) {
        QTest::keyClick(on.window.focusWidget(), Qt::Key_Tab);
        order << on.window.focusWidget();
    }
    const auto first = order.indexOf(on.pan);
    QVERIFY(first >= 0);
    QCOMPARE(order.indexOf(on.orbit), first + 1);
    QCOMPARE(order.indexOf(on.projection), first + 2);
    QCOMPARE(order.indexOf(on.swap), first - 1);
    on.view.setFocus();
    QTest::mouseClick(on.pan, Qt::LeftButton);
    QVERIFY(on.view.hasFocus()); // a click leaves the keys with the view
}

// The controls stand under each other with nothing cut off, in the smallest window and with larger letters.
void ViewportButtonsTest::fitsIntoASmallWindow() {
    const AppFont font;
    Corner on;
    QVERIFY(on.found());
    for (const double larger : {1.0, 1.3, 1.6, 2.0, 1.0}) {
        font.enlarge(larger);
        on.swap->click(); // the axis widget and the view cube in turn
        for (const QSize size : {QSize(1280, 800), QSize(800, 480), QSize(300, 200)}) {
            on.window.resize(size); // not smaller than the window allows
            QCoreApplication::sendPostedEvents();
            QTest::qWait(1);
            const auto about = u"letters %1, window %2 x %3, view %4 x %5"_s.arg(larger).arg(on.window.width()).arg(on.window.height())
                                   .arg(on.view.width()).arg(on.view.height());
            const auto corner = on.placeOf(on.window.findChild<QWidget *>(u"SCR-SHELL-02.E8"_s)), swap = on.placeOf(on.swap);
            const int bottom = swap.bottom();
            QVERIFY2(on.view.rect().contains(corner), qPrintable(about));
            QVERIFY2(swap.top() > corner.bottom(), qPrintable(about));
            const auto pan = on.placeOf(on.pan), orbit = on.placeOf(on.orbit), projection = on.placeOf(on.projection);
            for (const auto *button : {on.swap, on.pan, on.orbit, on.projection}) {
                const auto place = on.placeOf(button);
                QVERIFY2(on.view.rect().contains(place), qPrintable(about));
                QVERIFY2(button == on.swap || place.top() > bottom, qPrintable(about));
                QVERIFY2(place.width() >= button->sizeHint().width() && place.height() >= button->sizeHint().height(), qPrintable(about));
            }
            QVERIFY2(pan.right() < orbit.left() && pan.top() == orbit.top(), qPrintable(about));
            QVERIFY2(projection.top() > orbit.bottom(), qPrintable(about));
        }
    }
}

// A button that is on differs from one that is off, and from one with the focus.
void ViewportButtonsTest::checkedIsSeenInBothThemes() {
    for (const auto theme : {Theme::Light, Theme::Dark}) {
        useTheme(theme);
        Corner on;
        QVERIFY(on.found());
        QVERIFY(QTest::qWaitForWindowActive(&on.window));
        const auto ground = [](QWidget *button) { return button->grab().toImage().pixelColor(5, button->height() / 2); };
        const auto off = ground(on.pan);
        on.pan->setFocus(Qt::TabFocusReason);
        QVERIFY(difference(ground(on.pan).rgb(), off.rgb()) < 20);
        on.pan->click();
        on.view.setFocus();
        const auto picture = on.pan->grab().toImage();
        const auto checked = ground(on.pan);
        QVERIFY2(contrast(checked, off) >= 1.8, qPrintable(u"theme %1: %2"_s.arg(int(theme)).arg(contrast(checked, off))));
        double best = 0; // of the letters and the hand
        for (int y = 5; y < picture.height() - 5; ++y)
            for (int x = 5; x < picture.width() - 5; ++x)
                best = std::max(best, contrast(picture.pixelColor(x, y), checked));
        QVERIFY2(best >= 4.5, qPrintable(u"theme %1: %2"_s.arg(int(theme)).arg(best)));
    }
}

QTEST_MAIN(ViewportButtonsTest)
#include "viewport_buttons_test.moc"
