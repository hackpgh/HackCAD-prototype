// The row of icon buttons under the view cube or the axis widget: its place, its look, its tooltips and its names (R-VIEW-015).
#include "interface_scale.h"
#include "sketch_mode.h"
#include "theme.h"
#include "viewport_fixture.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QAccessible>
#include <QHelpEvent>
#include <QImage>
#include <QScreen>
#include <QToolTip>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

#ifdef Q_OS_MACOS
const QString ORBIT_TIP = u"Orbit: drag to turn the view, also over the model; clicks select nothing (Option + scroll)"_s;
const QString PAN_TIP = u"Pan: drag to move the view (Option + drag, Control + scroll)"_s;
#else
const QString ORBIT_TIP = u"Orbit: drag to turn the view, also over the model; clicks select nothing (Alt + scroll)"_s;
const QString PAN_TIP = u"Pan: drag to move the view (Alt + drag, Ctrl + scroll)"_s;
#endif
const QString AXES_TIP = u"Show axes: drag them to turn the model freely"_s;
const QString CUBE_TIP = u"Show view cube: click a side to look at it"_s;
const QString PERSPECTIVE_TIP = u"Perspective: far things look smaller.\nClick for a flat view (O)"_s;
const QString ORTHOGRAPHIC_TIP = u"Flat view (orthographic): parallel edges stay parallel.\nClick for perspective (O)"_s;
const QString DISPLAY_TIP = u"Shaded with edges: the faces and the edges you can see.\nClick to choose how the model is drawn"_s;

// A window with a block of 100 mm in it and the buttons of the row in their order.
struct Row : Opened {
    QAbstractButton *swap = part<QAbstractButton>(u"E8"_s), *pan = part<QAbstractButton>(u"E9"_s);
    QAbstractButton *orbit = part<QAbstractButton>(u"E10"_s), *projection = part<QAbstractButton>(u"E2"_s);
    QAbstractButton *display = part<QAbstractButton>(u"E3"_s);
    QWidget *cube = part<QWidget>(u"E1"_s), *axes = part<QWidget>(u"E7"_s);
    std::array<QAbstractButton *, 5> buttons{swap, pan, orbit, projection, display};

    explicit Row(QSize size = {1280, 800}) : Opened(R"("width":100,"depth":100,"distance":100)", size) {
        look(StandardView::front, {50, 50, 50}, 300);
    }
    template <typename Part> Part *part(const QString &name) const { return window.findChild<Part *>(u"SCR-SHELL-06."_s + name); }
    bool found() const { return swap && pan && orbit && projection && display && cube && axes; }
    QRect placeOf(const QWidget *widget) const { return {widget->mapTo(&view, QPoint()), widget->size()}; }
    QRect row() const {
        QRect all;
        for (const auto *button : buttons)
            all |= placeOf(button);
        return all;
    }
    QPointF middle(const QWidget *button) const { return QRectF(placeOf(button)).center(); }
    // What the member sees, the buttons included.
    QImage seenNow() { return view.grab().toImage().convertToFormat(QImage::Format_RGB32); }
    void closeUp() { look(StandardView::front, {50, 50, 50}, 20); } // nothing but the block is behind the row
    void rest(const QPointF &at) {
        move(at);
        QHelpEvent event(QEvent::ToolTip, at.toPoint(), view.mapToGlobal(at.toPoint()));
        QApplication::sendEvent(&view, &event);
    }
    void openSketch() {
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
        window.frame().sketchMode().open(u"sketch-1"_s);
    }
};

QString tip() { return QToolTip::isVisible() ? QToolTip::text() : QString(); }

const QWidget *tipWindow() {
    for (const auto *widget : QApplication::topLevelWidgets())
        if (widget->inherits("QTipLabel") && widget->isVisible())
            return widget;
    return nullptr;
}

// The pixels of a button in a picture of the view.
QImage cut(const QImage &picture, const QRect &place, const QWidget &view) {
    const double ratio = double(picture.width()) / view.width();
    return picture.copy(QRect((QPointF(place.topLeft()) * ratio).toPoint(), (QSizeF(place.size()) * ratio).toSize()));
}

