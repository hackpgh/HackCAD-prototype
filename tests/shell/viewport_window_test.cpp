// The 3D view in a real window of Windows, macOS or Linux (R-VIEW-001). Opens windows for a moment, so it needs a display; without
// one it is skipped.
#include "graphics.h"
#include "left_behind.h"
#include "native_window.h"
#include "start_window.h"
#include "theme.h"
#include "viewport.h"

#include "../core/timing.h"
#include "../render/meshes.h"

#include <QAbstractButton>
#include <QApplication>
#include <QToolButton>
#include <QWindow>
#include <QtTest>

#include <cstdio>
#include <optional>

class ViewportWindowTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void drawsIntoTheWindow();
    void followsTheWindow();
    void panelsLieOverTheView();
    void startsAgain();
    void drawsFast();
};

namespace {

// Beside whatever the person at this computer is doing, not in front of it.
void show(StartWindow &window, const QSize &size) {
    window.setAttribute(Qt::WA_ShowWithoutActivating);
    window.resize(size);
    window.show();
}

// The part of the pixels that differ visibly; 1 when the sizes do.
double difference(const QImage &a, const QImage &b) {
    if (a.size() != b.size() || a.isNull())
        return 1;
    int found = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x) {
            const auto p = a.pixel(x, y), q = b.pixel(x, y);
            found += std::abs(qRed(p) - qRed(q)) > 2 || std::abs(qGreen(p) - qGreen(q)) > 2 || std::abs(qBlue(p) - qBlue(q)) > 2;
        }
    }
    return double(found) / (a.width() * a.height());
}

void addBlock(Project &project) {
    QVERIFY(runCommand(project, "create_part", R"({"name":"Block"})"));
    QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"));
}

} // namespace

void ViewportWindowTest::initTestCase() {
    useTheme(Theme::Light);
    auto missing = missingGraphics();
    if (missing.isEmpty() && !hasNativeWindows())
        missing = QStringLiteral("Qt uses \"%1\", which gives no window to draw into").arg(QGuiApplication::platformName());
    if (missing.isEmpty())
        return;
    if (graphicsRequired())
        QFAIL(qPrintable(missing));
    QSKIP(qPrintable(missing));
}

// R-VIEW-001 TC-1
void ViewportWindowTest::drawsIntoTheWindow() {
    Project project;
    addBlock(project);
    Settings settings;
    StartWindow window(project, settings);
    auto &view = window.viewport();
    QVERIFY(view.drawsIntoWindow());
    show(window, {1280, 800});
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const auto *device = view.renderer().device();
    QVERIFY(device);
#if defined(Q_OS_MACOS)
    QCOMPARE(device->system, render::System::metal);
#elif defined(Q_OS_WIN)
    QCOMPARE(device->system, render::System::direct3d12);
#else
    QCOMPARE(device->system, render::System::vulkan);
#endif
    qInfo() << "Drawing into a window with" << device->name.c_str() << (device->software ? "(software)" : "");

    const auto in_window = view.capture(), beside = view.offScreen();
    QCOMPARE(in_window.size(), QSize(int(view.pixelSize().width), int(view.pixelSize().height)));
    const double different = difference(in_window, beside);
    QVERIFY2(different <= 0.005, qPrintable(QString::number(different)));
    QCOMPARE(QColor(in_window.pixel(5, 5)), viewColours(view.palette()).background);
    QVERIFY(QColor(in_window.pixel(in_window.rect().center())) != viewColours(view.palette()).background);
    // The corner is in the picture: the cube, and the buttons, whose own window is not seen.
    const auto *cube = view.findChild<QWidget *>(QStringLiteral("SCR-SHELL-02.E8"));
    const auto middle = QPointF(cube->geometry().center()) * view.devicePixelRatio();
    QVERIFY(QColor(in_window.pixel(middle.toPoint())) != viewColours(view.palette()).background);
    const auto cut = [&](const QImage &image, const QWidget *widget) {
        const double scale = view.devicePixelRatio();
        return image.copy(QRectF(QPointF(widget->mapTo(&view, QPoint())) * scale, QSizeF(widget->size()) * scale).toRect());
    };
    auto *swap = view.findChild<QAbstractButton *>(QStringLiteral("SCR-SHELL-06.E8"));
    for (const auto *name : {"SCR-SHELL-06.E2", "SCR-SHELL-06.E8", "SCR-SHELL-06.E9", "SCR-SHELL-06.E10"}) {
        auto *button = view.findChild<QAbstractButton *>(QLatin1StringView(name));
        const auto usual = cut(view.capture(), button);
        auto &row = view.corner().row();
        row.hover(QRectF(button->geometry()).center());
        QVERIFY2(difference(cut(view.capture(), button), usual) > 0, name);
        row.hover(std::nullopt);
        QCOMPARE(cut(view.capture(), button), usual);
    }
    // The axis widget comes into the picture in its place, and the mark of a ball that has the focus too.
    swap->click();
    const auto axes = view.capture();
    QVERIFY(difference(axes, in_window) > 0);
    QVERIFY(difference(axes, view.offScreen()) <= 0.005);
    view.findChild<QWidget *>(QStringLiteral("axisBall0"))->setFocus(Qt::TabFocusReason);
    if (window.isActiveWindow())
        QTRY_VERIFY(difference(cut(view.capture(), cube), cut(axes, cube)) > 0);
    QVERIFY(view.renderer().mistakes().empty());
}

