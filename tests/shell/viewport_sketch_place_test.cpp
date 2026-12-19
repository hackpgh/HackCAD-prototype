// A selected sketch is drawn where it lies in the 3D view (R-SKT-047, SCR-MODEL-01.E7, S5, I4).
#include "broken_project.h"
#include "sketch_canvas.h"
#include "sketch_in_place.h"
#include "sketch_mode.h"
#include "sketch_placement.h"
#include "theme.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QTabWidget>
#include <QTreeWidget>

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

// A box of 100 x 60 x 40 mm, half of it below the Top plane; a sketch with a circle of 30 mm on its side face of 100 x 40 mm, one with a
// line across the box on the Top plane, and an empty one on the Front plane.
struct Placed : Opened {
    QString side, top, empty;

    Placed() : Opened(R"("width":100,"depth":60,"distance":40,"direction":"symmetric")") {
        QVERIFY(rebuilt(project));
        QTRY_VERIFY(!view.scene().bodies().empty());
        const auto bounds = *view.scene().bounds();
        // The side face of 100 x 40 mm: the one whose sketch has that size.
        for (int line = 1; line <= 4 && side.isEmpty(); ++line) {
            const auto id = add(R"("entities":[{"id":"circle-1","kind":"circle","center":[0,0],"radius":15}],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/line-)" +
                                QByteArray::number(line) + R"(/side"}})");
            const auto sketch = readSketch(project, id);
            if (sketch && std::abs(sketch->width - 100) < 1e-6 && std::abs(sketch->height - 40) < 1e-6)
                side = id;
            else
                QVERIFY(runCommand(project, "delete_feature", R"({"feature":")" + id.toUtf8() + R"("})"));
        }
        QVERIFY(!side.isEmpty());
        const double y = (bounds.low.y + bounds.high.y) / 2;
        top = add(R"("entities":[{"id":"line-1","kind":"line","start":[)" + QByteArray::number(bounds.low.x - 60) + "," + QByteArray::number(y) +
                  "],\"end\":[" + QByteArray::number(bounds.high.x + 60) + "," + QByteArray::number(y) + "]}]");
        empty = add(R"("entities":[],"attachment":{"plane":"front"})");
        QVERIFY(rebuilt(project));
        window.findChild<WorkspaceFrame *>()->setWorkspace(WorkspaceFrame::Model);
        look(StandardView::isometric, (bounds.low + bounds.high) * 0.5, 300, false);
    }
    QString add(const QByteArray &rest) {
        [&] { QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","constraints":[],)" + rest + "}"), qPrintable(project.problem())); }();
        return project.parts().back().features.back().id;
    }
    SketchInPlace &inPlace() { return *view.findChild<SketchInPlace *>(); }
    SketchMode &mode() { return window.findChild<WorkspaceFrame *>()->sketchMode(); }
    SketchState sketch(const QString &id) { return *readSketch(project, id); }
    QString name(const QString &id) { return sketch(id).name; }
    QTreeWidget &parts() { return *window.findChild<QTreeWidget *>(u"parts"_s); }
    QTreeWidget &cards() { return *window.findChild<QTreeWidget *>(u"sketches"_s); }
    QTreeWidgetItem *row(QTreeWidget &list, const QString &id) {
        for (auto *found : list.findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive))
            if (found->data(0, Qt::UserRole).toString() == id)
                return found;
        return nullptr;
    }
    // Clicks a row of the tree or a card of the Sketches tab, as the member does.
    void clickRow(QTreeWidget &list, const QString &id, Qt::KeyboardModifiers keys = {}) {
        window.findChild<QTabWidget *>(u"SCR-SHELL-02.E5"_s)->setCurrentIndex(&list == &cards() ? 1 : 0);
        auto *found = row(list, id);
        QVERIFY(found);
        list.scrollToItem(found);
        QTest::mouseClick(list.viewport(), Qt::LeftButton, keys, list.visualItemRect(found).center());
    }
    // The sketches that the view draws in place, after a picture.
    QStringList drawn() {
        view.capture();
        QStringList ids;
        for (const auto &one : inPlace().shown())
            ids << one.id;
        return ids;
    }
    QStringList selectedIds() {
        QStringList ids;
        for (const auto &item : selected())
            ids << QString::fromStdString(item.body);
        return ids;
    }
    // What the layer adds to a picture of the view as it is now.
    render::View layers() {
        render::View drawnView;
        drawnView.camera = view.camera();
        drawnView.size = view.pixelSize();
        drawnView.scale = view.devicePixelRatio();
        inPlace().draw(drawnView, viewColours(view.palette()));
        return drawnView;
    }
    const SketchInPlace::Shown &shownOf(const QString &id) {
        view.capture();
        const auto &all = inPlace().shown();
        return *std::find_if(all.begin(), all.end(), [&](const auto &one) { return one.id == id; });
    }
    // How far apart two points of space are in the view, in its units.
    double onScreen(const Vec3 &a, const Vec3 &b) {
        const auto d = seen(a) - seen(b);
        return std::hypot(d.x(), d.y());
    }
};

