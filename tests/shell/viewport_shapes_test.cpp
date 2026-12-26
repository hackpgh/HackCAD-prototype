// The shape of a library part in the open sketch: chosen in its details or where its card is dropped, placed with the pointer, added as
// lines or shown as a reference (R-LIB-019 TC-1 to TC-3; F-SKT-13; SCR-LIB-01 E9, S6, I5; DLG-SKETCH-05 E3, S3, I3; UC-SKETCH-11).
#include "cutting_job.h"
#include "library_details.h"
#include "library_drag.h"
#include "library_rail.h"
#include "overlay_card.h"
#include "overlay_panel.h"
#include "plane_sketch_fixture.h"
#include "sketch_overlays.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QMimeData>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>

namespace {

QJsonObject builtin(const QString &id) {
    QFile file(u"" HACKCAD_DATA "/library/%1.json"_s.arg(id));
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

bool writeFile(const QString &profile, const QJsonObject &part) {
    if (!QDir(profile).mkpath(u"library"_s))
        return false;
    QFile file(QDir(profile).filePath(u"library/%1.json"_s.arg(part["id"_L1].toString())));
    return file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(part).toJson()) > 0;
}

// The NEMA 17 motor under another ID, as a part that only this member has.
QJsonObject ownMotor() {
    auto part = builtin(u"stepper-motor-nema-17"_s);
    part[u"id"_s] = u"own-motor"_s;
    part[u"name"_s] = u"Own motor"_s;
    return part;
}

// A disc so thin that it has an outline from the top alone.
QJsonObject thinDisc() {
    auto part = builtin(u"disc-magnet"_s);
    part[u"id"_s] = u"thin-disc"_s;
    part[u"name"_s] = u"Thin disc"_s;
    auto body = part[u"part"_s].toObject();
    auto steps = body[u"features"_s].toArray();
    for (qsizetype i = 0; i < steps.size(); ++i)
        if (auto step = steps[i].toObject(); step["type"_L1].toString() == "extrude"_L1) {
            step.remove("formulas"_L1);
            auto params = step[u"params"_s].toObject();
            params[u"distance"_s] = 0.005;
            step[u"params"_s] = params;
            steps[i] = step;
        }
    body[u"features"_s] = steps;
    part[u"part"_s] = body;
    return part;
}

struct WithShapes : OnAPlane {
    explicit WithShapes(const QList<QJsonObject> &own = {}) {
        [&] {
            for (const auto &part : own)
                QVERIFY(writeFile(profile.path(), part));
            settings.setProfileFolder(profile.path());
            rail().readLibrary();
            QVERIFY(QTest::qWaitFor([this] { return !rail().isReading(); }, 20000));
            QVERIFY(rail().parts());
        }();
    }
    QTemporaryDir profile;

    // The picture of the view, with the shape at the pointer and what the question shows.
    render::View layers() {
        auto drawn = OnAPlane::layers();
        const auto colours = viewColours(view.palette());
        mode().overlays().draw(drawn, colours);
        mode().shapes().draw(drawn, colours);
        return drawn;
    }
    LibraryRail &rail() { return *window.findChild<LibraryRail *>(); }
    LibraryDetails &details() { return *window.findChild<LibraryDetails *>(u"SCR-LIB-01.E4"_s); }
    OverlayCard &card() { return mode().overlays().card(); }
    template <typename Widget> static Widget *in(const QWidget &where, const QString &name) { return where.findChild<Widget *>(name); }

    /** The step that Undo would take back; its command's own ID tells one from another. */
    QString step() const {
        const auto &undo = project.undoStep();
        return undo ? undo->command + undo->name : QString();
    }