// How many pixels of the border of a picture, 2 wide, differ from another picture.
int changedBorder(const QImage &a, const QImage &b) {
    int changed = 0;
    for (int y = 0; y < a.height(); ++y)
        for (int x = 0; x < a.width(); ++x)
            if (std::min({x, y, a.width() - 1 - x, a.height() - 1 - y}) < 2 && difference(a.pixel(x, y), b.pixel(x, y)) > 8)
                ++changed;
    return changed;
}

int changedPixels(const QImage &a, const QImage &b) {
    int changed = 0;
    for (int y = 0; y < a.height(); ++y)
        for (int x = 0; x < a.width(); ++x)
            changed += difference(a.pixel(x, y), b.pixel(x, y)) > 40;
    return changed;
}

} // namespace

class ViewportRowTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() {
        setInterfaceScale(100);
        useTheme(Theme::Light);
    }
    void cleanup() { QToolTip::hideText(); }
    void cleanupTestCase() { setInterfaceScale(100); }

    void oneRowUnderTheWidget();
    void framesOnlyWhenNeeded();
    void picturesOfWhatTheyStandFor();
    void seenOverTheModel_data();
    void seenOverTheModel();
    void thePointerWorksThroughTheView();
    void toolTipsUnderThePointer();
    void toolTipsByKeyboard();
    void toolTipsGoAway();
    void toolTipsKeepOffTheRow();
    void noKeyThatDoesSomethingElse();
    void namesAndTabOrder();
};

VIEWPORT_INIT_TEST_CASE(ViewportRowTest)

// TC-1: C1 to C3
void ViewportRowTest::oneRowUnderTheWidget() {
    Row on;
    QVERIFY(on.found());
    for (const int percent : {100, 125, 150, 175, 200, 100}) {
        setInterfaceScale(percent);
        for (const bool withAxes : {false, true}) {
            if (on.axes->isVisible() != withAxes)
                on.swap->click();
            for (const QSize size : {QSize(1280, 800), QSize(800, 480), QSize(300, 200)}) {
                on.window.resize(size); // not smaller than the window allows
                QCoreApplication::sendPostedEvents();
                QTest::qWait(1);
                const auto about = u"%1 %, axes %2, view %3 x %4"_s.arg(percent).arg(withAxes).arg(on.view.width()).arg(on.view.height()).toUtf8();
                const auto widget = on.placeOf(withAxes ? on.axes : on.cube), row = on.row();
                QVERIFY2(on.view.rect().contains(row) && on.view.rect().contains(widget), about);
                const int gap = row.top() - widget.bottom() - 1;
                QVERIFY2(gap >= 0 && gap <= 4, about);
                QVERIFY2(std::abs(QRectF(row).center().x() - QRectF(widget).center().x()) <= 1, about);
                for (std::size_t i = 0; i < on.buttons.size(); ++i) {
                    const auto place = on.placeOf(on.buttons[i]);
                    QVERIFY2(on.buttons[i]->isVisible() && on.buttons[i]->text().isEmpty(), about);
                    QCOMPARE(place.size(), QSize(24, 24) * percent / 100);
                    QCOMPARE(place.top(), row.top());
                    if (i == 0)
                        continue;
                    const int between = place.left() - on.placeOf(on.buttons[i - 1]).right() - 1;
                    QVERIFY2(between >= 0 && between <= 4, about);
                }
            }
        }
    }
}

