// An assembly of 500 parts from 40 sources with two million triangles, turned and dragged (R-ASM-003 TC-1). The times are those of
// drawing at 1920 x 1080 and reading the picture back, which a window does not have to do.
#include "assembly_list.h"
#include "assembly_mode.h"
#include "assembly_scene.h"
#include "assembly_work.h"
#include "detail.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr int SOURCES = 40, INSTANCES = 500, SIDE = 25;
constexpr double LIMIT = 33; // R-ASM-003 C2 and C3, in ms
constexpr double APART = 70;

// How many of the times are within the limit, after a line that says how long they were.
double within(std::vector<double> times, const char *what) {
    std::ranges::sort(times);
    const auto good = std::ranges::count_if(times, [](double time) { return time <= LIMIT; });
    const double share = double(good) / double(times.size());
    qInfo("%s: %zu frames, median %.1f ms, 95%% within %.1f ms, longest %.1f ms, %.1f%% within 33 ms", what, times.size(), times[times.size() / 2],
          times[times.size() * 95 / 100], times.back(), share * 100);
    return share;
}

// A round post of a placed block, as a joint takes it; empty when the block shows none.
QByteArray postOf(Project &project, const render::Scene &scene, const std::string &instance) {
    for (const auto &[id, placed] : scene.bodies()) {
        if (!id.starts_with(instance + ":"))
            continue;
        for (int number = 1; number <= 200; ++number) {
            const QJsonObject asked{{QStringLiteral("body"), QString::fromStdString(assembly_scene::bodyOf(id))}, {QStringLiteral("on"), QStringLiteral("face")}, {QStringLiteral("number"), number}};
            const auto found = QJsonDocument::fromJson(project.query(QStringLiteral("mate_pick"), QJsonDocument(asked).toJson(QJsonDocument::Compact)).value_or(QByteArray())).object();
            if (found[QStringLiteral("sort")] == QStringLiteral("line"))
                return QJsonDocument(QJsonObject{{QStringLiteral("place"), QString::fromStdString(instance)}, {QStringLiteral("on"), QStringLiteral("face")}, {QStringLiteral("name"), found[QStringLiteral("name")]}})
                    .toJson(QJsonDocument::Compact);
        }
    }
    return {};
}

// Milliseconds with their fraction.
double since(const QElapsedTimer &begin) { return double(begin.nsecsElapsed()) / 1e6; }

} // namespace

class AssemblyScaleTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void fiveHundredParts();

private:
    static void addSource(Project &project, int number);
};

VIEWPORT_INIT_TEST_CASE(AssemblyScaleTest)

// A block of round posts, one height for every source, so that no two are the same.
void AssemblyScaleTest::addSource(Project &project, int number) {
    constexpr int ACROSS = 6;
    const auto n = QByteArray::number(number);
    QByteArray circles, regions;
    for (int i = 0; i < ACROSS * ACROSS; ++i) {
        const auto id = "\"circle-" + n + "-" + QByteArray::number(i) + '"';
        const QByteArray comma = i > 0 ? "," : "";
        circles += comma + R"({"kind":"circle","radius":4,"center":[)" + QByteArray::number(i % ACROSS * 10) + ',' + QByteArray::number(i / ACROSS * 10) +
                   R"(],"id":)" + id + '}';
        regions += comma + id;
    }
    QVERIFY2(runCommand(project, "create_part", R"({"name":"Part )" + n + "\"}"), qPrintable(project.problem()));
    QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-)" + n + R"(","constraints":[],"entities":[)" + circles + "]}"), qPrintable(project.problem()));
    QVERIFY2(runCommand(project, "add_extrude",
                        R"({"part":"part-)" + n + R"(","sketch":"sketch-)" + n + R"(","distance":)" + QByteArray::number(10 + number) + R"(,"regions":[)" +
                            regions + "]}"),
             qPrintable(project.problem()));
}

