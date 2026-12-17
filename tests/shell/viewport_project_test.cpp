// Edges of the model projected on the open sketch, and links that are lost (R-SKT-026, R-SKT-027, SCR-SKETCH-01.E9, S6).
#include "drawn_fixture.h"
#include "model.h"
#include "sketch_project.h"
#include "theme.h"

#include <QElapsedTimer>
#include <QLabel>
#include <QMenu>
#include <QTemporaryDir>

#include <algorithm>
#include <utility>

namespace {

const QString LOST = u"source lost"_s;

// Part 1 is a block from (0, 0) to (40, 20), and Motor a lower one from (0, 0) to (100, 60); the sketch is on the Top plane.
struct Projecting : Drawn {
    Projecting() : Drawn({1440, 900}) {
        runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})");
        runCommand(project, "create_part", R"({"name":"Motor"})");
        runCommand(project, "add_extrude", R"({"part":"part-2","width":100,"depth":60,"distance":5})");
    }

    // What the list of rules says when it is empty.
    QString empty() {
        const auto *label = window.findChild<QLabel *>(u"noRules"_s);
        return label && label->isVisible() ? label->text() : QString();
    }
    void start() { tool(u"project"_s)->trigger(); }
    QList<SketchLink> links() { return linksOf(*mode().sketch()); }
    ShapeState stateOf(const QString &id) { return mode().rules().stateOf(id); }
    QMenu *menuAt(const QPointF &place) {
        for (auto *open : view.findChildren<QMenu *>(u"sketchMenu"_s))
            delete open;
        move(place);
        mouse(QEvent::MouseButtonPress, place, Qt::RightButton, Qt::RightButton);
        mouse(QEvent::MouseButtonRelease, place, Qt::RightButton, Qt::NoButton);
        return view.findChild<QMenu *>(u"sketchMenu"_s);
    }
    QAction *entry(const QPointF &place, const QString &name) {
        auto *menu = menuAt(place);
        return menu ? menu->findChild<QAction *>(name) : nullptr;
    }
    // Takes an entry of the menu, and closes the menu as the click would.
    void choose(const QPointF &place, const QString &name) {
        auto *action = entry(place, name);
        QVERIFY2(action && action->isEnabled(), qPrintable(name));
        action->trigger();
        for (auto *open : view.findChildren<QMenu *>(u"sketchMenu"_s))
            open->close();
    }
    // A line over the plate of Motor, an edge of it projected, and the start of the line held 10 from that edge; false when that failed.
    bool lineTenFromAnEdge(QString &edge, QString &line) {
        have("line", "[10,70],[60,70]", "");
        start();
        click(at(70, 60));
        press(Qt::Key_Escape);
        edge = links().first().entity;
        line = shapes(u"line"_s).first()["id"_L1].toString();
        return mode().rules().add(u"distance"_s, {{line, u"start"_s}, {edge, {}}}, 10);
    }
    QStringList markKinds() {
        view.offScreen();
        QStringList found;
        for (const auto &one : mode().marks().marks())
            found << one.sign.rule;
        return found;
    }
};

} // namespace

class ViewportProjectTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theToolIsThere();
    void projectsAnEdge();
    void whatComesIsShownFirst();
    void projectsAFace();
    void aMissSaysWhatToDo();
    void cannotBeDragged();
    void takesRulesAndFollows();
    void toldApartWithoutColour();
    void theMotorIsDeleted();
    void pickANewSource();
    void aSourceOfAnotherKind();
    void breakTheLink();
    void savedAndOpened();
    void rulesThatCannotFollow();
    void twoHundredEdges();
};

VIEWPORT_INIT_TEST_CASE(ViewportProjectTest)