    // Double-clicks the card of a part, as I5 has it, and waits until its shapes are known.
    void openDetails(const QString &part, const QString &size) {
        auto *search = window.findChild<QLineEdit *>(u"SCR-LIB-01.E1"_s);
        search->setText(rail().parts()->part(part)->name);
        auto *cards = window.findChild<QListWidget *>(u"SCR-LIB-01.E3"_s);
        QListWidgetItem *found = nullptr;
        for (int i = 0; i < cards->count(); ++i)
            if (cards->item(i)->data(Qt::UserRole).toString() == part)
                found = cards->item(i);
        QVERIFY(found);
        emit cards->itemActivated(found);
        QCOMPARE(details().part(), part);
        if (!size.isEmpty())
            in<QComboBox>(details(), {})->setCurrentText(size);
        QVERIFY(ready(details()));
    }
    static QAbstractButton *side(const QWidget &where, const char *name) { return in<QAbstractButton>(where, QString::fromLatin1(name)); }
    // Whether the sides are there and one of them can be chosen, within 20 seconds.
    static bool ready(const QWidget &where) {
        return QTest::qWaitFor(
            [&] {
                const auto *top = side(where, "seenTop"), *front = side(where, "seenFront"), *from = side(where, "seenSide");
                return top && front && from && (top->isEnabled() || front->isEnabled() || from->isEnabled());
            },
            20000);
    }
    void choose(const char *button) {
        auto *found = side(details(), button);
        QVERIFY(found);
        QVERIFY(found->isVisibleTo(&window));
        QTRY_VERIFY(found->isEnabled());
        found->click();
        QApplication::processEvents();
    }
    bool drop(const QString &part, const QPointF &at) {
        const auto *known = rail().parts()->part(part);
        const std::unique_ptr<QMimeData> data(LibraryDrag::dragData({.part = part, .size = known->shownSize, .mode = known->mode, .settings = {}}));
        QDragEnterEvent enter(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
        QApplication::sendEvent(&view, &enter);
        QDropEvent let(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
        if (enter.isAccepted())
            QApplication::sendEvent(&view, &let);
        return enter.isAccepted() && let.isAccepted();
    }
    QJsonObject asks(const QString &name, const QByteArray &args = {}) {
        return QJsonDocument::fromJson(project.query(name, args).value_or(QByteArray())).object();
    }
    QJsonObject read() { return asks(u"sketch"_s, asked()); }
    QJsonArray overlays() { return read()["overlays"_L1].toArray(); }
    // The shapes of the references, or those that are the sketch's own.
    QJsonArray lines(bool ofReferences) {
        QJsonArray found;
        for (const auto &one : read()["entities"_L1].toArray())
            if (one.toObject().contains("overlay"_L1) == ofReferences)
                found.append(one);
        return found;
    }
    qsizetype inserted() { return asks(u"inserted_parts"_s)["parts"_L1].toArray().size(); }
    // The corners of the shapes that are not construction.
    std::vector<Vec2> corners() {
        std::vector<Vec2> found;
        for (const auto &line : shapes(u"line"_s))
            for (const auto *end : {"start", "end"})
                if (const auto one = point(line[QLatin1StringView(end)]); std::ranges::none_of(found, [&](const Vec2 &other) { return apart(one, other) < 1e-6; }))
                    found.push_back(one);
        return found;
    }
    static Vec2 middleOf(const std::vector<Vec2> &points) {
        Vec2 low{1e9, 1e9}, high{-1e9, -1e9};
        for (const auto &one : points) {
            low = {std::min(low.x, one.x), std::min(low.y, one.y)};
            high = {std::max(high.x, one.x), std::max(high.y, one.y)};
        }
        return (low + high) * 0.5;
    }
    static Vec2 sizeOf(const std::vector<Vec2> &points) {
        const auto middle = middleOf(points);
        double x = 0, y = 0;
        for (const auto &one : points) {
            x = std::max(x, 2 * std::abs(one.x - middle.x));
            y = std::max(y, 2 * std::abs(one.y - middle.y));
        }
        return {x, y};
    }
    double volume() {
        double sum = 0;
        for (const auto &[id, body] : view.bodies().bodies())
            for (std::size_t i = 0; i + 2 < body->triangles.size(); i += 3) {
                const auto corner = [&](std::size_t n) {
                    const auto &p = body->vertices[body->triangles[n]].position;
                    return Vec3{p[0], p[1], p[2]};
                };
                sum += dot(corner(i), cross(corner(i + 1), corner(i + 2))) / 6;
            }
        return sum;
    }
    // Cuts the only region of a sketch out of the box, from its face down.
    void cut(const QByteArray &sketch, double depth) {
        const auto regions = asks(u"sketch"_s, R"({"sketch":")" + sketch + R"("})")["regions"_L1].toArray();
        QCOMPARE(regions.size(), 1);
        QVERIFY2(runCommand(project, "add_extrude",
                            R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" + regions[0]["name"_L1].toString().toUtf8() +
                                R"("],"operation":"cut","body":"extrude-1","reverse":true,"distance":)" + QByteArray::number(depth) + "}"),
                 qPrintable(project.problem()));
        QVERIFY(rebuilt(project));
    }
};

} // namespace