bool same(double a, double b, double by = 1e-6) { return std::abs(a - b) <= by; }
bool same(const Vec3 &a, const Vec3 &b, double by = 1e-6) { return length(a - b) <= by; }
bool sameColour(const render::Colour &a, const QColor &b, float alpha) {
    return same(a.red, b.redF(), 1e-3) && same(a.green, b.greenF(), 1e-3) && same(a.blue, b.blueF(), 1e-3) && same(a.alpha, alpha, 1e-3);
}
bool sameCamera(const render::Camera &a, const render::Camera &b) {
    return same(a.centre, b.centre) && same(a.azimuth, b.azimuth) && same(a.elevation, b.elevation) && same(a.height, b.height) &&
           a.perspective == b.perspective;
}

} // namespace

class ViewportSketchPlaceTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void selectFromTheLists();
    void thePlaneAroundTheShapes();
    void shapesAndArrows();
    void hiddenIsDashed();
    void theLabel();
    void clickTheDrawing();
    void emptySpaceKeepsIt();
    void aBoxKeepsIt();
    void theEditedSketchStaysSelected();
};

VIEWPORT_INIT_TEST_CASE(ViewportSketchPlaceTest)

// R-SKT-047 TC-1, SCR-MODEL-01.S5 and I4
void ViewportSketchPlaceTest::selectFromTheLists() {
    Placed on;
    QVERIFY(on.selected().empty());
    QVERIFY(on.drawn().isEmpty());
    auto camera = on.view.camera();

    on.clickRow(on.parts(), on.side);
    QCOMPARE(on.selectedIds(), QStringList{on.side});
    QCOMPARE(on.drawn(), QStringList{on.side});
    QVERIFY(sameCamera(on.view.camera(), camera));
    QVERIFY(on.row(on.cards(), on.side)->isSelected()); // one selection, shown in both lists

    on.clickRow(on.cards(), on.top, Qt::ShiftModifier);
    QCOMPARE(on.selectedIds(), (QStringList{on.side, on.top}));
    QCOMPARE(on.drawn(), (QStringList{on.side, on.top}));
    QVERIFY(sameCamera(on.view.camera(), camera));
    QVERIFY(on.row(on.parts(), on.top)->isSelected());
    QTRY_COMPARE(std::ranges::count_if(on.view.findChildren<QLabel *>(u"SCR-MODEL-01.E7"_s), [](QLabel *label) { return label->isVisible(); }), 2);

    on.clickRow(on.cards(), on.top, Qt::ShiftModifier); // takes it out again
    QCOMPARE(on.selectedIds(), QStringList{on.side});
    on.clickRow(on.cards(), on.top, Qt::ShiftModifier);

    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_Escape);
    QVERIFY(on.selected().empty());
    QVERIFY(on.drawn().isEmpty());
    QTRY_VERIFY(std::ranges::none_of(on.view.findChildren<QLabel *>(u"SCR-MODEL-01.E7"_s), [](QLabel *label) { return label->isVisible(); }));

    on.clickRow(on.cards(), on.side);
    QCOMPARE(on.drawn(), QStringList{on.side});
    on.click({8, 8}); // empty space keeps it (#257)
    QCOMPARE(on.selectedIds(), QStringList{on.side});
    QCOMPARE(on.drawn(), QStringList{on.side});
    QVERIFY(sameCamera(on.view.camera(), camera));

    on.clickRow(on.parts(), on.side); // a rebuild keeps it
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-1","distance":42})"));
    QVERIFY(rebuilt(on.project));
    QTRY_COMPARE(on.drawn(), QStringList{on.side});
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-1","distance":40})"));
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.selectedIds(), QStringList{on.side});

    on.parts().setCurrentItem(on.row(on.parts(), on.side), 0, QItemSelectionModel::NoUpdate);
    QTest::keyClick(&on.parts(), Qt::Key_Return); // Enter opens it (R-APP-028 C9)
    QTRY_VERIFY(on.mode().sketch());
    QVERIFY(on.drawn().isEmpty());
    on.mode().finish();
    QTRY_VERIFY(!on.mode().sketch());
}