// SCR-SKETCH-01.E1: by its button, by the command search, and off again.
void ViewportProjectTest::theToolIsThere() {
    Projecting on;
    auto *button = on.tool(u"project"_s);
    QVERIFY(button->isEnabled() && button->isCheckable());
    QVERIFY(!button->toolTip().contains(u"later version"_s));
    on.start();
    QCOMPARE(on.mode().tool(), u"project"_s);
    QVERIFY(button->isChecked());
    QVERIFY2(on.hint().startsWith(u"Click an edge of a part"_s), qPrintable(on.hint()));
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty() && on.mode().sketch());
    QVERIFY(!button->isChecked());

    const auto found = on.bar().searchEntries(true);
    QVERIFY(std::any_of(found.begin(), found.end(), [](const auto &one) { return one.id == u"sketch-project" && one.reason.isEmpty(); }));
    on.bar().use(u"sketch-project"_s);
    QCOMPARE(on.mode().tool(), u"project"_s);
    on.press(Qt::Key_L); // another tool takes over, and the other way round
    QCOMPARE(on.mode().tool(), u"line"_s);
    on.start();
    QCOMPARE(on.mode().tool(), u"project"_s);
    QVERIFY(!on.tool(u"line"_s)->isChecked());
}

// R-SKT-026 C1, C5 and C7
void ViewportProjectTest::projectsAnEdge() {
    Projecting on;
    on.start();
    on.click(on.at(30, 20)); // the upper edge of Part 1 at the back
    QCOMPARE(on.shapes(u"line"_s).size(), 1);
    const auto line = on.shapes(u"line"_s).first();
    const auto id = line["id"_L1].toString();
    QCOMPARE(std::abs(point(line["end"_L1]).x - point(line["start"_L1]).x), 40.0);
    QCOMPARE(point(line["end"_L1]).y, 20.0);
    QCOMPARE(on.stateOf(id), ShapeState::Projected);
    QCOMPARE(on.mode().rules().nameOf(id), u"projected edge of Part 1"_s);
    QCOMPARE(on.state(), u"defined"_s);
    QVERIFY(on.markKinds().contains(u"link"_s));
    QCOMPARE(on.mode().tool(), u"project"_s); // it stays on
    on.press(Qt::Key_Escape);
    on.pick(20, 20);
    QVERIFY2(on.hint().startsWith(u"Projected edge of Part 1 follows the part"_s), qPrintable(on.hint()));
    on.start();
    on.click(on.at(70, 60)); // of another part
    QCOMPARE(on.links().size(), 2);
    QCOMPARE(on.mode().rules().nameOf(on.links().last().entity), u"projected edge of Motor"_s);

    const auto step = on.project.undoStep()->name;
    on.click(on.at(10, 20));
    QVERIFY2(on.hint().contains(u"This edge is projected already"_s), qPrintable(on.hint()));
    QCOMPARE(on.links().size(), 2);
    QCOMPARE(on.project.undoStep()->name, step);
    on.project.undo();
    QCOMPARE(on.links().size(), 1);
}

void ViewportProjectTest::whatComesIsShownFirst() {
    Projecting on;
    on.start();
    const auto accent = viewColours(on.view.palette()).accent;
    const auto ratio = [&](const QImage &picture) { return double(picture.width()) / on.view.width(); };
    const auto shows = [&](const QPointF &at) {
        const auto picture = on.view.offScreen();
        return hasColour(picture, at * ratio(picture), accent, 2, 40);
    };
    QVERIFY(!shows(on.at(50, 60)));
    on.move(on.at(30, 60));
    QVERIFY(shows(on.at(50, 60)));
    QVERIFY(!shows(on.at(100, 40)));
    on.move(on.at(70, 40)); // the face: all its edges
    QVERIFY(shows(on.at(50, 60)) && shows(on.at(100, 40)));
    on.press(Qt::Key_Escape);
    QVERIFY(!shows(on.at(50, 60)));
    QVERIFY(on.links().isEmpty());
}

// R-SKT-026 C1 and C6
void ViewportProjectTest::projectsAFace() {
    Projecting on;
    on.start();
    on.click(on.at(70, 40));
    QCOMPARE(on.links().size(), 4);
    QCOMPARE(on.sketch().regions.size(), 1);
    on.click(on.at(70, 40));
    QVERIFY2(on.hint().contains(u"These edges are projected already"_s), qPrintable(on.hint()));
    on.project.undo(); // one step
    QVERIFY(on.links().isEmpty());
    QCOMPARE(on.mode().tool(), u"project"_s);
}