class ViewportShapesTest : public QObject {
    Q_OBJECT

private slots:
    void aNutPocket();
    void aNutStanding();
    void aMotorIsDropped();
    void toAPoint();
    void aMotorWithItsHoles();
    void aSideWithoutAShape();
    void nothingOfTheModel();
    void withTheKeysAlone();
};

// R-LIB-019 TC-1 (C1, C3, C4, C7 to C9); F-SKT-13 AC1, AC3, AC6, AC7; SCR-LIB-01 E9, S6, I5
void ViewportShapesTest::aNutPocket() {
    WithShapes on;
    on.box();
    on.sketchOn(TOP_FACE, "");
    const auto full = on.volume();
    const auto parts = on.project.parts().size();
    on.openDetails(u"hex-nut-metric"_s, u"M3"_s);
    // The sides and the two uses are in the place of the insert choice.
    const auto &details = on.details();
    auto *shape = on.in<QWidget>(details, u"SCR-LIB-01.E9"_s);
    QVERIFY(shape && shape->isVisibleTo(&details));
    QVERIFY(!on.in<QWidget>(details, u"SCR-LIB-02.E3"_s)->isVisibleTo(&details));
    QVERIFY(!on.in<QWidget>(details, u"libraryInsert"_s)->isVisibleTo(&details));
    QVERIFY(!on.in<QCheckBox>(details, u"innerEdges"_s)->isChecked()); // the outer outline, unless asked
    for (const auto *name : {"seenTop", "seenFront", "seenSide"})
        QVERIFY(!on.side(details, name)->icon().isNull());

    on.choose("seenTop");
    const auto before = on.step();
    const auto layers = on.layers().layers.size();
    on.choose("addShape");
    QVERIFY2(on.hint().contains(u"Hex nut (metric) M3"_s) && on.hint().contains(u"Esc"_s), qPrintable(on.hint()));
    on.move(on.at(4, 4));
    QVERIFY(on.layers().layers.size() > layers); // the shape at the pointer
    QCOMPARE(on.step(), before);     // and nothing in the sketch yet
    QVERIFY(on.shapes(u"line"_s).isEmpty());
    on.pick(10, 5);

    QCOMPARE(on.shapes(u"line"_s).size(), 6);
    QCOMPARE(on.shapes(u"circle"_s, true).size(), 1);
    const auto corners = on.corners();
    QCOMPARE(corners.size(), std::size_t(6));
    QVERIFY(apart(on.middleOf(corners), {10, 5}) < 1e-6);
    for (const auto &corner : corners)
        QVERIFY(std::abs(apart(corner, {10, 5}) - 5.5 / std::sqrt(3)) < 1e-6);
    QCOMPARE(on.read()["regions"_L1].toArray().size(), 1);
    const QJsonObject side{{u"feature"_s, on.sketch().id}, {u"entities"_s, QJsonArray{on.shapes(u"line"_s)[0]["id"_L1]}}};
    QCOMPARE(on.asks(u"sketch_polygon"_s, QJsonDocument(side).toJson())["sides"_L1].toInt(), 6); // still a hexagon to its panel
    QCOMPARE(on.state(), u"free"_s); // in its place and its angle; that nothing else is free, side_shape_test counts
    QVERIFY(on.rules().contains(u"diameter"_s) || on.rules().contains(u"distance"_s));
    // It is still M3, seen from the top, for the next one.
    QCOMPARE(details.size(), u"M3"_s);
    QVERIFY(on.side(details, "seenTop")->isChecked());
    // Shaded as a region: a fill lies where the nut is.
    const auto drawn = on.layers();
    QVERIFY(std::ranges::any_of(drawn.layers, [](const auto &layer) { return layer.fill.alpha > 0 && !layer.body->triangles.empty(); }));

    const auto sketch = on.sketch().id.toUtf8();
    on.mode().finish();
    on.cut(sketch, 2.4);
    QTRY_VERIFY(std::abs(full - on.volume() - 5.5 * 5.5 * std::sqrt(3) / 2 * 2.4) < 0.01);
    QCOMPARE(on.project.parts().size(), parts);
    QCOMPARE(on.inserted(), 0);

    on.project.undo(); // the pocket
    on.mode().open(QString::fromUtf8(sketch));
    QCOMPARE(on.shapes(u"line"_s).size(), 6);
    on.project.undo(); // the shape, whole
    QVERIFY(on.shapes(u"line"_s).isEmpty());
    QVERIFY(on.shapes(u"circle"_s, true).isEmpty());
    QCOMPARE(on.step(), before);
}

