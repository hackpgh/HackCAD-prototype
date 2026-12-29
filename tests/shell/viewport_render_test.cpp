// The 3D view without a display, what it draws: the picture, resizing, a lost device, hover and selection colours (R-VIEW-001).
#include "../core/timing.h"
#include "viewport_fixture.h"
#include "left_behind.h"
#include "theme.h"
#include "view_cube.h"

#include <QAction>
#include <QClipboard>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTemporaryDir>

class ViewportRenderTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }

    void drawsABox();
    void paintsThePicture();
    void drawsChangesInTime();
    void followsTheSize();
    void linesAreAsSharpAsTheScreen();
    void startsAgainWhenTheDeviceIsLost();
    void saysWhenThereAreNoGraphics();

    void showsHoverAndSelection();
    void coloursCanBeToldApart();
    void manyTriangles();
};

VIEWPORT_INIT_TEST_CASE(ViewportRenderTest)

// R-VIEW-001 TC-1, the part without a window; viewport_window_test has the rest.
void ViewportRenderTest::drawsABox() {
    Opened opened;
    auto &view = opened.view;
    QCOMPARE(view.scene().bodies().size(), 1);
    const auto image = view.offScreen();
    QCOMPARE(image.size(), QSize(int(view.pixelSize().width), int(view.pixelSize().height)));
    const auto colours = viewColours(view.palette());
    const auto main = mainColours(image, 0.01);
    QCOMPARE(main.size(), 4); // the ground and three faces
    QCOMPARE(QColor(main[0].second), colours.background);
    for (std::size_t i = 1; i < 4; ++i)
        for (std::size_t k = 0; k < i; ++k)
            QVERIFY2(difference(main[i].second, main[k].second) >= 10, qPrintable(QColor(main[i].second).name()));

    // Nine of the twelve edges can be seen: all but the three at the corner farthest from the eye.
    int seen = 0;
    const auto &body = *view.scene().find("extrude-1");
    QCOMPARE(body.edges.size(), 13); // and number 0
    for (const auto &segment : body.segments) {
        const Vec3 from{segment.from[0], segment.from[1], segment.from[2]}, to{segment.to[0], segment.to[1], segment.to[2]};
        bool all = true;
        for (const double part : {0.2, 0.4, 0.6, 0.8})
            all = all && hasColour(image, opened.seen(from + (to - from) * part) * view.devicePixelRatio(), colours.edge, 1, 60);
        seen += all;
    }
    QCOMPARE(seen, 9);
    QVERIFY(view.renderer().mistakes().empty());
}

// R-VIEW-001 TC-4
void ViewportRenderTest::paintsThePicture() {
    Opened opened;
    auto &view = opened.view;
    QVERIFY(!view.drawsIntoWindow());
    const auto shown = view.grab().toImage().convertToFormat(QImage::Format_RGB32);
    const auto picture = view.offScreen().convertToFormat(QImage::Format_RGB32);
    QCOMPARE(shown.size(), picture.size());
    const QRect left(0, 0, shown.width() * 3 / 4, shown.height()); // the cube and the button are to the right
    QCOMPARE(shown.copy(left), picture.copy(left));
}

// R-VIEW-001 TC-2, first part
void ViewportRenderTest::drawsChangesInTime() {
    Opened opened;
    opened.settings.setShowsPictures(false); // the view as high as before the pictures of the toolbar (#38)
    auto &view = opened.view;
    QVERIFY(QTest::qWaitForWindowExposed(&opened.window));
    QSignalSpy drawn(&view, &Viewport::drawn);
    const auto before = shape(view.offScreen(), viewColours(view.palette()).background);
    opened.look(StandardView::front, {20, 10, 10}, 100);
    QTest::qWait(50);
    const double low = opened.seen({0, 0, 10}).y(), high = opened.seen({0, 0, 20}).y();
    double distance = 20;
    const double took = timing::best_within(100, [&] {
        drawn.clear();
        QElapsedTimer timer;
        timer.start();
        if (!runCommand(opened.project, "edit_extrude", R"({"feature":"extrude-1","distance":)" + QByteArray::number(distance += 0.001) + '}'))
            return 1e9;
        while (drawn.isEmpty() && timer.elapsed() < 5000)
            QCoreApplication::processEvents();
        return double(timer.elapsed());
    });
    qInfo() << "The new shape was drawn" << took << "ms after the command";
    QVERIFY2(took <= 100, qPrintable(QString::number(took)));
    const auto now = shape(view.offScreen(), viewColours(view.palette()).background);
    QVERIFY(before != now);
    QVERIFY(low - high > 50);
    QVERIFY(std::abs(now.top() - high) <= 2);
}