// TC-1: C4
void ViewportRowTest::framesOnlyWhenNeeded() {
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        useTheme(theme);
        Row on;
        QVERIFY(on.found());
        QVERIFY(QTest::qWaitForWindowActive(&on.window));
        on.view.setFocus();
        on.look(StandardView::front, {50, 50, 50}, 3000); // nothing behind the row, which would light up under the pointer
        on.move({20, 20});
        const auto about = u"theme %1"_s.arg(int(theme)).toUtf8();
        const auto pan = [&] { return cut(on.seenNow(), on.placeOf(on.pan), on.view); };
        const auto usual = pan();
        on.pan->hide();
        const auto bare = pan();
        on.pan->show();
        QCOMPARE(changedBorder(usual, bare), 0);
        QVERIFY2(changedPixels(usual, bare) > 20, about); // the hand
        const int border = 2 * 2 * (bare.width() + bare.height()) - 16;

        on.move(on.middle(on.pan));
        const auto hovered = pan();
        QVERIFY2(changedBorder(hovered, bare) > border / 2, about);
        on.move(on.middle(on.orbit));
        QCOMPARE(pan(), usual); // only the one that is pointed at
        on.move({20, 20});
        QCOMPARE(pan(), usual);

        on.pan->setFocus(Qt::TabFocusReason);
        const auto focused = pan();
        QVERIFY2(changedBorder(focused, bare) > border / 2, about);
        QVERIFY2(changedPixels(focused, hovered) > 0, about);
        on.view.setFocus();
        QCOMPARE(pan(), usual);

        on.pan->click();
        const auto checked = pan();
        QVERIFY2(changedBorder(checked, bare) > border / 2, about);
        const QPoint corner(checked.width() / 8, checked.height() / 8);
        QVERIFY2(contrast(checked.pixelColor(corner), hovered.pixelColor(corner)) >= 1.8, about);
        double best = 0;
        for (int y = 4; y < checked.height() - 4; ++y)
            for (int x = 4; x < checked.width() - 4; ++x)
                best = std::max(best, contrast(checked.pixelColor(x, y), checked.pixelColor(corner)));
        QVERIFY2(best >= 4.5, about);
        on.pan->click();
        QCOMPARE(pan(), usual);
    }
}

// TC-1: C5
void ViewportRowTest::picturesOfWhatTheyStandFor() {
    Row on;
    QVERIFY(on.found());
    const auto looks = [&](QWidget *button) { return cut(on.seenNow(), on.placeOf(button), on.view); };
    on.look(StandardView::front, {50, 50, 50}, 3000); // the block is small in the middle, and nothing is behind the row
    const auto perspective = looks(on.projection), axes = looks(on.swap);
    on.projection->click();
    const auto orthographic = looks(on.projection);
    QVERIFY2(changedPixels(perspective, orthographic) > 30, qPrintable(QString::number(changedPixels(perspective, orthographic))));
    on.swap->click();
    QVERIFY(changedPixels(axes, looks(on.swap)) > 30);
    const auto isColoured = [](const QImage &image) { // the axes are red, green and blue, and a cube is grey
        int coloured = 0;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                coloured += image.pixelColor(x, y).hsvSaturationF() > 0.5F;
        return coloured > 20;
    };
    QVERIFY(isColoured(axes) && !isColoured(looks(on.swap)));
    on.swap->click();
    on.projection->click();
    QCOMPARE(looks(on.projection), perspective);
    QCOMPARE(looks(on.swap), axes);
    std::vector<QImage> displays; // a picture for every way to draw the model (SCR-SHELL-06 E3)
    for (const auto display : {render::Display::shaded, render::Display::shaded_edges, render::Display::wireframe, render::Display::xray}) {
        on.view.corner().row().showDisplay(display);
        displays.push_back(looks(on.display));
        for (std::size_t i = 0; i + 1 < displays.size(); ++i)
            QVERIFY2(changedPixels(displays[i], displays.back()) > 15, qPrintable(u"%1 and %2: %3"_s.arg(i).arg(displays.size() - 1).arg(changedPixels(displays[i], displays.back()))));
    }
}

void ViewportRowTest::seenOverTheModel_data() {
    QTest::addColumn<int>("theme");
    QTest::addColumn<QString>("behind");
    const std::pair<const char *, Theme> themes[] = {{"light", Theme::Light}, {"dark", Theme::Dark}, {"high contrast", Theme::HighContrast}};
    for (const auto &[name, theme] : themes)
        for (const auto &behind : {u"face"_s, u"selected face"_s, u"edges"_s, u"selected edges"_s})
            QTest::addRow("%s, %s", name, qPrintable(behind)) << int(theme) << behind;
}

