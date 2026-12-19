// The label of a sketch drawn in place can be read in the view, from every side, over the origin planes, in each theme (#250: R-SKT-047 C6,
// SCR-MODEL-01.E7). Off the screen, and with QT_QPA_PLATFORM naming the window system in a real window, where the renderer draws into the
// window itself; there it is skipped without a display.
#include "native_window.h"
#include "sketch_in_place.h"
#include "theme.h"
#include "viewport_fixture.h"
#include "workspace_frame.h"

#include <QImage>
#include <QLabel>
#include <QPolygonF>
#include <QRectF>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// A sketch of 40 x 24 mm about the origin on the Top plane, with no body: its label lies over the origin planes.
struct Labelled : Opened {
    QString sketch;
    Labelled() : Opened({}) {
        [&] {
            QVERIFY(runCommand(project, "create_part", R"({"name":"Plate"})"));
            QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":{"plane":"top"},"entities":[
                {"id":"line-1","kind":"line","start":[-20,-12],"end":[20,-12]},{"id":"line-2","kind":"line","start":[20,-12],"end":[20,12]},
                {"id":"line-3","kind":"line","start":[20,12],"end":[-20,12]},{"id":"line-4","kind":"line","start":[-20,12],"end":[-20,-12]}]})"),
                     qPrintable(project.problem()));
        }();
        sketch = project.parts().back().features.back().id;
        window.findChild<WorkspaceFrame *>()->setWorkspace(WorkspaceFrame::Model);
        window.selection().set({{sketch.toStdString(), Kind::body, 0}});
        QApplication::processEvents();
    }
    const SketchInPlace::Shown *shown() {
        view.capture();
        const auto &all = view.findChild<SketchInPlace *>()->shown();
        return all.empty() ? nullptr : &all.front();
    }
    // Where an origin plane lies in the view: the square about the origin across the axis `across`.
    QPolygonF plane(std::size_t across) {
        const double half = render::origin_plane_half(view.scene().bounds());
        QPolygonF corners;
        for (const auto &[u, v] : std::array<std::pair<double, double>, 4>{{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}}) {
            std::array<double, 3> at{};
            at[(across + 1) % 3] = u * half;
            at[(across + 2) % 3] = v * half;
            corners << seen({at[0], at[1], at[2]});
        }
        return corners;
    }
};