// F-SKT-13 AC2: a slot for a nut that stands is as high as the nut is thick
void ViewportShapesTest::aNutStanding() {
    WithShapes on;
    on.openDetails(u"hex-nut-metric"_s, u"M3"_s);
    on.choose("seenSide");
    on.choose("addShape");
    on.pick(10, 5);
    const auto size = on.sizeOf(on.corners());
    QVERIFY2(std::abs(size.y - 2.4) < 1e-6, qPrintable(QString::number(size.y)));
    QVERIFY(std::abs(size.x - 5.5) < 1e-6 || std::abs(size.x - 11 / std::sqrt(3)) < 1e-6);
    QCOMPARE(on.read()["regions"_L1].toArray().size() >= 1, true);
    // The next part opens as it was left while the sketch is open, and as the library shows it in another sketch (C9).
    on.openDetails(u"flat-washer-metric"_s, {});
    QVERIFY(on.side(on.details(), "seenTop")->isChecked());
    on.openDetails(u"hex-nut-metric"_s, {});
    QCOMPARE(on.details().size(), u"M3"_s);
    QVERIFY(on.side(on.details(), "seenSide")->isChecked());
    on.openWith({});
    on.openDetails(u"hex-nut-metric"_s, {});
    QCOMPARE(on.details().size(), on.rail().parts()->part(u"hex-nut-metric"_s)->shownSize);
    QVERIFY(on.side(on.details(), "seenTop")->isChecked());
    // Without a sketch the details insert again (S6).
    on.mode().finish();
    QTRY_VERIFY(on.in<QWidget>(on.details(), u"SCR-LIB-02.E3"_s)->isVisibleTo(&on.details()));
    QVERIFY(!on.in<QWidget>(on.details(), u"SCR-LIB-01.E9"_s)->isVisibleTo(&on.details()));
}