// R-VIEW-001 TC-2, second part. With the registration shell.viewport_render_test_at_200_percent also the third.
void ViewportRenderTest::followsTheSize() {
    Opened opened("");
    auto &view = opened.view;
    const auto disc = meshes::block(-20, -20, 0, 40, 40, 10, 20, 32); // rounded until it is a cylinder
    const auto mesh = disc.view();
    view.setBody(QStringLiteral("disc"), &mesh);
    for (const QSize size : {QSize(1280, 800), QSize(1920, 1080), QSize(800, 900)}) {
        opened.window.resize(size);
        QCoreApplication::processEvents();
        QCOMPARE(opened.window.size(), size);
        opened.look(StandardView::top, {}, 60, false);
        const auto image = view.capture();
        QCOMPARE(image.size(), QSize(int(std::lround(view.width() * view.devicePixelRatio())), int(std::lround(view.height() * view.devicePixelRatio()))));
        const auto round = shape(image, viewColours(view.palette()).background);
        QVERIFY(round.height() > image.height() / 2);
        QVERIFY2(std::abs(round.width() - round.height()) <= 1, qPrintable(QStringLiteral("%1 x %2").arg(round.width()).arg(round.height())));
    }
}

void ViewportRenderTest::linesAreAsSharpAsTheScreen() {
    Opened opened;
    auto &view = opened.view;
    opened.look(StandardView::front, {20, 0, 5}, 40, false);
    const auto image = view.offScreen();
    const double scale = view.devicePixelRatio();
    const auto edge = opened.seen({0, 0, 5}) * scale;
    int dark = 0;
    for (int x = int(edge.x()) - 10; x <= int(edge.x()) + 10; ++x)
        dark += QColor(image.pixel(x, int(edge.y()))).lightness() < 130;
    QVERIFY2(dark >= scale && dark <= 2 * scale, qPrintable(QString::number(dark))); // a line of 1.3 units
}

// R-VIEW-001 TC-3, first run
void ViewportRenderTest::startsAgainWhenTheDeviceIsLost() {
    Opened opened;
    auto &view = opened.view;
    QVERIFY(QTest::qWaitForWindowExposed(&opened.window));
    opened.look(StandardView::right, {20, 10, 5}, 70);
    const auto camera = view.camera();
    const auto before = view.offScreen();
    QVERIFY(opened.project.saveState().unsaved);
    const auto step = opened.project.undoStep()->name;

    QSignalSpy drawn(&view, &Viewport::drawn);
    QElapsedTimer timer;
    timer.start();
    view.renderer().lose_device();
    QTRY_VERIFY_WITH_TIMEOUT(drawn.count() > 0, 2000); // nobody has to move the pointer for that
    qInfo() << "Drawn again after" << timer.elapsed() << "ms";
    QCOMPARE(view.renderer().starts(), 2);
    QCOMPARE(view.camera(), camera);
    QCOMPARE(view.offScreen(), before);
    QCOMPARE(opened.project.undoStep()->name, step);
    QVERIFY(opened.project.saveState().unsaved);
}

// R-VIEW-001 TC-3, second run. The shortcut for saving comes with the start screen; what it will call works here.
void ViewportRenderTest::saysWhenThereAreNoGraphics() {
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("No 3D view")));
    Project project;
    Selection selection;
    QVERIFY(runCommand(project, "create_part", R"({"name":"Block"})"));
    Viewport view(project, selection, nullptr, Viewport::Without::Graphics);
    view.resize(800, 600);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    const auto *title = view.findChild<QLabel *>(QStringLiteral("graphicsTitle"));
    const auto *reason = view.findChild<QLabel *>(QStringLiteral("graphicsReason"));
    QVERIFY(title && title->isVisible());
    QCOMPARE(title->text(), QStringLiteral("HackCAD can't use this computer's graphics"));
    QVERIFY(reason->text().startsWith(QStringLiteral("No graphics device")));
    auto *copy = view.findChild<QPushButton *>(QStringLiteral("graphicsCopy"));
    QCOMPARE(copy->text(), QStringLiteral("Copy details"));
    copy->click();
    QVERIFY(QGuiApplication::clipboard()->text().startsWith(reason->text()));
    QVERIFY(!view.findChild<QAbstractButton *>(QStringLiteral("SCR-SHELL-06.E2"))->isVisible());

    QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"));
    QTest::mouseMove(&view, {400, 300});
    QTest::keyClick(&view, Qt::Key_Escape);
    QTemporaryDir folder;
    QVERIFY(project.save(folder.filePath(QStringLiteral("saved.hackcad"))));
    QVERIFY(!project.saveState().unsaved);
    project.undo();
    QVERIFY(view.grab().toImage().size() == view.size() * view.devicePixelRatio());
}


