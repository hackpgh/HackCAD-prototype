// How the bodies are drawn: shaded, shaded with edges, wireframe and x-ray, the button and the menus for it, and what a click takes
// when everything is seen through (R-VIEW-007 TC-1 and TC-2, SCR-SHELL-06 E3, I6).
#include "boxes.h"
#include "exported.h"
#include "interface_scale.h"
#include "section_mode.h"
#include "selection.h"
#include "theme.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QScreen>

#include <array>

using namespace Qt::StringLiterals;

namespace {

using render::Display;

const std::array<std::pair<const char *, QString>, 4> MODES{{{"displayShaded", u"Shaded"_s},
                                                             {"displayShadedEdges", u"Shaded with edges"_s},
                                                             {"displayWireframe", u"Wireframe"_s},
                                                             {"displayXray", u"X-ray"_s}}};

// A closed hollow housing of 140 x 100 x 60 with a wall of 5 mm, and a bearing in the middle of it.
struct Housing : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    QAbstractButton &button = view.corner().row().display();

    Housing() : Opened("") {
        if (!addBox(project, "Housing", {0, 0, 0}, {140, 100, 60}) ||
            !runCommand(project, "add_shell", R"({"part":"part-1","body":"extrude-1","faces":[],"wall":5})") ||
            !addBox(project, "Bearing", {50, 35, 20}, {40, 30, 20}))
            qFatal("no housing: %s", qPrintable(project.problem()));
        settleLayout();
        look(StandardView::isometric, {70, 50, 30}, 260);
        settleLayout();
    }
    /** Near enough for the middle of the bearing's top to be away from its edges in a view of any size: points and edges are taken first. */
    void close() {
        look(StandardView::isometric, {70, 50, 40}, 120);
        settleLayout();
    }
    QPointF centre() const { return QPointF(view.width(), view.height()) / 2; }
    QAction &mode(int number) { return *window.findChild<QAction *>(QLatin1StringView(MODES.at(std::size_t(number)).first)); }
};

// The part of the pixels that are not background.
double filled(const QImage &image, const QColor &background) {
    qint64 count = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            count += difference(image.pixel(x, y), background.rgb()) > 6;
    return double(count) / double(image.width()) / image.height();
}

// How many pixels of a rectangle are different in two pictures.
int changed(const QImage &a, const QImage &b, const QRect &where) {
    int count = 0;
    for (int y = where.top(); y <= where.bottom(); ++y)
        for (int x = where.left(); x <= where.right(); ++x)
            count += difference(a.pixel(x, y), b.pixel(x, y)) > 8;
    return count;
}

} // namespace

class ViewportDisplayTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }
    void cleanupTestCase() {
        useTheme(Theme::Light);
        setInterfaceScale(100);
    }
    void fourLooks_data();
    void fourLooks();
    void everyWorkspaceKeepsItsOwn();
    void theMenuIsUnderItsButton();
    void pickingThrough();
    void aDoubleClickMeansWhatTheFirstClickTook();
    void withASection();
};

VIEWPORT_INIT_TEST_CASE(ViewportDisplayTest)

void ViewportDisplayTest::fourLooks_data() {
    QTest::addColumn<int>("theme");
    QTest::newRow("light") << int(Theme::Light);
    QTest::newRow("dark") << int(Theme::Dark);
    QTest::newRow("high contrast") << int(Theme::HighContrast);
}