// R-SKT-047 TC-2
void ViewportSketchPlaceTest::thePlaneAroundTheShapes() {
    Placed on;
    on.clickRow(on.parts(), on.side);
    const auto sketch = on.sketch(on.side);
    const auto &shown = on.shownOf(on.side);
    const auto &c = shown.corners;
    for (const auto &corner : c)
        QVERIFY(same(dot(corner - sketch.place.origin, sketch.place.normal), 0)); // in the face's plane
    QVERIFY(same(length(c[1] - c[0]), 39) && same(length(c[3] - c[0]), 39));
    QVERIFY(same(normalized(c[1] - c[0]), sketch.place.x) && same(normalized(c[3] - c[0]), sketch.place.y()));
    const auto low = sketch.place.from(c[0]);
    QVERIFY2(same(low.x, -19.5) && same(low.y, -19.5), qPrintable(u"%1 %2"_s.arg(low.x).arg(low.y)));
    const auto colours = viewColours(on.view.palette());
    const auto view = on.layers();
    QCOMPARE(view.layers.size(), SketchInPlace::LAYERS_EACH);
    const auto &plane = view.layers[0];
    QVERIFY(sameColour(plane.fill, colours.plane, 0.12F));
    QVERIFY(sameColour(plane.line, colours.planeEdge, 1));
    QCOMPARE(plane.width, 1.0);

    on.clickRow(on.parts(), on.empty);
    const auto front = on.sketch(on.empty);
    const auto &none = on.shownOf(on.empty).corners;
    QVERIFY(same(length(none[1] - none[0]), 100) && same(length(none[3] - none[0]), 100));
    QVERIFY(same((none[0] + none[2]) * 0.5, front.place.origin, 1e-6));
}