// C9: all along its outline a picture is beside something that it stands out from, whatever part of the model is behind it.
void ViewportRowTest::seenOverTheModel() {
    QFETCH(int, theme);
    QFETCH(QString, behind);
    useTheme(Theme(theme));
    Row on;
    QVERIFY(on.found());
    const auto background = viewColours(on.view.palette()).background;
    if (behind.startsWith(u"selected"_s))
        on.window.selection().set({{"extrude-1", Kind::body, 0}});
    for (const bool withAxes : {false, true}) {
        if (on.axes->isVisible() != withAxes)
            on.swap->click();
        on.closeUp();
        if (behind.endsWith(u"edges"_s)) { // an upright edge behind each button in turn, by moving the block
            on.look(StandardView::front, {50, 50, 50}, 300, false);
        }
        for (auto *button : on.buttons) {
            if (behind.endsWith(u"edges"_s)) {
                auto camera = on.view.camera();
                const double along = (on.middle(button).x() - on.seen({100, 0, 50}).x()) * camera.height / on.view.height();
                camera.centre = camera.centre - camera.right() * along;
                on.view.setCamera(camera);
                QVERIFY(std::abs(on.seen({100, 0, 50}).x() - on.middle(button).x()) < 1);
            }
            on.move({20, 20});
            const auto with = cut(on.seenNow(), on.placeOf(button), on.view);
            button->hide();
            const auto without = cut(on.seenNow(), on.placeOf(button), on.view);
            button->show();
            QCoreApplication::sendPostedEvents();
            // The lines of the picture: what the button changed into a colour that stands out from the background of the view.
            const auto isInk = [&](int x, int y) {
                return with.valid(x, y) && contrast(with.pixelColor(x, y), background) >= 3 && with.pixel(x, y) != without.pixel(x, y);
            };
            const int reach = int(std::ceil(2.0 * with.width() / 24));
            int outline = 0, seen = 0;
            for (int y = 0; y < with.height(); ++y)
                for (int x = 0; x < with.width(); ++x) {
                    if (!isInk(x, y) || (isInk(x - 1, y) && isInk(x + 1, y) && isInk(x, y - 1) && isInk(x, y + 1)))
                        continue;
                    ++outline;
                    double best = 0;
                    for (int v = std::max(0, y - reach); v <= std::min(with.height() - 1, y + reach); ++v)
                        for (int u = std::max(0, x - reach); u <= std::min(with.width() - 1, x + reach); ++u)
                            best = std::max(best, contrast(with.pixelColor(x, y), with.pixelColor(u, v)));
                    seen += best >= 3;
                }
            const auto about = u"%1, axes %2: %3 of %4 pixels"_s.arg(button->accessibleName()).arg(withAxes).arg(seen).arg(outline);
            QVERIFY2(outline > 20 && seen >= 0.97 * outline, qPrintable(about));
        }
    }
}

// The buttons have no window of their own over a view that is drawn into its window, so the view passes the pointer on to them.
void ViewportRowTest::thePointerWorksThroughTheView() {
    Row on;
    QVERIFY(on.found());
    on.closeUp();
    on.click({300, 300});
    const auto selected = on.selected();
    QCOMPARE(selected.size(), 1U);
    const auto isSelected = [&] { return on.selected() == selected; };
    on.view.setFocus();

    on.click(on.middle(on.pan));
    QVERIFY(on.pan->isChecked() && isSelected());
    QCOMPARE(on.view.cursor().shape(), Qt::ArrowCursor); // a press there does not pan
    on.click(on.middle(on.orbit));
    QVERIFY(on.orbit->isChecked() && !on.pan->isChecked());
    on.doubleClick(on.middle(on.orbit)); // two clicks
    QVERIFY(on.orbit->isChecked() && isSelected());
    on.click(on.middle(on.orbit));
    QVERIFY(!on.orbit->isChecked());
    QVERIFY(!on.view.hovered());
    const bool perspective = on.view.camera().perspective;
    on.click(on.middle(on.projection));
    QVERIFY(on.view.camera().perspective != perspective && isSelected());
    on.click(on.middle(on.swap));
    QVERIFY(on.axes->isVisible() && isSelected());

    // A press that is let go elsewhere does nothing, and neither does one beside the buttons of the row.
    const auto before = on.view.camera();
    on.drag(Qt::LeftButton, on.middle(on.pan), {300, 300});
    QVERIFY(!on.pan->isChecked() && !on.pan->isDown() && isSelected());
    on.drag(Qt::LeftButton, on.middle(on.pan), on.middle(on.orbit));
    QVERIFY(!on.pan->isChecked() && !on.orbit->isChecked());
    const auto pan = on.placeOf(on.pan), orbit = on.placeOf(on.orbit);
    on.click({(pan.right() + 1 + orbit.left()) / 2.0, double(pan.center().y())});
    QVERIFY(isSelected() && !on.pan->isChecked() && !on.orbit->isChecked());
    QCOMPARE(on.view.camera().azimuth, before.azimuth);
    QVERIFY(length(on.view.camera().centre - before.centre) < 1e-9);
    QVERIFY(on.view.isOnCorner(on.middle(on.projection)));

    on.mouse(QEvent::MouseButtonPress, on.middle(on.pan), Qt::LeftButton, Qt::LeftButton); // Esc takes a press back, as it does in the view
    on.view.cancelDrag();
    on.mouse(QEvent::MouseButtonRelease, on.middle(on.pan), Qt::LeftButton, Qt::NoButton);
    QVERIFY(!on.pan->isChecked() && !on.pan->isDown());
}