// SCR-SHELL-06.I5, UXR-SHELL-002.C2: colour and outline both change.
void ViewportRenderTest::showsHoverAndSelection() {
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        useTheme(theme);
        Opened opened(R"("width":40,"depth":40,"distance":40)");
        opened.settings.setShowsPictures(false); // the view as high as before the pictures of the toolbar (#38)
        QApplication::processEvents();
        auto &view = opened.view;
        opened.look(StandardView::front, {20, 0, 20}, 80, false);
        const auto colours = viewColours(view.palette());
        const auto middle = opened.seen({20, 0, 20}), side = opened.seen({0, 0, 20});
        const auto width = [&](const QImage &image, const QColor &colour) {
            int found = 0;
            for (int x = int(side.x()) - 8; x <= int(side.x()) + 8; ++x)
                found += difference(image.pixel(x, int(side.y())), colour.rgb()) < 40;
            return found;
        };
        const auto plain = view.offScreen();
        opened.move(middle);
        QCOMPARE(view.hovered(), (Item{"extrude-1", Kind::face, view.hovered()->number}));
        const auto lit = view.offScreen();
        opened.click(middle);
        const auto selected = view.offScreen();
        const auto face = [&](const QImage &image) { return QColor(image.pixel(middle.toPoint())); };
        QVERIFY(difference(face(plain).rgb(), face(lit).rgb()) > 12);
        QVERIFY(difference(face(lit).rgb(), face(selected).rgb()) > 30);
        QVERIFY(width(lit, colours.hoverEdge) >= 1);
        QVERIFY(width(selected, colours.accent) > width(lit, colours.hoverEdge));

        opened.click(side);
        QCOMPARE(opened.selected().front().kind, Kind::edge);
        QVERIFY(hasColour(view.offScreen(), side, colours.accent));
        const auto corner = opened.seen({0, 0, 40});
        opened.click(corner);
        QCOMPARE(opened.selected().front().kind, Kind::vertex);
        QVERIFY(hasColour(view.offScreen(), corner, colours.accent));
    }
}

// UXR-SHELL-002.C3 and V1; R-APP-026 TC-2
void ViewportRenderTest::coloursCanBeToldApart() {
    QList<QRgb> grounds;
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        const auto colours = viewColours(themePalette(theme));
        QVERIFY(!grounds.contains(colours.background.rgb()));
        grounds << colours.background.rgb();
        const auto check = [&](const char *what, const QColor &a, const QColor &b, double least) {
            QVERIFY2(contrast(a, b) >= least, qPrintable(QStringLiteral("%1 in theme %2: %3").arg(QLatin1String(what)).arg(int(theme)).arg(contrast(a, b))));
        };
        check("edge on the ground", colours.edge, colours.background, 3);
        check("edge on a face", colours.edge, colours.face, 3);
        check("lit outline", colours.hoverEdge, colours.background, 3);
        check("selected outline", colours.accent, colours.background, 3);
        check("letters of the cube", colours.cubeText, colours.cube, 4.5);
        check("letters of the cube's front", colours.cubeText, colours.cubeCurrent, 4.5);
        check("edge of the cube", colours.cubeEdge, colours.background, 3);
        for (const auto &axis : colours.axes) {
            check("letter of an axis", colours.axisLetter, axis.strong, 4.5);
            check("axis", axis.strong, colours.background, 3);
        }
        check("lit and selected outline", colours.hoverEdge, colours.accent, 1.2);
    }
}

// Times for R-APP-024 and A-REND-1.K2; the limits are far above them, because these computers are shared and may have no GPU.
void ViewportRenderTest::manyTriangles() {
    Opened opened("", {1920, 1080});
    auto &view = opened.view;
    const auto ball = meshes::ball(50, 354);
    const auto mesh = ball.view();
    QElapsedTimer timer;
    timer.start();
    view.setBody(QStringLiteral("ball"), &mesh);
    QVERIFY(!view.offScreen().isNull());
    const auto first = timer.elapsed();
    constexpr int PICTURES = 20;
    timer.restart();
    for (int i = 0; i < PICTURES; ++i) {
        auto camera = view.camera();
        camera.orbit({}, 5, 1);
        view.setCamera(camera);
        QVERIFY(!view.offScreen().isNull());
    }
    qInfo() << mesh.triangle_count << "triangles at 1920 x 1080: first picture after" << first << "ms, the next every"
            << double(timer.elapsed()) / PICTURES << "ms, fetching it included";
    QVERIFY(view.renderer().mistakes().empty());
}

QTEST_MAIN(ViewportRenderTest)
#include "viewport_render_test.moc"