// R-SKT-047 TC-3
void ViewportSketchPlaceTest::shapesAndArrows() {
    Placed on;
    on.clickRow(on.parts(), on.side);
    const auto sketch = on.sketch(on.side);
    const auto colours = viewColours(on.view.palette());
    auto view = on.layers();
    QVERIFY(sameColour(view.layers[1].fill, colours.accent, 0.15F)); // the disc
    QVERIFY(sameColour(view.layers[2].line, colours.accent, 1));    // the circle
    QCOMPARE(view.layers[2].width, 2.0);
    for (std::size_t i = 0; i < 3; ++i) {
        QVERIFY(sameColour(view.layers[3 + i].line, colours.axes[i].strong, 1));
        QCOMPARE(view.layers[3 + i].width, 2.0);
    }
    // Straight at the face: X and Y lie across the view; from beside it, the normal does.
    const auto middle = sketch.place.origin;
    const auto turned = [&](const Vec3 &towards) {
        const auto d = normalized(towards);
        on.view.setCamera({middle, std::atan2(d.x, -d.y) * 57.29577951308232, std::asin(std::clamp(d.z, -1.0, 1.0)) * 57.29577951308232, 300, false});
    };
    turned(sketch.place.normal);
    auto shown = on.shownOf(on.side);
    QVERIFY2(same(on.onScreen(shown.origin, shown.tips[0]), 40, 0.05), qPrintable(QString::number(on.onScreen(shown.origin, shown.tips[0]))));
    QVERIFY(same(on.onScreen(shown.origin, shown.tips[1]), 40, 0.05));
    QVERIFY(same(normalized(shown.tips[2] - shown.origin), sketch.place.normal));
    const auto picture = on.view.capture();
    const double pixels = double(picture.width()) / on.view.width();
    const auto pixelOf = [&](const Vec3 &point) { return on.seen(point) * pixels; };
    QVERIFY(hasColour(picture, pixelOf(shown.origin + (shown.tips[0] - shown.origin) * 0.5), colours.axes[0].strong, 2, 40));
    QVERIFY(hasColour(picture, pixelOf(shown.origin + (shown.tips[1] - shown.origin) * 0.5), colours.axes[1].strong, 2, 40));
    turned(sketch.place.x);
    shown = on.shownOf(on.side);
    QVERIFY(same(on.onScreen(shown.origin, shown.tips[2]), 40, 0.05));

    // A positive extrude goes the way the blue arrow points.
    const auto regions = QJsonDocument::fromJson(on.project.query(u"sketch"_s, R"({"sketch":")" + on.side.toUtf8() + R"("})").value_or("")).object()["regions"_L1].toArray();
    QVERIFY(!regions.isEmpty());
    const auto before = *on.view.scene().bounds();
    QVERIFY2(runCommand(on.project, "add_extrude", R"({"part":"part-1","sketch":")" + on.side.toUtf8() + R"(","regions":[")" +
                                                       regions[0]["name"_L1].toString().toUtf8() + R"("],"distance":10})"),
             qPrintable(on.project.problem()));
    QVERIFY(rebuilt(on.project));
    QTRY_VERIFY(on.view.scene().bounds()->high - on.view.scene().bounds()->low != before.high - before.low);
    const auto after = *on.view.scene().bounds();
    const auto grown = (after.high - before.high) + (after.low - before.low);
    QVERIFY(same(normalized(grown), sketch.place.normal, 1e-6));
}

// R-SKT-047 TC-4
void ViewportSketchPlaceTest::hiddenIsDashed() {
    Placed on;
    on.clickRow(on.parts(), on.top);
    const auto colours = viewColours(on.view.palette());
    const auto view = on.layers();
    // A line closes no shape, so there is no layer of fills.
    QCOMPARE(view.layers.size(), SketchInPlace::LAYERS_EACH - 1);
    const std::size_t hidden = view.layers.size() - 5;
    for (std::size_t i = 0; i < view.layers.size(); ++i)
        QCOMPARE(view.layers[i].over, i >= hidden);
    for (std::size_t i = hidden; i < view.layers.size(); ++i)
        QCOMPARE(view.layers[i].line.alpha, 0.5F);
    QVERIFY(sameColour(view.layers[hidden].line, colours.planeEdge, 0.5F));
    QVERIFY(sameColour(view.layers[hidden + 1].line, colours.accent, 0.5F));

    // From the front, a little from above: the line runs through the box, which hides its middle. Against the same view without it:
    // outside the box the line is there in full, inside it shows in dashes, some of its length changed and some not.
    const auto bounds = *on.view.scene().bounds();
    const auto middle = (bounds.low + bounds.high) * 0.5;
    on.view.setCamera({{middle.x, middle.y, 0}, 0, 15, 260, false});
    const auto with = on.view.capture();
    on.window.selection().set({});
    const auto without = on.view.capture();
    const double pixels = double(with.width()) / on.view.width();
    const auto sample = [&](double from, double to) {
        int full = 0, changed = 0, same = 0;
        for (double x = from; x <= to; x += 0.25) {
            const auto at = (on.seen({x, middle.y, 0}) * pixels).toPoint();
            if (hasColour(with, at, colours.accent, 1, 30))
                ++full;
            else if (difference(with.pixel(at), without.pixel(at)) > 6)
                ++changed;
            else
                ++same;
        }
        return std::array{full, changed, same};
    };
    const auto said = [](const std::array<int, 3> &counts) { return u"%1 %2 %3"_s.arg(counts[0]).arg(counts[1]).arg(counts[2]); };
    const auto outside = sample(bounds.low.x - 50, bounds.low.x - 10);
    QVERIFY2(outside[1] == 0 && outside[2] == 0, qPrintable(said(outside)));
    const auto inside = sample(bounds.low.x + 10, bounds.high.x - 10);
    QVERIFY2(inside[0] == 0 && inside[1] > 0 && inside[2] > 0, qPrintable(said(inside)));
}