// R-VIEW-001 TC-2 in a window
void ViewportWindowTest::followsTheWindow() {
    Project project;
    addBlock(project);
    Settings settings;
    StartWindow window(project, settings);
    auto &view = window.viewport();
    show(window, {1280, 800});
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    // No larger than the screen lets a window be, with some room for its frame: GitHub's Macs have 1024 x 768.
    const QSize room = window.screen()->availableSize() * 0.85;
    for (const QSize wanted : {QSize(900, 700), QSize(800, 480), QSize(1280, 800)}) {
        const QSize size = wanted.boundedTo(room);
        QVERIFY(size != window.size());
        QSignalSpy drawn(&view, &Viewport::drawn);
        window.resize(size);
        QTRY_VERIFY(drawn.count() > 0);
        QTRY_COMPARE(window.size(), size);
        QCOMPARE(view.width(), view.parentWidget()->width());
        QCOMPARE(window.width() - view.width(), 2 * 38); // between the rails of a window this narrow
        QCOMPARE(view.capture().size(), QSize(int(std::lround(view.width() * view.devicePixelRatio())),
                                              int(std::lround(view.height() * view.devicePixelRatio()))));
    }
    QTest::qWait(50);
    QSignalSpy drawn(&view, &Viewport::drawn);
    double distance = 20;
    const double took = timing::best_within(100, [&] {
        drawn.clear();
        QElapsedTimer timer;
        timer.start();
        if (!runCommand(project, "edit_extrude", R"({"feature":"extrude-1","distance":)" + QByteArray::number(distance += 0.001) + '}'))
            return 1e9;
        while (drawn.isEmpty() && timer.elapsed() < 5000)
            QCoreApplication::processEvents();
        return double(timer.elapsed());
    });
    qInfo() << "The new shape was in the window" << took << "ms after the command";
    QVERIFY2(took <= 100, qPrintable(QString::number(took)));
    QVERIFY(view.renderer().mistakes().empty());
}

// R-TYPE-004 TC-2 in a window: a panel over the view needs a window of its own, or the pictures would cover it.
void ViewportWindowTest::panelsLieOverTheView() {
    Project project;
    addBlock(project);
    Settings settings;
    StartWindow window(project, settings);
    show(window, {900, 600});
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *panel = window.findChild<QWidget *>(QStringLiteral("leftPanel"));
    QVERIFY(!panel->isVisible());
    window.findChild<QToolButton *>(QStringLiteral("treeIcon"))->click();
    QVERIFY(panel->isVisible());
    QVERIFY(panel->internalWinId());
    QVERIFY(panel->windowHandle()->isVisible());
    const auto place = [](const QWidget &widget) { return QRect(widget.mapToGlobal(QPoint()), widget.size()); };
    QVERIFY(place(*panel).intersects(place(window.viewport())));
    QTest::mouseClick(window.findChild<QWidget *>(QStringLiteral("treeIcon")), Qt::LeftButton);
    QVERIFY(!panel->isVisible());
    QVERIFY(window.viewport().renderer().mistakes().empty());
}

// R-VIEW-001 TC-3 in a window
void ViewportWindowTest::startsAgain() {
    Project project;
    addBlock(project);
    Settings settings;
    StartWindow window(project, settings);
    auto &view = window.viewport();
    show(window, {1280, 800});
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const auto before = view.capture();
    const auto camera = view.camera();
    QSignalSpy drawn(&view, &Viewport::drawn);
    view.renderer().lose_device();
    QTRY_VERIFY_WITH_TIMEOUT(drawn.count() > 0, 2000);
    QCOMPARE(view.renderer().starts(), 2);
    QCOMPARE(view.camera(), camera);
    QVERIFY(difference(view.capture(), before) <= 0.005);
    QVERIFY(view.renderer().mistakes().empty());
}

// The rate on this computer with many triangles (A-REND-1.K2), for the documents; a limit would only test the computer.
void ViewportWindowTest::drawsFast() {
    Project project;
    QVERIFY(project.create(QStringLiteral("print3d")));
    Settings settings;
    StartWindow window(project, settings);
    auto &view = window.viewport();
    const auto ball = meshes::ball(50, 354);
    const auto mesh = ball.view();
    view.setBody(QStringLiteral("ball"), &mesh);
    show(window, {1920, 1080});
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    view.capture();
    QSignalSpy drawn(&view, &Viewport::drawn);
    QElapsedTimer timer;
    timer.start();
    connect(&view, &Viewport::drawn, &view, [&view] {
        auto camera = view.camera();
        camera.orbit({}, 1, 0);
        view.setCamera(camera);
    }, Qt::QueuedConnection);
    view.update();
    QTRY_VERIFY_WITH_TIMEOUT(timer.elapsed() > 1000 && drawn.count() > 0, 30000);
    const auto size = view.pixelSize();
    qInfo() << mesh.triangle_count << "triangles at" << size.width << "x" << size.height << "pixels:"
            << double(drawn.count()) * 1000 / double(timer.elapsed()) << "pictures per second in the window";
}

int main(int argc, char *argv[]) {
#ifdef Q_OS_LINUX
    // Without an X server Qt would end the program before any test could say why.
    if (qEnvironmentVariableIsEmpty("DISPLAY") && qEnvironmentVariable("QT_QPA_PLATFORM") == QLatin1String("xcb")) {
        std::puts("SKIP   : ViewportWindowTest::initTestCase() There is no display: DISPLAY is not set");
        return graphicsRequired() ? 1 : 0;
    }
#endif
    QApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings); // as main.cpp does
    QApplication app(argc, argv);
    ViewportWindowTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "viewport_window_test.moc"
