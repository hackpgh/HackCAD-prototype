// Measure in the window: R-VIEW-012 TC-1 to TC-4, SCR-SHELL-10 S1 to S5, I3 to I5 and A1.
#include "viewport_fixture.h"

#include "interface_scale.h"
#include "measure_mode.h"
#include "sketch_mode.h"
#include "tool_register.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QClipboard>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMenu>
#include <QTemporaryDir>
#include <QToolButton>

#include <array>
#include <cmath>
#include <optional>

using namespace Qt::StringLiterals;

class ViewportMeasureTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aHoleAndTwoCorners();
    void everyWayInOpensIt();
    void inchesAndCopy();
    void itFollowsTheModel();
    void touchingAndOverlapping_data();
    void touchingAndOverlapping();
    void anOpenSketchStaysAsItWas();
};

VIEWPORT_INIT_TEST_CASE(ViewportMeasureTest)

namespace {

// The window with a 40 x 20 x 10 mm block, extrude-1, seen from the front, the right and above; wide enough that the panel
// does not cover the view (a covering panel takes the first Esc, as everywhere in the window).
struct Measuring : Opened {
    explicit Measuring(const QByteArray &sizes = R"("width":40,"depth":20,"distance":10)") : Opened(sizes, {1900, 1000}) {
        if (!QTest::qWaitForWindowActive(&window)) // Shift+M reaches the window only when it is active
            qWarning("the window did not become active");
        QApplication::processEvents();
        turn();
    }
    MeasureMode &mode() { return *window.findChild<MeasureMode *>(); }
    const MeasureShown &shown() { return mode().shown(); }
    QAction *action() { return window.tools().action(u"measure"_s); }
    // The box around a body, from the corners of its mesh.
    std::pair<Vec3, Vec3> bounds(const std::string &body = "extrude-1") const {
        Vec3 low{1e9, 1e9, 1e9}, high{-1e9, -1e9, -1e9};
        for (const auto &vertex : view.scene().find(body)->vertices) {
            low = {std::min(low.x, double(vertex.position[0])), std::min(low.y, double(vertex.position[1])), std::min(low.z, double(vertex.position[2]))};
            high = {std::max(high.x, double(vertex.position[0])), std::max(high.y, double(vertex.position[1])), std::max(high.z, double(vertex.position[2]))};
        }
        return {low, high};
    }
    void turn() {
        const auto [low, high] = bounds();
        view.setCamera({(low + high) * 0.5, -30, 35, 70, true});
        QApplication::processEvents();
    }
    // What the view takes under a point of the model.
    std::optional<render::Hit> under(const Vec3 &point) const {
        const auto at = seen(point);
        return view.scene().pick(view.camera(), size(), {at.x(), at.y()}, scaled(render::Scene::REACH));
    }
    // Clicks a point of the model, after checking that the view finds this kind of thing there.
    void pick(const Vec3 &point, Kind kind) {
        const auto hit = under(point);
        QVERIFY2(hit && hit->item.kind == kind, "nothing of that kind is seen there");
        click(seen(point));
        settle();
    }
    // Two corners across the block from each other that are both seen.
    std::pair<Vec3, Vec3> opposite() const {
        const auto [low, high] = bounds();
        for (int i = 0; i < 8; ++i) {
            const Vec3 one{i & 1 ? high.x : low.x, i & 2 ? high.y : low.y, i & 4 ? high.z : low.z};
            const Vec3 other{i & 1 ? low.x : high.x, i & 2 ? low.y : high.y, i & 4 ? low.z : high.z};
            const auto a = under(one), b = under(other);
            if (a && b && a->item.kind == Kind::vertex && b->item.kind == Kind::vertex && length(a->point - one) < 1e-3 && length(b->point - other) < 1e-3)
                return {one, other};
        }
        qFatal("no two opposite corners are seen");
    }
    void settle() {
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
    void key(Qt::Key key, Qt::KeyboardModifiers keys = {}) {
        QTest::keyClick(window.focusWidget() ? window.focusWidget() : &view, key, keys);
        if (keys & Qt::ShiftModifier)
            QTest::keyRelease(window.focusWidget() ? window.focusWidget() : &view, Qt::Key_Shift);
        QApplication::processEvents();
    }
    QAbstractButton *button(const QString &name) { return window.findChild<QAbstractButton *>(name); }
    QStringList more() {
        QStringList found;
        for (const auto &value : shown().more)
            found << value.name + u' ' + value.text;
        return found;
    }
    QString main() { return shown().main ? shown().main->name + u' ' + shown().main->text : QString(); }
    // Cuts an 8 mm hole through the middle of the block: sketch-1, extrude-2.
    void hole() {
        const auto [low, high] = bounds();
        const auto middle = (low + high) * 0.5;
        QVERIFY2(runCommand(project, "add_sketch",
                            u"{\"part\":\"part-1\",\"entities\":[{\"id\":\"circle-1\",\"kind\":\"circle\",\"center\":[%1,%2],\"radius\":4}],\"constraints\":[]}"_s
                                .arg(middle.x)
                                .arg(middle.y)
                                .toUtf8()),
                 qPrintable(project.problem()));
        extrudeAll(R"("operation":"cut","distance":30,"direction":"symmetric")");
    }
    // Extrudes the regions of the last sketch.
    void extrudeAll(const QByteArray &how) {
        const auto sketch = u"sketch-%1"_s.arg(project.parts().front().features.size() - 1);
        const auto read = QJsonDocument::fromJson(project.query(u"sketch"_s, (u"{\"sketch\":\""_s + sketch + u"\"}"_s).toUtf8()).value_or(QByteArray()));
        const auto name = read["regions"_L1][0]["name"_L1].toString();
        QVERIFY2(!name.isEmpty(), "the sketch has no region");
        QVERIFY2(runCommand(project, "add_extrude", (u"{\"part\":\"part-1\",\"sketch\":\""_s + sketch + u"\",\"regions\":[\""_s + name + u"\"],"_s).toUtf8() + how + "}"),
                 qPrintable(project.problem()));
        settle();
    }
    // A point on the rim of the hole at the top, clear of the corner where the circle starts.
    Vec3 rim() const {
        const auto [low, high] = bounds();
        const auto middle = (low + high) * 0.5;
        return {middle.x - 4 * std::sqrt(0.5), middle.y + 4 * std::sqrt(0.5), high.z};
    }
    // The middle of a top edge along X that is seen.
    Vec3 topEdge() const {
        const auto [low, high] = bounds();
        for (const double y : {low.y, high.y})
            if (const auto hit = under({(low.x + high.x) / 2, y, high.z}); hit && hit->item.kind == Kind::edge)
                return {(low.x + high.x) / 2, y, high.z};
        qFatal("no top edge is seen");
    }
};

} // namespace

// R-VIEW-012 TC-1: the size of one pick, then what lies between two; a third click starts anew (S1 to S3, I3, C2).
void ViewportMeasureTest::aHoleAndTwoCorners() {
    Measuring on;
    on.hole();
    on.turn();
    on.key(Qt::Key_M, Qt::ShiftModifier);
    QVERIFY(on.mode().isOn());
    QCOMPARE(on.shown().prompt, u"Click a point, edge or face"_s); // S1
    QVERIFY(on.shown().picks.isEmpty());

    on.pick(on.rim(), Kind::edge);
    QVERIFY2(on.shown().main, qPrintable(on.shown().problem + u" | "_s + on.shown().picks.join(u", "_s)));
    QCOMPARE(on.main(), u"Diameter 8 mm"_s);
    QVERIFY2(on.more().contains(u"Radius 4 mm"_s), qPrintable(on.more().join(u", "_s)));
    QVERIFY2(on.shown().picks.value(0).startsWith(u"Edge of "_s), qPrintable(on.shown().picks.value(0)));
    QCOMPARE(on.shown().prompt, u"Click a second thing to measure between them"_s); // S2
    QVERIFY2(on.mode().said().startsWith(u"Diameter, 8 millimetres"_s), qPrintable(on.mode().said())); // A1
    QVERIFY(on.mode().lineLabel().isEmpty());

    on.button(u"measureClear"_s)->click();
    QApplication::processEvents();
    QVERIFY(on.shown().picks.isEmpty());
    QVERIFY(!on.shown().main);

    const auto [one, other] = on.opposite();
    on.pick(one, Kind::vertex);
    QCOMPARE(on.shown().main->name, u"Position"_s);
    on.pick(other, Kind::vertex);
    QCOMPARE(on.main(), u"Distance 45.83 mm"_s); // S3
    QCOMPARE(on.more(), QStringList({u"Along X 40 mm"_s, u"Along Y 20 mm"_s, u"Along Z 10 mm"_s}));
    QVERIFY(on.shown().prompt.isEmpty());
    QCOMPARE(on.shown().picks.size(), 2);
    QCOMPARE(on.mode().lineLabel(), u"45.83 mm"_s); // the grey line has the value on a label (E5)

    on.pick(on.topEdge(), Kind::edge); // I3: a new measurement with that pick
    QCOMPARE(on.main(), u"Length 40 mm"_s);
    QVERIFY(on.shown().more.isEmpty());
    QCOMPARE(on.shown().picks.size(), 1);
    on.pick(on.topEdge(), Kind::edge); // I4: clicking it again takes it away
    QVERIFY(on.shown().picks.isEmpty());

    on.pick(on.topEdge(), Kind::edge);
    on.key(Qt::Key_Escape); // I5
    QVERIFY(on.mode().isOn());
    QVERIFY(on.shown().picks.isEmpty());
    on.key(Qt::Key_Escape);
    QVERIFY(!on.mode().isOn());
}

// R-VIEW-012 TC-1, C1: the toolbar, View ▸ Measure and command search open the same panel as Shift+M.
void ViewportMeasureTest::everyWayInOpensIt() {
    Measuring on;
    const auto open = [&](const char *way, const std::function<void()> &how) {
        how();
        QApplication::processEvents();
        QVERIFY2(on.mode().isOn(), way);
        QCOMPARE(on.shown().prompt, u"Click a point, edge or face"_s);
        on.button(u"measureDone"_s)->click(); // E6
        QApplication::processEvents();
        QVERIFY2(!on.mode().isOn(), way);
    };
    open("toolbar", [&] {
        QToolButton *found = nullptr;
        for (auto *button : on.window.findChildren<QToolButton *>())
            if (button->defaultAction() == on.action() && button->isVisible())
                found = button;
        if (found)
            return found->click();
        auto *more = on.window.findChild<QToolButton *>(u"moreTools"_s); // a narrow toolbar puts the last tools in More
        QVERIFY(more && more->isVisible() && more->menu()->actions().contains(on.action()));
        on.action()->trigger();
    });
    open("menu", [&] {
        auto *menu = on.window.findChild<QMenu *>(u"viewMenu"_s);
        emit menu->aboutToShow();
        QVERIFY(menu->actions().contains(on.action()));
        on.action()->trigger();
    });
    open("Shift+M", [&] {
        on.view.setFocus(); // in a text field Shift+M types an M
        on.key(Qt::Key_M, Qt::ShiftModifier);
    });
    // Last: the offscreen platform keeps the closed search as the active window, so no key reaches the main one after it.
    open("search", [&] {
        on.window.findChild<QAction *>(u"commandSearch"_s)->trigger();
        auto *field = on.window.findChild<QLineEdit *>(u"SCR-SHELL-03.E1"_s);
        field->setText(u"Measure"_s);
        QTest::keyClick(field, Qt::Key_Return);
    });
}

// R-VIEW-012 TC-2: inches with three decimals, as the dimensions show them; Copy takes the value with its unit (C4, C5).
void ViewportMeasureTest::inchesAndCopy() {
    Measuring on(R"("width":40,"depth":20,"distance":25.4)");
    QVERIFY(runCommand(on.project, "set_units", R"({"units":"in_decimals"})"));
    QCOMPARE(on.project.units().precision, u"0.001"_s);
    on.action()->trigger();
    const auto [low, high] = on.bounds();
    const auto middle = (low + high) * 0.5;
    on.pick({middle.x, middle.y, high.z}, Kind::face);
    on.view.setCamera({middle, -30, -35, 70, true}); // from below: the camera works while measuring (I6)
    QApplication::processEvents();
    on.pick({middle.x, middle.y, low.z}, Kind::face);
    QCOMPARE(on.main(), u"Distance 1.000 in"_s);
    QGuiApplication::clipboard()->clear();
    on.window.findChild<QAbstractButton *>(u"SCR-SHELL-10.E4"_s)->click();
    QCOMPARE(QGuiApplication::clipboard()->text(), u"1.000 in"_s);
}

// R-VIEW-012 TC-3: the value follows the model (C7); a pick whose edge is gone is cleared and the panel says so (S5). HackCAD has no
// fillet yet: the rim of a cut hole is the edge that goes.
void ViewportMeasureTest::itFollowsTheModel() {
    Measuring on;
    on.action()->trigger();
    const auto [low, high] = on.bounds();
    const auto middle = (low + high) * 0.5;
    on.pick({middle.x, middle.y, high.z}, Kind::face);
    on.view.setCamera({middle, -30, -35, 70, true});
    QApplication::processEvents();
    on.pick({middle.x, middle.y, low.z}, Kind::face);
    QCOMPARE(on.main(), u"Distance 10 mm"_s);
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-1","distance":12})"));
    on.settle();
    QCOMPARE(on.main(), u"Distance 12 mm"_s);

    on.button(u"measureClear"_s)->click();
    on.hole();
    on.turn();
    on.pick(on.rim(), Kind::edge);
    QCOMPARE(on.main(), u"Diameter 8 mm"_s);
    QVERIFY(runCommand(on.project, "delete_feature", R"({"feature":"extrude-2"})"));
    on.settle();
    QVERIFY(on.mode().isOn());
    QVERIFY(on.shown().picks.isEmpty());
    QVERIFY(!on.shown().main);
    QVERIFY2(on.shown().problem.startsWith(u"The picked edge is gone"_s), qPrintable(on.shown().problem));
    QVERIFY2(on.mode().said().startsWith(u"The picked edge is gone"_s), qPrintable(on.mode().said()));
}