// R-SKT-047 TC-5
void ViewportSketchPlaceTest::theLabel() {
    Placed on;
    on.clickRow(on.parts(), on.side);
    const auto sketch = on.sketch(on.side);
    QVERIFY(!sketch.faceWords.isEmpty());
    const auto expected = u"%1 · on %2 of Extrude 1"_s.arg(sketch.name, sketch.faceWords);
    const auto &shown = on.shownOf(on.side);
    QCOMPARE(shown.label, expected);
    // Under the corner that is lowest in the view.
    double lowest = -1e9;
    QPointF corner;
    for (const auto &c : shown.corners)
        if (const auto at = on.seen(c); at.y() > lowest) {
            lowest = at.y();
            corner = at;
        }
    QVERIFY2(std::abs(shown.labelPlace.center().x() - corner.x()) <= 1 && shown.labelPlace.top() > corner.y() && shown.labelPlace.top() - corner.y() <= 5,
             qPrintable(u"%1 %2 / %3 %4"_s.arg(shown.labelPlace.center().x()).arg(shown.labelPlace.top()).arg(corner.x()).arg(corner.y())));
    QTRY_VERIFY(on.view.findChild<QLabel *>(u"SCR-MODEL-01.E7"_s) && on.view.findChild<QLabel *>(u"SCR-MODEL-01.E7"_s)->isVisible());
    QCOMPARE(on.view.findChild<QLabel *>(u"SCR-MODEL-01.E7"_s)->accessibleName(), expected);
    on.clickRow(on.parts(), on.empty);
    QCOMPARE(on.shownOf(on.empty).label, u"%1 · on Front plane"_s.arg(on.name(on.empty)));

    Opened lost("");
    QVERIFY(loseTheFace(lost.project));
    QVERIFY(rebuilt(lost.project));
    const auto broken = readSketch(lost.project, u"sketch-1"_s);
    QVERIFY(broken && broken->lostFace);
    lost.window.selection().set({{"sketch-1", Kind::body, 0}});
    QTRY_COMPARE(lost.selected().size(), std::size_t(1));
    lost.view.capture();
    auto &layer = *lost.view.findChild<SketchInPlace *>();
    QCOMPARE(layer.shown().size(), std::size_t(1));
    QCOMPARE(layer.shown()[0].label, u"%1 · lost its face"_s.arg(broken->name));
    QVERIFY(same(layer.shown()[0].origin, broken->place.origin)); // where it last lay
}