// TC-1: C1, C2, C4
void ViewportDisplayTest::fourLooks() {
    QFETCH(int, theme);
    useTheme(Theme(theme));
    Housing on;
    const auto background = viewColours(on.view.palette()).background;
    QCOMPARE(on.view.display(), Display::shaded_edges); // the default
    QVERIFY(on.mode(1).isChecked());
    const auto camera = on.view.camera();
    std::array<QImage, 4> with, without;
    for (const bool hasBearing : {true, false}) {
        if (!hasBearing) {
            QVERIFY(runCommand(on.project, "delete_feature", R"({"feature":"extrude-2"})"));
            QVERIFY(rebuilt(on.project));
            settleLayout();
            on.view.setCamera(camera);
        }
        for (int i = 0; i < 4; ++i) {
            on.mode(i).trigger();
            QCOMPARE(int(on.view.display()), i);
            QVERIFY(on.view.camera() == camera); // I6
            QVERIFY(on.mode(i).isChecked());
            QVERIFY2(on.button.toolTip().startsWith(MODES.at(std::size_t(i)).second + u':'), qPrintable(on.button.toolTip()));
            QVERIFY(on.button.accessibleName().contains(MODES.at(std::size_t(i)).second, Qt::CaseInsensitive));
            (hasBearing ? with : without).at(std::size_t(i)) = on.view.offScreen().convertToFormat(QImage::Format_RGB32);
            if (hasBearing)
                savePicture(on.window, u"display-%1-%2"_s.arg(theme).arg(i));
        }
    }
    const double ratio = double(with[0].width()) / on.view.width();
    const auto low = on.seen({50, 35, 20}), high = on.seen({90, 65, 40});
    const auto bearing = QRectF(low, high).normalized().adjusted(-10, -10, 10, 10);
    const QRect where = QRectF(bearing.topLeft() * ratio, bearing.size() * ratio).toRect();
    QCOMPARE(changed(with[0], without[0], where), 0); // hidden by the housing
    QCOMPARE(changed(with[1], without[1], where), 0);
    QVERIFY(changed(with[2], without[2], where) > 40 * ratio);
    QVERIFY(changed(with[3], without[3], where) > 400 * ratio);
    // Shaded with edges differs from shaded by lines alone, wireframe has nothing but lines, x-ray fills as much as shaded.
    const double solid = filled(with[0], background), lines = filled(with[2], background);
    QVERIFY2(solid > 0.05, qPrintable(QString::number(solid)));
    QVERIFY2(lines < 0.2 * solid && lines > 0, qPrintable(QString::number(lines / solid)));
    QVERIFY(std::abs(filled(with[3], background) - solid) < 0.1 * solid);
    QVERIFY(changed(with[0], with[1], with[0].rect()) < 0.2 * solid * with[0].width() * with[0].height());
    QVERIFY(changed(with[0], with[1], with[0].rect()) > 0);
}

// TC-1: C4, kept for each workspace until another project is opened
void ViewportDisplayTest::everyWorkspaceKeepsItsOwn() {
    Housing on;
    on.mode(3).trigger();
    on.frame.setWorkspace(WorkspaceFrame::Drawing);
    settleLayout();
    on.frame.setWorkspace(WorkspaceFrame::Assembly);
    settleLayout();
    QCOMPARE(on.view.display(), Display::shaded_edges);
    on.mode(2).trigger();
    on.frame.setWorkspace(WorkspaceFrame::Model);
    settleLayout();
    QCOMPARE(on.view.display(), Display::xray);
    QVERIFY(on.mode(3).isChecked());
    QVERIFY(on.button.toolTip().startsWith(u"X-ray"_s));
    on.frame.setWorkspace(WorkspaceFrame::Assembly);
    settleLayout();
    QCOMPARE(on.view.display(), Display::wireframe);
    on.project.create(u"print3d"_s);
    settleLayout();
    QCOMPARE(on.view.display(), Display::shaded_edges);
    on.frame.setWorkspace(WorkspaceFrame::Model);
    settleLayout();
    QCOMPARE(on.view.display(), Display::shaded_edges);
}

// Two actions reach every mode (F-VIEW-2 AC2), at every size of the interface; the View menu has the same choice.
void ViewportDisplayTest::theMenuIsUnderItsButton() {
    Housing on;
    auto &menu = *on.window.findChild<QMenu *>(u"displayMenu"_s);
    for (const int percent : {100, 200}) {
        setInterfaceScale(percent);
        settleLayout();
        const auto place = on.button.mapTo(&on.view, on.button.rect().center());
        on.click(QPointF(place)); // through the view, as a member does
        QTRY_VERIFY(menu.isVisible());
        const auto bottom = on.view.mapToGlobal(on.button.mapTo(&on.view, QPoint(0, on.button.height())));
        const bool hasRoom = bottom.y() + menu.height() <= on.view.screen()->availableGeometry().bottom(); // else Qt puts it beside or above
        QVERIFY2(!hasRoom || menu.y() >= bottom.y() - 1, qPrintable(u"%1 above %2"_s.arg(menu.y()).arg(bottom.y())));
        QCOMPARE(menu.actions().size(), 4);
        for (int i = 0; i < 4; ++i) {
            QCOMPARE(menu.actions().at(i)->text(), MODES.at(std::size_t(i)).second);
            QCOMPARE(menu.actions().at(i)->isChecked(), i == int(on.view.display()));
        }
        const int next = percent == 100 ? 2 : 0;
        QTest::mouseClick(&menu, Qt::LeftButton, {}, menu.actionGeometry(menu.actions().at(next)).center());
        QTRY_VERIFY(!menu.isVisible());
        QCOMPARE(int(on.view.display()), next);
    }
    setInterfaceScale(100);
    const auto *second = on.window.findChild<QMenu *>(u"viewDisplay"_s);
    QVERIFY(second);
    QCOMPARE(second->actions(), menu.actions());
    bool isInMenu = false;
    for (const auto *top : on.window.menuBar()->actions())
        isInMenu |= top->menu() && top->menu()->actions().contains(second->menuAction());
    QVERIFY(isInMenu);
}

