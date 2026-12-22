// The 3D view while its camera moves: lighter meshes for a large model, and the full ones once it stands still
// (R-APP-912 TC-1, TC-2; R-APP-024 C3, C4).
#include "viewport_fixture.h"

#include "ball_mesh.h"
#include "detail.h"
#include "theme.h"

#include <QImage>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <set>
#include <string>

class ViewportDetailTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() { useTheme(Theme::Light); }

    void orbitingTwoMillionTriangles();
    void fullDetailOnceItStandsStill();
    void lighterOutlinesWithinAPixel();
};

VIEWPORT_INIT_TEST_CASE(ViewportDetailTest)

namespace {

static_assert(Viewport::SETTLE_MS < 500, "R-APP-912 C3: full detail within 500 ms of the camera stopping");

struct Model {
    render::Scene scene;
    std::size_t triangles = 0;
};

Model twoMillion() {
    Model model;
    model.scene = render::ball_scene(200);
    for (const auto &[id, body] : model.scene.bodies())
        model.triangles += body->triangles.size() / 3; // three corners each
    return model;
}

// The bodies of which some corner is on the screen, in front of the eye.
std::set<std::string> inView(const render::Scene &scene, const render::Camera &camera, const render::Size &size) {
    std::set<std::string> seen;
    for (const auto &[id, body] : scene.bodies()) {
        for (const auto &v : body->vertices) {
            const auto p = camera.project({v.position[0], v.position[1], v.position[2]}, size);
            if (p.depth > 0 && p.at.x >= 0 && p.at.x <= size.width && p.at.y >= 0 && p.at.y <= size.height) {
                seen.insert(id);
                break;
            }
        }
    }
    return seen;
}

// Whether a pixel is the model's rather than the background's; half-covered pixels at the outline may go either way.
bool isModel(const QImage &image, int x, int y, QRgb background) { return difference(image.pixel(x, y), background) > 24; }

// How many pixels of one picture have no pixel of the same kind (model or background) within one pixel in the other:
// the outlines are more than a pixel apart there.
int apart(const QImage &a, const QImage &b, QRgb background) {
    int count = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x) {
            const bool model = isModel(a, x, y, background);
            bool close = false;
            for (int dy = -1; dy <= 1 && !close; ++dy)
                for (int dx = -1; dx <= 1 && !close; ++dx)
                    close = b.valid(x + dx, y + dy) && isModel(b, x + dx, y + dy, background) == model;
            count += !close;
        }
    }
    return count;
}

render::Camera lookingFrom(double height) { return {{0, 0, 0}, 30, 35, height, true}; }

// The nearest a camera looking at the origin comes before a moving view draws a level of the body or a lighter one:
// where the level is first used.
double firstUse(const std::shared_ptr<const render::Body> &body, const render::Level &level, const render::Size &size) {
    render::Scene alone;
    alone.set("body", body);
    const auto used = [&](double height) { // a limit below the full mesh, so that it takes what its outline allows
        const auto light = render::lighten(alone, lookingFrom(height), size, body->triangles.size() / 3 - 1);
        // Nearer, the limit makes it take a level whose outline is further off; a moving view does that only when it must.
        return light.worst <= render::OUTLINE_PIXELS && light.scene.find("body")->triangles.size() <= level.body->triangles.size();
    };
    double nearer = 1, farther = 100000;
    if (!used(farther))
        return 0;
    while (farther - nearer > 0.01) {
        const double middle = std::sqrt(nearer * farther);
        (used(middle) ? farther : nearer) = middle;
    }
    return farther;
}

} // namespace

// R-APP-912 TC-1: 200 bodies of 10,000 triangles orbited for 120 frames at 1920 x 1080.
void ViewportDetailTest::orbitingTwoMillionTriangles() {
    Opened opened("", {1920, 1080});
    auto &view = opened.view;
    const auto model = twoMillion();
    QCOMPARE(model.triangles, 2000000U);
    view.setBodies(model.scene);
    view.setCamera({{0, 0, 0}, 30, 35, 120, true});
    std::size_t most = 0, lighter = 0;
    for (int frame = 0; frame < 120; ++frame) {
        auto camera = view.camera();
        camera.orbit({}, 3, frame % 2 == 0 ? 0.25 : -0.25);
        view.setCamera(camera);
        QVERIFY(view.isSettling());
        QVERIFY(!view.offScreen().isNull());
        const auto &drawn = view.renderer().last_frame();
        QVERIFY2(drawn.triangles <= render::MOVING_LIMIT, qPrintable(QString::number(drawn.triangles)));
        const std::set<std::string> bodies(drawn.bodies.begin(), drawn.bodies.end());
        for (const auto &id : inView(model.scene, view.camera(), view.pixelSize()))
            QVERIFY2(bodies.contains(id), id.c_str());
        most = std::max(most, drawn.triangles);
        lighter = std::max(lighter, drawn.lighter);
    }
    qInfo() << "while orbiting: at most" << most << "triangles a frame, up to" << lighter << "bodies with lighter meshes";
    QVERIFY(lighter > 0);
    QVERIFY(view.renderer().mistakes().empty());
}

// R-APP-912 TC-2: once the camera stops, the full meshes come back.
void ViewportDetailTest::fullDetailOnceItStandsStill() {
    Opened opened("", {1920, 1080});
    auto &view = opened.view;
    const auto model = twoMillion();
    view.setBodies(model.scene);
    for (const double height : {50.0, 120.0, 400.0}) {
        view.setCamera(lookingFrom(height));
        QVERIFY(!view.offScreen().isNull());
        QVERIFY2(view.renderer().last_frame().lighter > 0, qPrintable(QString::number(height)));
        QTRY_VERIFY_WITH_TIMEOUT(!view.isSettling(), 5000); // SETTLE_MS, and however long a busy computer takes
        QVERIFY(!view.offScreen().isNull());
        QCOMPARE(view.renderer().last_frame().lighter, 0U);
        QCOMPARE(view.renderer().last_frame().triangles, model.triangles);
    }
    QVERIFY(view.renderer().mistakes().empty());
}

// R-APP-912 TC-2: each lighter mesh of a body, seen from where a moving view first uses it, has its outline within a pixel
// of the full one's.
void ViewportDetailTest::lighterOutlinesWithinAPixel() {
    Opened opened("", {1920, 1080});
    auto &view = opened.view;
    const auto full = std::make_shared<const render::Body>(meshes::ball(10, 50).view());
    const auto background = viewColours(view.palette()).background.rgb();
    const auto picture = [&view](const std::shared_ptr<const render::Body> &body, double height) {
        render::Scene scene;
        scene.set("body", body);
        view.setBodies(scene);
        view.setCamera(lookingFrom(height));
        return view.offScreen(); // fewer triangles than the limit: drawn as they are
    };
    int levels = 0;
    for (const auto &level : full->levels()) {
        const double height = firstUse(full, level, view.pixelSize());
        if (height == 0)
            continue;
        const auto lighter = picture(level.body, height), whole = picture(full, height);
        const int count = apart(lighter, whole, background) + apart(whole, lighter, background);
        qInfo() << level.body->triangles.size() / 3 << "triangles, first used at" << height << "mm:" << count
                << "pixels more than a pixel off the full outline";
        QCOMPARE(count, 0);
        ++levels;
    }
    QVERIFY(levels >= 3);
    QVERIFY(view.renderer().mistakes().empty());
}

QTEST_MAIN(ViewportDetailTest)
#include "viewport_detail_test.moc"