// TC-2: C6
void ViewportRowTest::toolTipsUnderThePointer() {
    Row on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.rest(on.middle(on.swap));
    QCOMPARE(tip(), AXES_TIP);
    on.rest(on.middle(on.pan));
    QCOMPARE(tip(), PAN_TIP);
    on.rest(on.middle(on.orbit));
    QCOMPARE(tip(), ORBIT_TIP);
    on.rest(on.middle(on.projection));
    QCOMPARE(tip(), PERSPECTIVE_TIP);
    on.projection->click();
    on.rest(on.middle(on.projection));
    QCOMPARE(tip(), ORTHOGRAPHIC_TIP);
    on.swap->click();
    on.rest(on.middle(on.swap));
    QCOMPARE(tip(), CUBE_TIP);
    on.rest({300, 300});
    QTRY_VERIFY(tip().isEmpty());

    // Without a test that says so: Qt tells the view when the pointer has rested.
    QTest::mouseMove(&on.view, on.middle(on.pan).toPoint() + QPoint(1, 0));
    QTRY_COMPARE_WITH_TIMEOUT(tip(), PAN_TIP, 5000);
}

// TC-2: C6, without a pointer
void ViewportRowTest::toolTipsByKeyboard() {
    Row on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.view.setFocus();
    const std::pair<QAbstractButton *, QString> expected[] = {{on.swap, AXES_TIP}, {on.pan, PAN_TIP}, {on.orbit, ORBIT_TIP}, {on.projection, PERSPECTIVE_TIP}, {on.display, DISPLAY_TIP}};
    for (const auto &[button, text] : expected) {
        QTest::keyClick(on.window.focusWidget(), Qt::Key_Tab);
        QCOMPARE(on.window.focusWidget(), button);
        QTRY_COMPARE(tip(), text);
        const auto *shown = tipWindow();
        QVERIFY(shown);
        QVERIFY(!shown->geometry().intersects(QRect(on.view.mapToGlobal(on.row().topLeft()), on.row().size())));
    }
    QTest::keyClick(on.window.focusWidget(), Qt::Key_Backtab);
    QTRY_COMPARE(tip(), PERSPECTIVE_TIP);
    on.view.setFocus();
    QTRY_VERIFY(tip().isEmpty());
}

void ViewportRowTest::toolTipsGoAway() {
    Row on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.rest(on.middle(on.swap));
    QCOMPARE(tip(), AXES_TIP);
    on.swap->click(); // also without the mouse, as by a screen reader
    QTRY_VERIFY(tip().isEmpty());
    on.rest(on.middle(on.pan));
    QCOMPARE(tip(), PAN_TIP);
    on.view.corner().show(CornerWidget::Cube); // as the settings do
    QTRY_VERIFY(tip().isEmpty());
    on.rest(on.middle(on.projection));
    QCOMPARE(tip(), PERSPECTIVE_TIP);
    QTest::keyClick(&on.view, Qt::Key_O); // it says the wrong thing now
    QTRY_VERIFY(tip().isEmpty());
    on.rest(on.middle(on.orbit));
    QCOMPARE(tip(), ORBIT_TIP);
    on.view.corner().hide(); // as without graphics
    QTRY_VERIFY(tip().isEmpty());
}