// TC-2: C3, C5
void ViewportDisplayTest::pickingThrough() {
    Housing on;
    on.close();
    on.mode(0).trigger();
    on.click(on.centre());
    QCOMPARE(on.selected().size(), std::size_t(1));
    const auto front = on.selected().front();
    QCOMPARE(front.body, "extrude-1");
    QCOMPARE(front.kind, Kind::face);
    on.click(on.centre());
    QCOMPARE(on.selected(), std::vector{front}); // nothing is behind it here
    on.window.selection().clear();

    on.mode(3).trigger();
    std::vector<Item> taken;
    for (int i = 0; i < 4; ++i) {
        on.click(on.centre());
        QCOMPARE(on.selected().size(), std::size_t(1));
        taken.push_back(on.selected().front());
    }
    QCOMPARE(taken[0], front);
    QCOMPARE(taken[1].body, "extrude-2");
    QCOMPARE(taken[1].kind, Kind::face);
    QCOMPARE(taken[2].body, "extrude-1"); // the far wall of the housing, from inside
    QVERIFY(taken[2] != front);
    QCOMPARE(taken[3], front); // round again
    on.click(on.centre());
    const auto bearing = on.selected();
    QCOMPARE(bearing.front().body, "extrude-2");
    const auto inXray = exportedStl(on.project);
    on.mode(0).trigger();
    QCOMPARE(on.selected(), bearing); // the selection survives
    QVERIFY(!inXray.isEmpty());
    QCOMPARE(exportedStl(on.project), inXray);
    on.click(on.centre()); // and hiding counts again
    QCOMPARE(on.selected(), std::vector{front});

    on.mode(2).trigger(); // in wireframe too, from the front after the pointer was elsewhere
    on.click(on.centre() + QPointF(40, 0));
    on.window.selection().clear();
    on.click(on.centre());
    on.click(on.centre());
    QCOMPARE(on.selected().front().body, "extrude-2");
}

// The second press of a double-click takes the body whose face the first one took, and not what is behind it.
void ViewportDisplayTest::aDoubleClickMeansWhatTheFirstClickTook() {
    Housing on;
    on.close();
    on.mode(3).trigger();
    on.doubleClick(on.centre());
    QCOMPARE(on.selected().size(), std::size_t(1));
    QCOMPARE(on.selected().front().body, "extrude-1");
    QCOMPARE(on.selected().front().kind, Kind::body);
}

// A section cuts in every display, and nothing of what it took away can be picked.
void ViewportDisplayTest::withASection() {
    Housing on;
    std::array<QImage, 4> whole;
    for (int i = 0; i < 4; ++i) {
        on.mode(i).trigger();
        whole.at(std::size_t(i)) = on.view.offScreen().convertToFormat(QImage::Format_RGB32);
    }
    on.window.findChild<SectionMode *>()->open();
    on.window.findChild<QAbstractButton *>(u"sectionDone"_s)->click();
    settleLayout();
    QVERIFY(on.view.cut());
    for (int i = 0; i < 4; ++i) {
        on.mode(i).trigger();
        const auto image = on.view.offScreen().convertToFormat(QImage::Format_RGB32);
        QVERIFY(changed(image, whole.at(std::size_t(i)), image.rect()) > 200);
        savePicture(on.window, u"section-%1"_s.arg(i));
        for (int click = 0; click < 6; ++click) {
            on.click(on.centre());
            for (const auto &item : on.selected())
                QVERIFY(item.body == "extrude-1" || item.body == "extrude-2");
        }
        const auto hits = on.view.scene().pick_all(on.view.camera(), {double(on.view.width()), double(on.view.height())}, {on.centre().x(), on.centre().y()});
        for (const auto &hit : hits)
            QVERIFY(on.view.scene().cut()->ahead(hit.point) < 1e-3);
        on.window.selection().clear();
    }
}

QTEST_MAIN(ViewportDisplayTest)
#include "viewport_display_test.moc"