void AssemblyScaleTest::fiveHundredParts() {
    Opened app("", {1920, 1080});
    for (int number = 1; number <= SOURCES; ++number)
        addSource(app.project, number);
    QVERIFY(rebuilt(app.project));
    auto &frame = *app.window.findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Assembly);
    auto &work = frame.modes().find<AssemblyMode>()->work();
    QElapsedTimer time, one;
    std::vector<double> placings;
    time.start();
    for (int i = 0; i < INSTANCES; ++i) {
        one.start();
        render::Placement at;
        at.shift = {i % SIDE * APART, i / SIDE * APART, 0};
        const QJsonObject args{{QStringLiteral("part"), QStringLiteral("part-%1").arg(i % SOURCES + 1)}, {QStringLiteral("at"), numbersOf(at)}};
        QVERIFY2(runCommand(app.project, "insert_instance", QJsonDocument(args).toJson(QJsonDocument::Compact)), qPrintable(app.project.problem()));
        placings.push_back(since(one));
    }
    std::ranges::sort(placings.end() - 50, placings.end());
    qInfo("placing %d parts one by one: %.0f ms, one of the last 50: median %.0f ms", INSTANCES, since(time), *(placings.end() - 25));

    std::size_t triangles = 0;
    std::set<const render::Body *> meshes;
    for (const auto &[id, placed] : work.scene().bodies()) {
        triangles += placed->triangles.size() / 3;
        meshes.insert(placed.body.get());
    }
    qInfo("%zu bodies, %zu meshes, %zu triangles", work.scene().bodies().size(), meshes.size(), triangles);
    QCOMPARE(work.scene().bodies().size() >= std::size_t(INSTANCES), true);
    QVERIFY(triangles >= 2'000'000);
    QCOMPARE(meshes.size() * INSTANCES, work.scene().bodies().size() * SOURCES); // R-ASM-003 C1

    auto &view = app.view;
    view.setCamera({{SIDE * APART / 2, INSTANCES / SIDE * APART / 2, 0}, 30, 35, 1700, true});
    time.start();
    QVERIFY(!view.offScreen().isNull());
    qInfo("first picture: %.0f ms", since(time));

    QElapsedTimer all;
    std::vector<double> times;
    for (all.start(); all.elapsed() < 10'000;) {
        time.start();
        auto camera = view.camera();
        camera.orbit({SIDE * APART / 2, INSTANCES / SIDE * APART / 2, 0}, 3, times.size() % 2 == 0 ? 0.25 : -0.25);
        view.setCamera(camera);
        QVERIFY(!view.offScreen().isNull());
        times.push_back(since(time));
    }
    const auto turned = within(times, "turned");
    qInfo("a frame while turning: %zu triangles, %zu bodies lighter", view.renderer().last_frame().triangles, view.renderer().last_frame().lighter);

    // It slides along a post of its neighbour (C3): what is measured is the time until the solved place is on the screen.
    const auto moving = postOf(app.project, work.scene(), "inst-250"), still = postOf(app.project, work.scene(), "inst-249");
    QVERIFY(!moving.isEmpty() && !still.isEmpty());
    QVERIFY2(runCommand(app.project, "add_mate", R"({"type":"slider","moving":)" + moving + R"(,"still":)" + still + "}"), qPrintable(app.project.problem()));
    const auto height = [&] {
        for (const auto &[id, placed] : work.scene().bodies())
            if (id.starts_with("inst-250:"))
                return placed.at.shift.z;
        return 1e9;
    };
    const double low = height();
    double onScreen = low;
    connect(&view, &Viewport::drawn, this, [&] { onScreen = height(); });
    work.choose({QStringLiteral("inst-250")});
    QTRY_VERIFY(!work.isPreparing());
    times.clear();
    for (all.start(); all.elapsed() < 5'000;) {
        const double way = 1 + double(times.size() % 300);
        time.start();
        work.preview({way, way, way}); // only the part of it along the post is taken
        while (std::abs(onScreen - low - way) > 1e-3 && time.elapsed() < 1000)
            QCoreApplication::processEvents();
        QVERIFY2(std::abs(onScreen - low - way) <= 1e-3, qPrintable(QString::number(onScreen - low - way)));
        times.push_back(since(time));
    }
    const auto dragged = within(times, "dragged");
    time.start();
    QVERIFY2(runCommand(app.project, "move_instances", R"({"instances":["inst-250"],"by":[1,0,0,0,1,0,0,0,1,0,0,5]})"), qPrintable(app.project.problem()));
    qInfo("letting go: %.0f ms", since(time));
    QVERIFY(view.renderer().mistakes().empty());
    QVERIFY2(turned >= 0.95, "fewer than 95% of the frames while turning took 33 ms or less");
    QVERIFY2(dragged >= 0.95, "fewer than 95% of the steps of a drag took 33 ms or less");
}

QTEST_MAIN(AssemblyScaleTest)
#include "assembly_scale_test.moc"