double luminance(QRgb c) {
    const auto linear = [](int v) {
        const double s = v / 255.0;
        return s <= 0.04045 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(qRed(c)) + 0.7152 * linear(qGreen(c)) + 0.0722 * linear(qBlue(c));
}
double ratio(QRgb a, QRgb b) {
    const double x = luminance(a), y = luminance(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

// What the picture shows inside the label's box: its letters against the box, as a person reads them.
struct Read {
    double ink = 0, width = 0, height = 0, strongest = 0;
    QString said() const { return u"ink %1, across %2, high %3, contrast %4"_s.arg(ink).arg(width).arg(height).arg(strongest); }
};
Read readLabel(const QImage &picture, const QRectF &place, double pixels) {
    const QRect box = QRectF(place.topLeft() * pixels, place.size() * pixels).toAlignedRect().adjusted(3, 3, -3, -3) & picture.rect();
    std::map<QRgb, int> counts;
    for (int y = box.top(); y <= box.bottom(); ++y)
        for (int x = box.left(); x <= box.right(); ++x)
            ++counts[picture.pixel(x, y) | 0xff000000U];
    const QRgb ground = std::max_element(counts.begin(), counts.end(), [](const auto &a, const auto &b) { return a.second < b.second; })->first;
    Read read;
    int ink = 0, left = box.right(), right = box.left(), top = box.bottom(), bottom = box.top();
    for (int y = box.top(); y <= box.bottom(); ++y)
        for (int x = box.left(); x <= box.right(); ++x) {
            const double r = ratio(picture.pixel(x, y), ground);
            read.strongest = std::max(read.strongest, r);
            if (r < 3)
                continue;
            ++ink;
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    read.ink = double(ink) / std::max(1, box.width() * box.height());
    read.width = ink ? double(right - left + 1) / box.width() : 0;
    read.height = ink ? double(bottom - top + 1) / box.height() : 0;
    return read;
}

// The widgets over the view that Qt paints into the window. Where the renderer draws into the window, the place of each is a box of the
// window's own over the picture; the labels that only screen readers meet must not be among them.
QStringList paintedOver(Viewport &view, const QRect &place) {
    QStringList found;
    for (auto *widget : view.findChildren<QWidget *>()) {
        if (!widget->isVisible() || widget->testAttribute(Qt::WA_DontShowOnScreen))
            continue;
        if (QRect(widget->mapTo(&view, QPoint()), widget->size()).intersects(place))
            found << (widget->objectName().isEmpty() ? QString::fromLatin1(widget->metaObject()->className()) : widget->objectName());
    }
    return found;
}

} // namespace

class ViewportLabelTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void readableOverThePlanes();
};

void ViewportLabelTest::initTestCase() {
    auto missing = missingGraphics();
    const auto platform = QGuiApplication::platformName();
    if (missing.isEmpty() && platform != "offscreen"_L1 && platform != "minimal"_L1 && !hasNativeWindows())
        missing = u"Qt uses \"%1\", which gives no window to draw into"_s.arg(platform);
    if (missing.isEmpty())
        return;
    if (graphicsRequired())
        QFAIL(qPrintable(missing));
    QSKIP(qPrintable(missing));
}

// R-SKT-047 TC-7
void ViewportLabelTest::readableOverThePlanes() {
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        useTheme(theme);
        Labelled on;
        QVERIFY(QTest::qWaitForWindowExposed(&on.window));
        const auto iso = render::direction(StandardView::isometric);
        // From the corner of the planes, and turned about them as the developer did: the planes lie between the eye and the label.
        for (const auto &[azimuth, elevation] : std::array<std::pair<double, double>, 4>{{{0, 0}, {-25, -10}, {30, 10}, {60, -15}}}) {
            on.view.setCamera({{0, 0, 0}, iso.azimuth + azimuth, iso.elevation + elevation, 260, true});
            const auto what = u"theme %1, turned %2 / %3"_s.arg(int(theme)).arg(azimuth).arg(elevation);
            const auto *shown = on.shown();
            QVERIFY2(shown && !shown->labelPlace.isEmpty(), qPrintable(what));
            const QRectF place = shown->labelPlace;
            QVERIFY2(QRectF(on.view.rect()).contains(place), qPrintable(what));
            int planes = 0;
            for (std::size_t across = 0; across < 3; ++across) {
                const auto quad = on.plane(across);
                planes += quad.containsPoint(place.center(), Qt::OddEvenFill);
            }
            QVERIFY2(planes >= 2, qPrintable(what + u": over %1 planes"_s.arg(planes)));

            // The letters of the whole name in the picture: across most of the box, their full height, and as strong as body text.
            const auto read = readLabel(on.view.capture(), place, on.view.devicePixelRatio());
            QVERIFY2(read.ink >= 0.04 && read.width >= 0.75 && read.height >= 0.45 && read.strongest >= 4.5, qPrintable(what + u": "_s + read.said()));

            // Nothing that Qt paints in the window covers it; screen readers still meet the label.
            QTRY_VERIFY(on.view.findChild<QLabel *>(u"SCR-MODEL-01.E7"_s) && on.view.findChild<QLabel *>(u"SCR-MODEL-01.E7"_s)->isVisible());
            const auto over = paintedOver(on.view, place.toAlignedRect());
            QVERIFY2(!on.view.drawsIntoWindow() || over.isEmpty(), qPrintable(what + u": covered by "_s + over.join(u", "_s)));
        }
    }
}

QTEST_MAIN(ViewportLabelTest)
#include "viewport_label_test.moc"