// R-SKT-047 TC-6, SCR-MODEL-01.I4 and I5: a click on the drawing is not on empty space.
void ViewportSketchPlaceTest::clickTheDrawing() {
    Placed on;
    const auto side = on.sketch(on.side);
    const auto bounds = *on.view.scene().bounds();
    const auto middle = (bounds.low + bounds.high) * 0.5;
    // From in front of the side face, a little from above and beside it, so that the face, the Top plane and space beside the box show.
    const auto towards = normalized(side.place.normal + Vec3{0, 0, 0.7} + side.place.x * 0.5);
    on.view.setCamera({middle, std::atan2(towards.x, -towards.y) * 57.29577951308232, std::asin(std::clamp(towards.z, -1.0, 1.0)) * 57.29577951308232, 300, false});
    const auto camera = on.view.camera();
    const auto colours = viewColours(on.view.palette());
    const auto onCircle = on.seen(side.place.at({15, 0}));
    const auto inCircle = on.seen(side.place.at({0, -6}));

    on.clickRow(on.parts(), on.side);
    QCOMPARE(on.drawn(), QStringList{on.side});
    // Resting on the circle lights its curve, at once; beside the drawing it does not.
    on.move(onCircle);
    auto view = on.layers();
    QVERIFY(sameColour(view.layers[2].line, colours.hoverEdge, 1));
    QCOMPARE(view.layers[2].width, 3.0);
    QVERIFY(!view.hovered);
    on.move({8, 8});
    view = on.layers();
    QVERIFY(sameColour(view.layers[2].line, colours.accent, 1));
    QCOMPARE(view.layers[2].width, 2.0);

    on.click(onCircle);
    QCOMPARE(on.selectedIds(), QStringList{on.side});
    QCOMPARE(on.drawn(), QStringList{on.side});
    on.click(inCircle); // its filled region, on the face it lies on
    QCOMPARE(on.selectedIds(), QStringList{on.side});
    QCOMPARE(on.drawn(), QStringList{on.side});
    on.click(on.shownOf(on.side).labelPlace.center());
    QCOMPARE(on.selectedIds(), QStringList{on.side});
    QCOMPARE(on.drawn(), QStringList{on.side});

    // The rectangle of the sketch on the Top plane: beside the box it keeps the sketch; inside the box, a face of it is in front.
    on.clickRow(on.parts(), on.top);
    QCOMPARE(on.drawn(), QStringList{on.top});
    auto beside = on.seen({bounds.high.x + 30, middle.y + 20, 0});
    if (on.view.scene().pick(on.view.camera(), on.size(), {beside.x(), beside.y()})) // the box is behind it there
        beside = on.seen({bounds.low.x - 30, middle.y + 20, 0});
    QVERIFY(!on.view.scene().pick(on.view.camera(), on.size(), {beside.x(), beside.y()}));
    on.click(beside);
    QCOMPARE(on.selectedIds(), QStringList{on.top});
    QCOMPARE(on.drawn(), QStringList{on.top});
    on.click(on.seen(side.place.origin + side.place.x * -35 + Vec3{0, 0, 10})); // the rectangle of Sketch 3 lies behind the side face there
    QCOMPARE(on.selected().size(), std::size_t(1));
    QCOMPARE(on.selected()[0].kind, Kind::face);
    QVERIFY(on.drawn().isEmpty());
    on.clickRow(on.parts(), on.top);
    on.click(on.seen({middle.x, middle.y, 0})); // the line where the box hides it: the box is found first
    QCOMPARE(on.selected().size(), std::size_t(1));
    QVERIFY(on.selected()[0].kind != Kind::body);

    on.clickRow(on.parts(), on.side);
    on.click(onCircle, Qt::ShiftModifier);
    QVERIFY(on.selected().empty());
    QVERIFY(on.drawn().isEmpty());

    on.clickRow(on.parts(), on.side);
    QCOMPARE(on.drawn(), QStringList{on.side});
    QVERIFY(sameCamera(on.view.camera(), camera));
    on.doubleClick(onCircle);
    QTRY_VERIFY(on.mode().sketch());
    QCOMPARE(on.mode().sketch()->id, on.side);
    QVERIFY(on.drawn().isEmpty());
    on.mode().finish();
    QTRY_VERIFY(!on.mode().sketch());
    on.view.setCamera(camera);

    on.clickRow(on.parts(), on.top);
    QCOMPARE(on.drawn(), QStringList{on.top});
    const QPointF nothing(8, on.view.height() - 8);
    QVERIFY(!on.view.scene().pick(on.view.camera(), on.size(), {nothing.x(), nothing.y()}));
    on.click(nothing); // empty space keeps it (#257)
    QCOMPARE(on.selectedIds(), QStringList{on.top});
    QCOMPARE(on.drawn(), QStringList{on.top});
    QVERIFY(sameCamera(on.view.camera(), camera));
}