void ViewportProjectTest::aMissSaysWhatToDo() {
    Projecting on;
    on.start();
    on.click(on.at(110, -5));
    QVERIFY2(on.hint().startsWith(u"No part is there"_s), qPrintable(on.hint()));
    QVERIFY(on.links().isEmpty());
}

// R-SKT-026 C5, SCR-SKETCH-01.E9
void ViewportProjectTest::cannotBeDragged() {
    Projecting on;
    on.start();
    on.click(on.at(70, 60));
    on.press(Qt::Key_Escape);
    const auto before = on.sketch().entities;
    const auto step = on.project.undoStep()->name;
    on.pull(70, 60, 70, 45);
    QCOMPARE(on.sketch().entities, before);
    QCOMPARE(on.project.undoStep()->name, step);
    QVERIFY2(on.hint().contains(u"cannot be dragged"_s), qPrintable(on.hint()));
}

// R-SKT-026 C4 and C5: a line kept along a projected edge follows it, with the rules made in the window.
void ViewportProjectTest::takesRulesAndFollows() {
    Projecting on;
    on.have("line", "[10,70],[60,90]", "");
    on.start();
    on.click(on.at(70, 60));
    on.press(Qt::Key_Escape);
    const auto edge = on.links().first().entity, line = on.shapes(u"line"_s).first()["id"_L1].toString();
    QVERIFY(line != edge);
    QVERIFY(on.mode().rules().add(u"parallel"_s, {{line, {}}, {edge, {}}}));
    QVERIFY(on.mode().rules().add(u"distance"_s, {{line, u"start"_s}, {edge, {}}}, 10));
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-2","depth":80})"));
    const auto all = on.shapes(u"line"_s);
    for (const auto &one : all)
        for (const auto &end : {point(one["start"_L1]), point(one["end"_L1])})
            QVERIFY2(std::abs(end.y - (one["id"_L1].toString() == edge ? 80 : 90)) < 1e-6, qPrintable(QString::number(end.y)));
}

// R-SKT-016 TC-3 with a really projected edge, and one that lost its source: dashes and a mark, in the three themes.
void ViewportProjectTest::toldApartWithoutColour() {
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        Projecting on;
        QApplication::setPalette(themePalette(theme));
        on.have("line", "[10,70],[90,70]", "");
        on.start();
        on.click(on.at(70, 60));
        on.press(Qt::Key_Escape);
        on.move(on.at(-20, 80)); // beside the part, whose highlight would show between the dashes
        const auto picture = on.view.offScreen();
        const auto gaps = [&](double y, const QColor &colour) {
            const auto drawn = on.view.offScreen();
            const double ratio = double(drawn.width()) / on.view.width();
            int changes = 0;
            bool was = true;
            for (double x = on.at(15, y).x() * ratio; x < on.at(45, y).x() * ratio; ++x) {
                const bool is = hasColour(drawn, {x, on.at(0, y).y() * ratio}, colour, 1, 70);
                changes += is != was;
                was = is;
            }
            return changes;
        };
        const auto colours = viewColours(on.view.palette());
        QVERIFY(on.markKinds().contains(u"link"_s) && !on.markKinds().contains(u"broken link"_s));
        QVERIFY2(gaps(60, colours.sketchFree) > 4, qPrintable(QString::number(gaps(60, colours.sketchFree))));
        QVERIFY(gaps(70, colours.sketchFree) <= 2);
        QVERIFY(runCommand(on.project, "delete_part", R"({"part":"part-2"})"));
        QVERIFY(!on.markKinds().contains(u"link"_s) && on.markKinds().contains(u"broken link"_s));
        on.straight(); // the view goes to what is left of the model
        QVERIFY(gaps(60, colours.planeEdge) > 4);
        QVERIFY(on.view.offScreen() != picture);
    }
    QApplication::setPalette(themePalette(Theme::Light));
}