// R-LIB-019 TC-2 (C2, C5 to C7, C10); F-SKT-13 AC5; DLG-SKETCH-05 E3, S3, I3
void ViewportShapesTest::aMotorIsDropped() {
    WithShapes on({ownMotor()});
    on.openWith(R"({"id":"line-1","kind":"line","start":[-30,-20],"end":[30,-20]})");
    const auto parts = on.project.parts().size();
    const auto before = on.step();
    QVERIFY(on.drop(u"own-motor"_s, on.at(-20, 10)));
    QVERIFY(on.card().isVisible());
    auto *sides = on.in<QWidget>(on.card(), u"DLG-SKETCH-05.E3"_s);
    QVERIFY(sides && sides->isVisible());
    QVERIFY(sides->mapTo(&on.card(), QPoint(0, sides->height())).y() <= on.card().button(OverlayUse::add)->y()); // above the two choices
    QVERIFY(on.in<QLabel>(on.card(), u"overlayQuestion"_s)->text().contains(u"Own motor"_s));
    QVERIFY(on.ready(on.card()));
    QCOMPARE(on.step(), before); // nothing is added by the drop
    QCOMPARE(on.project.parts().size(), parts);
    QCOMPARE(on.read()["entities"_L1].toArray().size(), 1);

    // Esc and a click elsewhere leave the question without a change.
    on.press(Qt::Key_Escape);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.mode().sketch());
    QVERIFY(on.drop(u"own-motor"_s, on.at(-20, 10)));
    QVERIFY(on.ready(on.card()));
    on.pick(30, 20);
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.step(), before);

    QVERIFY(on.drop(u"own-motor"_s, on.at(-20, 10)));
    QVERIFY(on.ready(on.card()));
    QVERIFY(on.side(on.card(), "seenTop")->isChecked());
    const auto pictures = [&] {
        QList<QImage> found;
        for (const auto use : {OverlayUse::add, OverlayUse::reference})
            for (const auto *label : on.card().button(use)->findChildren<QLabel *>())
                if (!label->pixmap().isNull())
                    found << label->pixmap().toImage();
        return found;
    };
    const auto outer = pictures();
    QCOMPARE(outer.size(), 2);
    on.in<QCheckBox>(on.card(), u"innerEdges"_s)->click();
    QTRY_VERIFY(pictures()[0] != outer[0] && pictures()[1] != outer[1]); // both change with the tick
    // Where the view is low the pictures of the choices give way, so that their names stay; the sides picture the shape.
    const auto high = on.view.size();
    const auto needs = on.card().height();
    on.view.resize(high.width(), needs);
    QCoreApplication::processEvents();
    QVERIFY(on.card().height() < needs && on.card().geometry().bottom() < on.view.height());
    for (const auto use : {OverlayUse::add, OverlayUse::reference})
        for (const auto *label : on.card().button(use)->findChildren<QLabel *>())
            QCOMPARE(label->isVisible(), label->pixmap().isNull());
    on.view.resize(high.width(), needs * 2);
    QCoreApplication::processEvents();
    QCOMPARE(on.card().height(), needs);
    on.view.resize(high);
    // The pointer on a choice shows it where it was dropped.
    const QSignalSpy said(&on.mode().overlays(), &SketchOverlays::said);
    const auto layers = on.layers().layers.size();
    QEnterEvent enter({5, 5}, {5, 5}, on.card().button(OverlayUse::reference)->mapToGlobal(QPointF(5, 5)));
    QApplication::sendEvent(on.card().button(OverlayUse::reference), &enter);
    QVERIFY(on.layers().layers.size() > layers);
    on.card().button(OverlayUse::reference)->click();
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.step(), before); // it is on the pointer, from the point of the drop
    on.press(Qt::Key_Return);
    QCOMPARE(said.count(), 0); // the focus that leaves the closing card asks for nothing
    const auto placed = on.overlays();
    QCOMPARE(placed.size(), 1);
    QCOMPARE(placed[0]["name"_L1].toString(), u"Own motor 47 mm long, top"_s);
    QVERIFY(apart(point(placed[0]["shift"_L1]), {-20, 10}) < 1e-6);
    QCOMPARE(placed[0]["part"_L1]["inner"_L1].toBool(), true);
    QVERIFY(on.read()["regions"_L1].toArray().isEmpty());
    QCOMPARE(on.lines(false).size(), 1);
    auto *panel = on.window.findChild<OverlayPanel *>();
    const auto listed = [&] {
        const auto labels = panel->findChildren<QLabel *>();
        return std::ranges::any_of(labels, [](const auto *label) { return label->text().contains(u"Own motor 47 mm long, top"_s); });
    };
    QTRY_VERIFY(listed());
    // It is linked to nothing, and the view status says so.
    const auto *source = on.window.findChild<QLabel *>(u"referenceSource"_s);
    QVERIFY(source);
    QCOMPARE(source->text(), u"Library part"_s);
    // An export of the sketch for a laser has the line alone.
    const auto request = QJsonDocument(QJsonObject{{u"sketch"_s, on.sketch().id}}).toJson();
    const auto taken = on.project.takeCutting(request);
    QVERIFY(taken);
    const char *report = nullptr;
    QCOMPARE(hc_check_cutting(taken.get(), R"({"kerf":0})", &report), HC_OK);
    QCOMPARE(QJsonDocument::fromJson(report).object()["contours"_L1].toArray().size(), 1);

    // One undo, and it is as before; then again, and saved.
    on.project.undo();
    QCOMPARE(on.overlays().size(), 0);
    on.project.redo();
    QCOMPARE(on.project.parts().size(), parts);
    QCOMPARE(on.inserted(), 0);
    const auto path = on.profile.filePath(u"motor.hackcad"_s);
    QVERIFY2(on.project.save(path), qPrintable(on.project.problem()));
    const auto shown = on.lines(true);
    QVERIFY(!shown.isEmpty());

    // On a computer whose library has no such motor it is still there, as it was.
    WithShapes other;
    QVERIFY(!other.rail().parts()->part(u"own-motor"_s));
    QVERIFY2(other.project.open(path), qPrintable(other.project.problem()));
    QVERIFY(rebuilt(other.project));
    other.mode().open(u"sketch-2"_s);
    const auto opened = other.overlays();
    QCOMPARE(opened.size(), 1);
    QCOMPARE(opened[0]["name"_L1].toString(), u"Own motor 47 mm long, top"_s);
    QCOMPARE(other.lines(true).size(), shown.size());
    QVERIFY(!opened[0]["lost"_L1].toBool());
}