// R-SKT-047 TC-8, SCR-MODEL-01.I4 (#257): a click where no part is keeps a selected sketch; only another pick, Shift+click on it, Esc or the
// lists change it.
void ViewportSketchPlaceTest::emptySpaceKeepsIt() {
    Placed on;
    const auto camera = on.view.camera();
    const QPointF nothing(8, 8);
    QVERIFY(!on.view.scene().pick(on.view.camera(), on.size(), {nothing.x(), nothing.y()}));
    QVERIFY(on.inPlace().drawingAt(nothing).isEmpty());
    const auto bounds = *on.view.scene().bounds();
    const QPointF onTheBox = on.seen((bounds.low + bounds.high) * 0.5);
    QVERIFY(on.view.scene().pick(on.view.camera(), on.size(), {onTheBox.x(), onTheBox.y()}));

    on.clickRow(on.parts(), on.side);
    for (const auto keys : {Qt::KeyboardModifiers{}, Qt::KeyboardModifiers{Qt::ShiftModifier}}) {
        on.click(nothing, keys);
        QCOMPARE(on.selectedIds(), QStringList{on.side});
        QCOMPARE(on.drawn(), QStringList{on.side});
        QTRY_VERIFY(on.view.findChild<QLabel *>(u"SCR-MODEL-01.E7"_s) && on.view.findChild<QLabel *>(u"SCR-MODEL-01.E7"_s)->isVisible());
    }
    on.clickRow(on.cards(), on.top, Qt::ShiftModifier); // two sketches stay too
    on.click(nothing);
    QCOMPARE(on.selectedIds(), (QStringList{on.side, on.top}));
    QCOMPARE(on.drawn(), (QStringList{on.side, on.top}));

    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_Escape); // Esc selects nothing
    QVERIFY(on.selected().empty());
    QVERIFY(on.drawn().isEmpty());

    on.clickRow(on.parts(), on.side);
    on.click(onTheBox); // a part takes the place of the sketch
    QCOMPARE(on.selected().size(), std::size_t(1));
    QVERIFY(on.selectedIds() != QStringList{on.side});
    QVERIFY(on.drawn().isEmpty());
    on.click(nothing); // with no sketch selected, empty space selects nothing as before
    QVERIFY(on.selected().empty());

    on.clickRow(on.parts(), on.side);
    on.clickRow(on.parts(), on.top); // the lists change it
    QCOMPARE(on.drawn(), QStringList{on.top});
    QVERIFY(sameCamera(on.view.camera(), camera));
}