void ViewportRowTest::toolTipsKeepOffTheRow() {
    Row on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    const auto screen = on.window.screen()->geometry();
    const auto row = [&] { return QRect(on.view.mapToGlobal(on.row().topLeft()), on.row().size()); };
    const auto place = on.window.pos();
    const int heights[] = {screen.top() + screen.height() / 2, screen.bottom() - 60, screen.bottom() - 45, screen.bottom() - 30};
    for (const int bottom : heights) { // the row near the bottom of the screen
        on.window.move(place.x() - std::max(0, row().right() - screen.right()), on.window.y() + bottom - row().bottom());
        QCoreApplication::sendPostedEvents();
        for (const auto *button : on.buttons) {
            on.rest(on.middle(button));
            const auto *shown = tipWindow();
            QVERIFY(shown);
            const auto about = u"row %1 to %2, tooltip %3 to %4, screen to %5"_s.arg(row().top()).arg(row().bottom())
                                   .arg(shown->geometry().top()).arg(shown->geometry().bottom()).arg(screen.bottom());
            QVERIFY2(!shown->geometry().intersects(row()), qPrintable(about));
            QVERIFY2(screen.contains(shown->frameGeometry()), qPrintable(about)); // also the long ones, whose lines are broken
            QToolTip::hideText();
            QTRY_VERIFY(!tipWindow());
        }
    }
}

// TC-2: C7
void ViewportRowTest::noKeyThatDoesSomethingElse() {
    Row on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.openSketch();
    QVERIFY(on.window.frame().sketchMode().sketch());
    auto camera = on.view.camera();
    for (const bool perspective : {true, false}) {
        camera.perspective = perspective;
        on.view.setCamera(camera);
        on.rest(on.middle(on.projection));
        QCOMPARE(tip(), perspective ? u"Perspective: far things look smaller.\nClick for a flat view"_s : u"Flat view (orthographic): parallel edges stay parallel.\nClick for perspective"_s);
    }
    on.rest(on.middle(on.pan));
    QCOMPARE(tip(), PAN_TIP); // which goes on working
    on.window.frame().sketchMode().finish();
    QVERIFY(!on.window.frame().sketchMode().sketch());
    camera.perspective = true;
    on.view.setCamera(camera);
    on.rest(on.middle(on.projection));
    QCOMPARE(tip(), PERSPECTIVE_TIP);
}

// TC-2: C8
void ViewportRowTest::namesAndTabOrder() {
    Row on;
    QVERIFY(on.found());
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    const auto name = [](QAbstractButton *button) { return QAccessible::queryAccessibleInterface(button)->text(QAccessible::Name); };
    const auto names = [&] { return QStringList{name(on.swap), name(on.pan), name(on.orbit), name(on.projection), name(on.display)}; };
    QCOMPARE(names(), (QStringList{u"Show axes"_s, u"Pan"_s, u"Orbit"_s, u"Perspective"_s, u"Shaded with edges"_s}));
    on.swap->click();
    on.projection->click();
    QCOMPARE(names(), (QStringList{u"Show view cube"_s, u"Pan"_s, u"Orbit"_s, u"Orthographic"_s, u"Shaded with edges"_s}));
    on.view.setFocus();
    QList<QWidget *> order;
    for (int i = 0; i < 11; ++i) {
        QTest::keyClick(on.window.focusWidget(), Qt::Key_Tab);
        order << on.window.focusWidget();
    }
    QVERIFY(order[5]->objectName().startsWith(u"axisBall"_s)); // the balls of the widget come first
    QCOMPARE(order.mid(6), (QList<QWidget *>{on.swap, on.pan, on.orbit, on.projection, on.display}));
}

QTEST_MAIN(ViewportRowTest)
#include "viewport_row_test.moc"