void ViewportMeasureTest::touchingAndOverlapping_data() {
    QTest::addColumn<double>("from"); // where the second block starts, from the end of the first along X
    QTest::addColumn<QString>("contact");
    QTest::newRow("touching") << 0.0 << u"Touching"_s;
    QTest::newRow("overlapping") << -5.0 << u"Overlapping"_s;
    QTest::newRow("apart") << 5.0 << QString();
}

// SCR-SHELL-10.S4: picks 0 apart say whether their bodies touch or share space.
void ViewportMeasureTest::touchingAndOverlapping() {
    QFETCH(double, from);
    QFETCH(QString, contact);
    Measuring on;
    const auto [low, high] = on.bounds();
    const auto line = [](int n, double ax, double ay, double bx, double by) {
        return u"{\"id\":\"line-%1\",\"kind\":\"line\",\"start\":[%2,%3],\"end\":[%4,%5]}"_s.arg(n).arg(ax).arg(ay).arg(bx).arg(by);
    };
    const double x0 = high.x + from, x1 = x0 + 20;
    const auto lines = QStringList{line(1, x0, low.y, x1, low.y), line(2, x1, low.y, x1, high.y), line(3, x1, high.y, x0, high.y), line(4, x0, high.y, x0, low.y)};
    QVERIFY(runCommand(on.project, "add_sketch", (u"{\"part\":\"part-1\",\"entities\":["_s + lines.join(u',') + u"],\"constraints\":[]}"_s).toUtf8()));
    on.extrudeAll(R"("distance":10)");
    on.turn();
    on.action()->trigger();
    on.pick({(low.x + high.x) / 2, (low.y + high.y) / 2, high.z}, Kind::face);
    on.pick({x1 - 2, (low.y + high.y) / 2, high.z}, Kind::face);
    QCOMPARE(on.shown().picks.size(), 2);
    QCOMPARE(on.shown().contact, contact);
    QCOMPARE(on.mode().lineLabel().isEmpty(), !contact.isEmpty()); // no line where they meet
}