// R-SKT-047 TC-9, SCR-MODEL-01.I4 (#251): a box that encloses no part keeps a selected sketch, wherever it is drawn; one that encloses parts
// selects them instead.
void ViewportSketchPlaceTest::aBoxKeepsIt() {
    Placed on;
    on.clickRow(on.parts(), on.side);
    const auto label = on.shownOf(on.side).labelPlace;
    QVERIFY(!label.isEmpty());
    const struct {
        QPointF from, to;
        const char *what;
    } boxes[] = {{label.topLeft() + QPointF(2, 2), label.bottomRight() - QPointF(2, 2), "within the label"},
                 {{60, 60}, {8, 8}, "on empty space, from the right"},
                 {{8, 8}, {60, 60}, "on empty space"}};
    for (const auto &box : boxes) {
        on.drag(Qt::LeftButton, box.from, box.to, Qt::ShiftModifier);
        QVERIFY2(on.selectedIds() == QStringList{on.side}, box.what);
        QVERIFY2(on.drawn() == QStringList{on.side}, box.what);
    }

    on.drag(Qt::LeftButton, {4, 4}, {double(on.view.width() - 4), double(on.view.height() - 4)}, Qt::ShiftModifier); // the whole box
    QVERIFY(!on.selected().empty());
    QVERIFY(!on.selectedIds().contains(on.side));
    QVERIFY(on.drawn().isEmpty());
    on.drag(Qt::LeftButton, {8, 8}, {60, 60}, Qt::ShiftModifier); // with no sketch selected, a box of nothing selects nothing as before
    QVERIFY(on.selected().empty());
}

// R-SKT-047 TC-10, SCR-MODEL-01 I4 (#256): leaving a sketch by Finish sketch, Esc or another workspace keeps that sketch selected in the tree and the
// Sketches tab and drawn in place, not the first sketch; for one that was opened again and for a new one.
void ViewportSketchPlaceTest::theEditedSketchStaysSelected() {
    Placed on;
    const auto kept = [&](const QString &id) {
        QCOMPARE(on.selectedIds(), QStringList{id});
        QCOMPARE(on.drawn(), QStringList{id});
        QVERIFY(on.row(on.parts(), id) && on.row(on.parts(), id)->isSelected());
        QVERIFY(on.row(on.cards(), id) && on.row(on.cards(), id)->isSelected());
        QVERIFY(!on.row(on.cards(), on.side)->isSelected());
    };
    auto &frame = *on.window.findChild<WorkspaceFrame *>();
    const auto reopen = [&](QTreeWidget &list) {
        on.clickRow(list, on.top);
        list.setCurrentItem(on.row(list, on.top), 0, QItemSelectionModel::NoUpdate);
        QTest::keyClick(&list, Qt::Key_Return);
        QTRY_VERIFY(on.mode().sketch());
        QCOMPARE(on.mode().sketch()->id, on.top);
    };
    // Finish sketch, from the tree and from the Sketches tab.
    for (auto *list : {&on.parts(), &on.cards()}) {
        reopen(*list);
        on.mode().finish();
        QTRY_VERIFY(!on.mode().sketch());
        kept(on.top);
    }
    // Esc with nothing selected in the sketch.
    reopen(on.cards());
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_Escape);
    QTRY_VERIFY(!on.mode().sketch());
    kept(on.top);
    // Another workspace and back.
    reopen(on.parts());
    frame.setWorkspace(WorkspaceFrame::Drawing);
    QTRY_VERIFY(!on.mode().sketch());
    frame.setWorkspace(WorkspaceFrame::Model);
    kept(on.top);
    // A new sketch, the last one.
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_Escape); // nothing selected, so Sketch waits for a plane
    QVERIFY(on.selected().empty());
    QTest::keyClick(&on.view, Qt::Key_S);
    QTRY_VERIFY(on.mode().isPicking());
    on.mode().placement()->choosePlane(u"right"_s);
    QTRY_VERIFY(on.mode().sketch());
    const auto made = on.mode().sketch()->id;
    QVERIFY(made != on.side && made != on.top && made != on.empty);
    QVERIFY(runCommand(on.project, "draw_shape", R"({"feature":")" + made.toUtf8() +
                                                     R"(","shape":"circle","points":[[0,0],[10,0]],"values":[],"automatic":true,"reach":0.5})"));
    on.mode().finish();
    QTRY_VERIFY(!on.mode().sketch());
    kept(made);
}

QTEST_MAIN(ViewportSketchPlaceTest)
#include "viewport_sketch_place_test.moc"