// R-SKT-027 TC-1. A document has only boxes yet, so the circles are given with their source.
void ViewportProjectTest::theMotorIsDeleted() {
    Projecting on;
    QByteArray entities, rules;
    const auto add = [](QByteArray &list, const QByteArray &one) { list += (list.isEmpty() ? "" : ",") + one; };
    const std::pair<int, int> places[] = {{20, 15}, {80, 15}, {80, 45}, {20, 45}};
    for (int i = 0; i < 4; ++i) {
        const auto n = QByteArray::number(i + 1);
        add(entities, R"({"id":"circle-)" + n + R"(","kind":"circle","reference":true,"radius":3,"center":[)" + QByteArray::number(places[i].first) + "," +
                          QByteArray::number(places[i].second) + R"(],"source":{"feature":"extrude-2","path":"extrude-2/hole-)" + n +
                          R"(/side+extrude-2/region(line-1,line-2,line-3,line-4)/end"}})");
    }
    // The outline, 10 mm outside the holes.
    const int corners[4][2] = {{10, 5}, {90, 5}, {90, 55}, {10, 55}};
    for (int i = 0; i < 4; ++i) {
        const auto n = QByteArray::number(i + 1), next = QByteArray::number((i + 1) % 4 + 1);
        const auto &a = corners[i], &b = corners[(i + 1) % 4];
        add(entities, R"({"id":"line-)" + n + R"(","kind":"line","start":[)" + QByteArray::number(a[0]) + "," + QByteArray::number(a[1]) + R"(],"end":[)" +
                          QByteArray::number(b[0]) + "," + QByteArray::number(b[1]) + "]}");
        add(rules, R"({"id":"j-)" + n + R"(","type":"coincident","refs":[{"entity":"line-)" + n + R"(","at":"end"},{"entity":"line-)" + next +
                       R"(","at":"start"}]})");
        add(rules, R"({"id":"s-)" + n + R"(","type":")" + (i % 2 ? "vertical" : "horizontal") + R"(","refs":[{"entity":"line-)" + n + R"("}]})");
        add(rules, R"({"id":"d-)" + n + R"(","type":"distance","refs":[{"entity":"circle-)" + n + R"(","at":"center"},{"entity":"line-)" + n +
                       R"("}],"value":10})");
    }
    on.mode().finish();
    QVERIFY2(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[)" + rules + "]}"),
             qPrintable(on.project.problem()));
    QVERIFY(runCommand(on.project, "delete_part", R"({"part":"part-2"})"));
    on.mode().open(u"sketch-2"_s);
    QVERIFY(on.mode().sketch());
    on.straight();
    const auto circles = on.shapes(u"circle"_s);
    QCOMPARE(circles.size(), 4);
    for (int i = 0; i < 4; ++i) {
        QCOMPARE(point(circles[i]["center"_L1]).x, double(places[i].first));
        QCOMPARE(point(circles[i]["center"_L1]).y, double(places[i].second));
        QCOMPARE(on.stateOf(circles[i]["id"_L1].toString()), ShapeState::Lost);
    }
    QCOMPARE(on.state(), u"defined"_s);
    QVERIFY2(on.hint().startsWith(u"4 projected edges lost their source"_s), qPrintable(on.hint()));
    QCOMPARE(on.markKinds().count(u"broken link"_s), 4);
}