// R-LIB-019 TC-3 (C3): the middle on a point of the sketch, turned and mirrored; Esc places nothing
void ViewportShapesTest::toAPoint() {
    WithShapes on;
    on.openWith(R"({"id":"point-1","kind":"point","position":[20,0]})");
    on.openDetails(u"v-slot-2020"_s, {});
    on.choose("seenTop");
    on.choose("addShape");
    const auto before = on.step();
    on.press(Qt::Key_R);
    on.press(Qt::Key_M);
    on.move(on.at(20, 0) + QPointF(4, 3));
    on.press(Qt::Key_Return);
    QVERIFY(!on.shapes(u"line"_s).isEmpty());
    const auto corners = on.corners();
    QVERIFY(apart(on.middleOf(corners), {20, 0}) < 1e-6);
    QVERIFY(apart(on.sizeOf(corners), {20, 20}) < 1e-6);
    const auto after = on.step();
    QVERIFY(after != before);

    // What R and M do is seen with a shape that is not the same after them: a nut from the side is wider than high.
    on.openDetails(u"hex-nut-metric"_s, u"M3"_s);
    on.choose("seenSide");
    on.choose("addShape");
    on.press(Qt::Key_R);
    on.move(on.at(-40, 0));
    const auto drawn = on.layers().layers.size();
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().sketch()); // Esc left the shape, not the sketch
    QVERIFY(on.layers().layers.size() < drawn);
    QCOMPARE(on.step(), after);
    const auto lines = on.shapes(u"line"_s).size();
    on.choose("addShape");
    on.press(Qt::Key_R);
    on.pick(-40, 0);
    std::vector<Vec2> nut;
    for (const auto &corner : on.corners())
        if (corner.x < -30)
            nut.push_back(corner);
    QVERIFY(on.shapes(u"line"_s).size() > lines);
    QVERIFY(std::abs(on.sizeOf(nut).x - 2.4) < 1e-6);
    QVERIFY(apart(on.middleOf(nut), {-40, 0}) < 1e-6);
}