// R-VIEW-012 TC-4: Measure changes nothing (C8), and the open sketch and its half drawn line are as they were (C10).
void ViewportMeasureTest::anOpenSketchStaysAsItWas() {
    Measuring on;
    QTemporaryDir folder;
    const auto path = folder.filePath(u"block.hackcad"_s);
    QVERIFY(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    QVERIFY2(on.project.save(path), qPrintable(on.project.problem()));
    const auto read = [&] {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    const auto saved = read();
    const auto document = on.project.query(u"project"_s);
    auto &sketching = on.window.findChild<WorkspaceFrame *>()->sketchMode();
    sketching.open(u"sketch-1"_s);
    const auto [low, high] = on.bounds();
    on.view.setCamera({(low + high) * 0.5 + Vec3{0, 0, 0}, 0, 90, on.view.height() / 2.0, false});
    QApplication::processEvents();
    const auto inSketch = [&](double x, double y) { return on.seen(sketching.sketch()->place.at({x, y})); };
    const Vec2 first{low.x - 20, low.y - 10};
    on.key(Qt::Key_L);
    on.click(inSketch(first.x, first.y));
    QVERIFY(sketching.drawing().isDrawing());

    QVERIFY(on.action()->shortcut().isEmpty()); // Shift+M is Midpoint in a sketch (UXR-SHELL-003 C2)
    on.action()->trigger();
    QVERIFY(on.mode().isOn());
    const auto middle = (low + high) * 0.5;
    for (const auto &point : std::array<Vec3, 3>{Vec3{middle.x, low.y, high.z}, Vec3{middle.x, high.y, high.z}, Vec3{low.x, middle.y, high.z}}) {
        on.pick(point, Kind::edge);
        QVERIFY2(on.shown().main, qPrintable(on.shown().problem));
    }
    QCOMPARE(on.shown().picks.size(), 1); // the third click started anew
    on.key(Qt::Key_Escape);
    on.key(Qt::Key_Escape);
    QVERIFY(!on.mode().isOn());

    QVERIFY(!on.project.saveState().unsaved);
    QCOMPARE(on.project.query(u"project"_s), document);
    QVERIFY(sketching.sketch());
    QVERIFY(sketching.drawing().isDrawing());
    on.click(inSketch(first.x, first.y - 30));
    on.settle();
    QJsonArray lines;
    for (const auto &value : sketching.sketch()->entities)
        if (value["kind"_L1].toString() == u"line"_s)
            lines << value;
    QCOMPARE(lines.size(), 1);
    QVERIFY(std::abs(lines[0]["start"_L1][0].toDouble() - first.x) < 0.5 && std::abs(lines[0]["start"_L1][1].toDouble() - first.y) < 0.5);
    on.key(Qt::Key_Escape);
    sketching.finish();
    on.settle();
    on.project.undo(); // the line, and nothing of Measure
    on.settle();
    QVERIFY(on.project.save(path));
    QCOMPARE(read(), saved);
}

QTEST_MAIN(ViewportMeasureTest)
#include "viewport_measure_test.moc"