// R-SKT-027 C3, C4 and V1; undo brings the part and the links back.
void ViewportProjectTest::pickANewSource() {
    Projecting on;
    QString edge, line;
    QVERIFY(on.lineTenFromAnEdge(edge, line));
    QVERIFY(on.mode().rules().add(u"distance"_s, {{line, u"end"_s}, {edge, {}}}, 10));
    const auto rules = on.rules();
    QVERIFY(runCommand(on.project, "delete_part", R"({"part":"part-2"})"));
    QVERIFY(on.links().first().isLost);
    QVERIFY2(on.hint().startsWith(u"1 projected edge lost its source"_s), qPrintable(on.hint()));
    on.project.undo();
    QVERIFY(!on.links().first().isLost);
    QVERIFY(!on.hint().contains(u"lost"_s));
    on.project.redo();
    QVERIFY(on.links().first().isLost);

    auto *pick = on.entry(on.at(80, 60), u"pickSource"_s);
    QVERIFY(pick && pick->isEnabled());
    QCOMPARE(pick->text(), u"Pick a new source"_s);
    on.choose(on.at(80, 60), u"pickSource"_s);
    QVERIFY2(on.hint().startsWith(u"Click the edge that "_s) && on.hint().contains(u"projected edge of Motor"_s), qPrintable(on.hint()));
    on.click(on.at(20, 10)); // a face is not enough
    QVERIFY2(on.hint().contains(u"Click an edge of a part"_s), qPrintable(on.hint()));
    QVERIFY(on.links().first().isLost);
    on.click(on.at(20, 20));
    QCOMPARE(on.links().size(), 1);
    QVERIFY(!on.links().first().isLost);
    QCOMPARE(on.links().first().entity, edge);
    QVERIFY2(on.hint().contains(u"follows the edge that you picked"_s), qPrintable(on.hint()));
    QCOMPARE(on.rules(), rules);
    QCOMPARE(on.mode().rules().nameOf(edge), u"projected edge of Part 1"_s);
    QVERIFY(on.mode().tool().isEmpty());
    for (const auto &one : on.shapes(u"line"_s))
        if (one["id"_L1].toString() == line)
            QVERIFY(std::abs(point(one["start"_L1]).y - 30) < 1e-6); // still 10 from it, on the same side
}

// Esc leaves the link as it is, and an edge that stands upright here is a point and no line.
void ViewportProjectTest::aSourceOfAnotherKind() {
    Projecting on;
    on.start();
    on.click(on.at(70, 60));
    on.press(Qt::Key_Escape);
    QVERIFY(runCommand(on.project, "delete_part", R"({"part":"part-2"})"));
    on.choose(on.at(80, 60), u"pickSource"_s);
    QVERIFY(!on.mode().projecting().active().isEmpty());
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().projecting().active().isEmpty());
    QVERIFY(on.links().first().isLost);
    on.view.setCamera({{30, 20, 0}, 0, 45, on.view.height() / 6.0, false}); // where the upright edges are seen
    on.choose(on.at(80, 60), u"pickSource"_s);
    on.click(on.seen({40, 0, 5}));
    QVERIFY(on.links().first().isLost);
    QCOMPARE(on.mode().projecting().active(), u"relink"_s); // and waits for another
    QVERIFY2(on.hint().contains(u"The lost edge was"_s), qPrintable(on.hint()));
}

// R-SKT-027 C4, C5 and V1
void ViewportProjectTest::breakTheLink() {
    Projecting on;
    on.start();
    on.click(on.at(70, 40));
    on.press(Qt::Key_Escape);
    on.pick(80, 60);
    QCOMPARE(on.empty(), u"No rules · The edge of the part says where this is"_s);
    QVERIFY(runCommand(on.project, "delete_part", R"({"part":"part-2"})"));
    QCOMPARE(on.state(), u"defined"_s);
    QCOMPARE(on.empty(), u"No rules · This stays where its lost edge was"_s);
    on.press(Qt::Key_Escape);
    on.pick(80, 60);
    on.pick(100, 40, Qt::ShiftModifier);
    const auto *pick = on.entry(on.at(80, 60), u"pickSource"_s);
    QVERIFY(pick && !pick->isEnabled()); // one at a time
    auto *end = on.entry(on.at(80, 60), u"breakLink"_s);
    QVERIFY(end && end->isEnabled());
    QCOMPARE(end->text(), u"Break 2 links"_s);
    on.choose(on.at(80, 60), u"breakLink"_s);
    QCOMPARE(on.links().size(), 2);
    QCOMPARE(on.state(), u"defined"_s);
    QCOMPARE(on.rules(), (QStringList{u"lock"_s, u"lock"_s}));
    QCOMPARE(on.shapes(u"line"_s).size(), 4);
    on.project.undo();
    QCOMPARE(on.links().size(), 4);
    QVERIFY(on.rules().isEmpty());
    on.press(Qt::Key_Escape); // with nothing selected, for the one at the pointer
    auto *own = on.entry(on.at(80, 60), u"breakLink"_s);
    QVERIFY(own);
    QCOMPARE(own->text(), u"Break link"_s);
    for (auto *open : on.view.findChildren<QMenu *>(u"sketchMenu"_s))
        open->close();
    if (!on.mode().picks().items().isEmpty())
        on.press(Qt::Key_Escape);
    QVERIFY(!on.entry(on.at(-15, -8), u"breakLink"_s)); // not where there is none
}