// F-SKT-13 AC4: a stepper motor from its shaft side, with the boss and its four holes
void ViewportShapesTest::aMotorWithItsHoles() {
    WithShapes on;
    on.openDetails(u"stepper-motor-nema-17"_s, {});
    on.choose("seenTop");
    on.in<QCheckBox>(on.details(), u"innerEdges"_s)->click();
    on.choose("addShape");
    on.pick(0, 0);
    std::multiset<int> diameters; // in hundredths of a millimetre
    std::set<std::pair<int, int>> holes;
    for (const auto &circle : on.shapes(u"circle"_s)) {
        diameters.insert(int(std::lround(circle["radius"_L1].toDouble() * 200)));
        const auto middle = point(circle["center"_L1]);
        if (std::abs(middle.x) > 1)
            holes.insert({int(std::lround(middle.x * 100)), int(std::lround(middle.y * 100))});
    }
    QCOMPARE(diameters.count(2200), std::size_t(1));
    QCOMPARE(holes, (std::set<std::pair<int, int>>{{-1550, -1550}, {-1550, 1550}, {1550, -1550}, {1550, 1550}}));
}

// R-LIB-019 C10: a side without a shape is off and says why; what is chosen before it is known is not used
void ViewportShapesTest::aSideWithoutAShape() {
    WithShapes on({thinDisc()});
    on.openWith({});
    on.openDetails(u"thin-disc"_s, {});
    QVERIFY(on.side(on.details(), "seenTop")->isEnabled());
    for (const auto *name : {"seenFront", "seenSide"}) {
        const auto *off = on.side(on.details(), name);
        QVERIFY(!off->isEnabled());
        QVERIFY2(off->toolTip().contains(u"no closed outline"_s), qPrintable(off->toolTip()));
        QCOMPARE(off->accessibleDescription(), off->toolTip());
    }
    QVERIFY(on.drop(u"thin-disc"_s, on.at(0, 0)));
    QVERIFY(on.ready(on.card()));
    QVERIFY(!on.side(on.card(), "seenFront")->isEnabled());
    QVERIFY(on.side(on.card(), "seenFront")->toolTip().contains(u"no closed outline"_s));
}

// R-SKT-057 with a shape on the pointer: neither the click that places it nor the next one takes anything of the model
void ViewportShapesTest::nothingOfTheModel() {
    WithShapes on;
    on.box();
    on.sketchOn(TOP_FACE, "");
    on.window.selection().clear();
    on.openDetails(u"hex-nut-metric"_s, u"M3"_s);
    on.choose("addShape");
    on.pick(10, 5);
    QCOMPARE(on.shapes(u"line"_s).size(), 6);
    QVERIFY(on.selected().empty());
    on.pick(-20, 10); // beside it, on the face
    QCOMPARE(on.shapes(u"line"_s).size(), 6);
    QVERIFY(on.selected().empty());
    QVERIFY(on.mode().sketch());
}

// All of it with the keys: the shape starts at the middle of the view, and Enter places it there
void ViewportShapesTest::withTheKeysAlone() {
    WithShapes on;
    on.openWith({});
    on.openDetails(u"hex-nut-metric"_s, u"M4"_s);
    auto *add = on.side(on.details(), "addShape");
    QTRY_VERIFY(add->isEnabled());
    add->setFocus();
    QTest::keyClick(add, Qt::Key_Space);
    on.press(Qt::Key_Return);
    QCOMPARE(on.shapes(u"line"_s).size(), 6);
    QVERIFY(std::abs(apart(on.corners()[0], on.middleOf(on.corners())) - 7 / std::sqrt(3)) < 1e-6);
}

QTEST_MAIN(ViewportShapesTest)
#include "viewport_shapes_test.moc"