void ViewportProjectTest::savedAndOpened() {
    QTemporaryDir dir;
    const auto path = dir.filePath(u"Gehäuse.hackcad"_s);
    Projecting on;
    on.start();
    on.click(on.at(70, 60));
    on.click(on.at(30, 20));
    QVERIFY(runCommand(on.project, "delete_part", R"({"part":"part-2"})"));
    const auto before = on.sketch().entities;
    on.mode().finish();
    QVERIFY(on.project.save(path));
    QVERIFY(on.project.open(path));
    on.mode().open(u"sketch-1"_s);
    QCOMPARE(on.sketch().entities, before);
    QVERIFY(on.links().first().isLost && !on.links().last().isLost);
    QVERIFY2(on.hint().startsWith(u"1 projected edge lost its source"_s), qPrintable(on.hint()));
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-1","depth":30})"));
    QCOMPARE(point(on.shapes(u"line"_s).last()["start"_L1]).y, 30.0);
}

// What is drawn cannot follow: nothing is lost, and the rules that cannot hold are red.
void ViewportProjectTest::rulesThatCannotFollow() {
    Projecting on;
    QString edge, line;
    QVERIFY(on.lineTenFromAnEdge(edge, line));
    QVERIFY(on.mode().rules().add(u"lock"_s, {{line, u"start"_s}}) || on.mode().rules().question());
    const auto rules = on.rules();
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-2","depth":50})"));
    QCOMPARE(on.rules(), rules);
    QCOMPARE(on.state(), u"conflict"_s);
    QCOMPARE(on.stateOf(line), ShapeState::Conflict);
    QVERIFY(on.markKinds().contains(u"warning"_s));
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-2","depth":60})"));
    QVERIFY(on.state() != u"conflict"_s);
}

// The pointer over a model with the sketch, and a click, with 200 projected edges in it.
void ViewportProjectTest::twoHundredEdges() {
    Projecting on;
    QByteArray entities;
    for (int i = 0; i < 200; ++i)
        entities += (i ? "," : "") + QByteArray(R"({"id":"line-)") + QByteArray::number(i + 1) + R"(","kind":"line","reference":true,"start":[)" +
                    QByteArray::number(i % 20 * 5) + "," + QByteArray::number(i / 20 * 5) + R"(],"end":[)" + QByteArray::number(i % 20 * 5 + 4) + "," +
                    QByteArray::number(i / 20 * 5) + R"(],"source":{"feature":"extrude-2","path":"a)" + QByteArray::number(i) + R"(+b","lost":true,"part":"Motor"}})";
    on.mode().finish();
    on.openWith(entities);
    QCOMPARE(on.links().size(), 200);
    QElapsedTimer since;
    since.start();
    on.start();
    on.click(on.at(70, 60));
    const auto click = since.restart();
    QCOMPARE(on.links().size(), 201);
    for (int i = 0; i < 50; ++i) {
        on.move(on.at(20 + i, 60 - i % 2 * 20));
        on.view.offScreen();
    }
    const double frame = since.elapsed() / 50.0;
    since.restart();
    QVERIFY(runCommand(on.project, "edit_extrude", R"({"feature":"extrude-2","depth":70})"));
    qInfo() << "click" << click << "ms, pointer with picture" << frame << "ms, change of the model" << since.elapsed() << "ms";
    QVERIFY(click < 2000 && frame < 200 && since.elapsed() < 2000); // far from what is measured, for a slow computer
}

QTEST_MAIN(ViewportProjectTest)
#include "viewport_project_test.moc"
