// The Dimension tool: what it makes of what is clicked, its field, and the looks and the menu of a size that is there
// (R-SKT-028 to R-SKT-031, SCR-SKETCH-04).
#include "dimension_fixture.h"
#include "interface_scale.h"
#include "model.h"
#include "sketch_clash_card.h"
#include "theme.h"
#include "value_form.h"

#include <utility>

class ViewportDimensionTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup() { setInterfaceScale(100); }
    void theUnitIsLeftOut_data();
    void theUnitIsLeftOut();
    void everySizeHasItsLines();
    void byItsKeyAndOffAgain();
    void theKeysForAnAngleAndAnArc();
    void aCircleByRadiusOrDiameter();
    void nothingInsideARectangle();
    void twoShapesWithNothingInCommon();
    void whatIsSelectedGoesFirst();
    void fourAngles();
    void anAngleWithAName();
    void aFlipMovesNothing();
    void aSlotFromItsCentreLine();
    void aSlotWhileItIsDrawn();
    void aMeasuredHeightFollows();
    void fiveLooks();
    void aDoubleClickAndADrag();
    void escGoesBackStepByStep();
    void aWrongValueKeepsTheField();
    void aClashLeavesTheField();
    void quickSizesAllArrive();
    void aLabelIsDragged();
    void theMenuIsOneStepEach();
    void byKeyboardAlone();
    void ofAProjectedEdge();
    void labelsKeepApart();
    void twoHundredSizes();
};

VIEWPORT_INIT_TEST_CASE(ViewportDimensionTest)

// R-SKT-031 C3
void ViewportDimensionTest::theUnitIsLeftOut_data() {
    QTest::addColumn<QString>("size");
    QTest::addColumn<QString>("label");
    QTest::newRow("a length") << u"30 mm"_s << u"30"_s;
    QTest::newRow("places") << u"15.71 mm"_s << u"15.71"_s;
    QTest::newRow("a radius") << u"R12 mm"_s << u"R12"_s;
    QTest::newRow("a diameter") << u"Ø20 mm"_s << u"Ø20"_s;
    QTest::newRow("a fraction") << u"2 1/2 in"_s << u"2 1/2"_s;
    QTest::newRow("a reference") << u"(4.964 in)"_s << u"(4.964)"_s;
    QTest::newRow("an angle") << u"105°"_s << u"105°"_s;
    QTest::newRow("no unit") << u"42"_s << u"42"_s;
    QTest::newRow("a fraction without a unit") << u"2 1/2"_s << u"2 1/2"_s;
}

void ViewportDimensionTest::theUnitIsLeftOut() {
    QFETCH(QString, size);
    QFETCH(QString, label);
    const auto now = withoutUnit(size);
    QVERIFY2(now == label, qPrintable(u"\"%1\" became \"%2\" and not \"%3\""_s.arg(size, now, label)));
}

// A size whose lines are not found gets a plain label instead, with its unit. This says so before the texts differ.
void ViewportDimensionTest::everySizeHasItsLines() {
    Measuring on;
    on.have("rectangle", "[-60,-20],[60,60]", "120,80");
    const auto drawn = on.mode().sketch()->dimensions;
    QCOMPARE(drawn.size(), 2);
    for (const auto &one : drawn) {
        const auto rule = one.toObject()["rule"_L1].toString();
        const auto *row = on.mode().rules().row(rule);
        QVERIFY2(row, qPrintable(u"no row for the dimension \"%1\""_s.arg(rule)));
        const auto mark = on.markOf(rule);
        QVERIFY2(mark.isSize, qPrintable(u"\"%1\" (%2) has a label without lines: \"%3\""_s.arg(rule, row->size, mark.sign.text)));
    }
}

void ViewportDimensionTest::byItsKeyAndOffAgain() {
    Measuring on;
    QVERIFY(on.tool(u"dimension"_s)->isEnabled());
    on.press(Qt::Key_D);
    QCOMPARE(on.mode().tool(), u"dimension"_s);
    QVERIFY(on.tool(u"dimension"_s)->isChecked());
    QVERIFY2(on.hint().startsWith(u"Click a line, a circle, or two points"_s), qPrintable(on.hint()));
    on.press(Qt::Key_L);
    QCOMPARE(on.mode().tool(), u"line"_s);
    on.press(Qt::Key_D);
    QCOMPARE(on.mode().tool(), u"dimension"_s);
    on.press(Qt::Key_D);
    QVERIFY(on.mode().tool().isEmpty() && on.mode().sketch());
}

// R-SKT-028 TC-2
void ViewportDimensionTest::theKeysForAnAngleAndAnArc() {
    Measuring on;
    const double rise = std::tan(15 * TURN);
    on.openWith(line("line-1", -60, 0, -10, 50 * rise) + R"(,{"id":"arc-2","kind":"arc","center":[30,0],"radius":10,"startAngle":0,"endAngle":1.5707963267948966})");
    on.press(Qt::Key_D);
    on.pick(-35, 25 * rise);
    on.press(Qt::Key_A);
    QCOMPARE(on.mode().tool(), u"dimension"_s); // and not the arc, which has this key
    on.point(-30, 3);
    QCOMPARE(on.first(), u"15°"_s);
    on.pick(-30, 3);
    QVERIFY(on.inPlace());
    on.press(Qt::Key_Return);
    QCOMPARE(on.sizes(), QStringList{u"15°"_s});
    on.pick(30 + 10 * std::cos(45 * TURN), 10 * std::sin(45 * TURN));
    on.press(Qt::Key_L);
    QCOMPARE(on.mode().tool(), u"dimension"_s);
    on.pick(45, 15);
    on.press(Qt::Key_Return);
    QCOMPARE(on.sizes(), (QStringList{u"15°"_s, u"15.71"_s}));
    QCOMPARE(on.mode().rules().rows().last().size, u"15.71 mm"_s);
}

// R-SKT-028 TC-3
void ViewportDimensionTest::aCircleByRadiusOrDiameter() {
    Measuring on;
    on.openWith(circle("circle-1", -30, 20, 11) + "," + circle("circle-2", 40, 20, 5));
    on.press(Qt::Key_D);
    on.pick(-19, 20);
    on.point(-5, 35);
    QCOMPARE(on.first(), u"Ø22"_s);
    QVERIFY2(on.hint().contains(u"Right-click for the radius"_s), qPrintable(on.hint()));
    on.rightClick(on.at(-5, 35));
    QCOMPARE(on.first(), u"R11"_s);
    QVERIFY(!on.menu());
    on.pick(-5, 35);
    QVERIFY(on.inPlace());
    QCOMPARE(on.line()->text(), u"11 mm"_s);
    on.answer(u"12"_s);
    QVERIFY(std::abs(on.radius(u"circle-1"_s) - 12) < 1e-9);
    QVERIFY(!on.inPlace());
    QCOMPARE(on.mode().tool(), u"dimension"_s);
    on.pick(45, 20);
    on.pick(60, 35);
    on.press(Qt::Key_Return);
    QCOMPARE(on.sizes(), (QStringList{u"R12"_s, u"Ø10"_s}));
    QVERIFY(on.mode().rules().rows().last().driving);
    on.project.undo(); // each is one step
    QCOMPARE(on.sizes(), QStringList{u"R12"_s});
    on.project.undo();
    QCOMPARE(on.dimensions(), 0);
    QCOMPARE(on.radius(u"circle-1"_s), 11.0);
}

// R-SKT-028 TC-4
void ViewportDimensionTest::nothingInsideARectangle() {
    Measuring on;
    on.have("rectangle", "[-30,0],[30,40]", "");
    on.press(Qt::Key_D);
    on.pick(0, 20);
    QCOMPARE(on.dimensions(), 0);
    QVERIFY(!on.inPlace());
    QVERIFY(on.ghost().empty());
    QVERIFY2(on.hint().startsWith(u"Click a line, a circle, or two points"_s), qPrintable(on.hint()));
    QCOMPARE(on.mode().tool(), u"dimension"_s);
}

// R-SKT-028 C7
void ViewportDimensionTest::twoShapesWithNothingInCommon() {
    Measuring on;
    on.openWith(line("line-2", 20, 0, 60, 0));
    on.have("spline", "[-60,10],[-40,30],[-20,10]", "");
    const auto before = on.sketch().entities;
    on.press(Qt::Key_D);
    on.pick(-40, 30);
    QVERIFY(!on.hint().isEmpty() && !on.inPlace());
    on.pick(40, 0);
    on.pick(40, 20);
    if (on.inPlace())
        on.press(Qt::Key_Escape);
    QCOMPARE(on.dimensions(), 0);
    QCOMPARE(on.sketch().entities, before);
}

void ViewportDimensionTest::whatIsSelectedGoesFirst() {
    Measuring on;
    on.openWith(line("line-1", -30, 0, 30, 0) + "," + line("line-2", -30, 25, 30, 25));
    on.pick(0, 0);
    on.pick(0, 25, Qt::ShiftModifier);
    QCOMPARE(on.mode().picks().items().size(), 2);
    on.press(Qt::Key_D);
    on.point(10, 12);
    QCOMPARE(on.first(), u"25"_s);
    on.pick(10, 12);
    on.answer(u"30"_s);
    QCOMPARE(on.sizes(), QStringList{u"30"_s});
}

// R-SKT-029 TC-1
void ViewportDimensionTest::fourAngles() {
    Measuring on;
    on.openWith(CORNER, JOINED);
    on.press(Qt::Key_D);
    on.pick(35, 0);
    on.pick(30 * std::cos(105 * TURN), 30 * std::sin(105 * TURN));
    const std::pair<double, const char *> all[] = {{50, "105"}, {140, "75"}, {230, "255"}, {320, "75"}};
    for (const auto &[direction, text] : all) {
        const QPointF pointer = on.at(22 * std::cos(direction * TURN), 22 * std::sin(direction * TURN));
        on.move(pointer);
        const auto ghosts = on.ghost();
        QCOMPARE(ghosts.size(), 4u);
        QCOMPARE(ghosts[0].text, QString::fromLatin1(text) + u'°');
        QVERIFY(ghosts[0].tone == SketchSign::Tone::ghost);
        QVERIFY(QLineF(ghosts[0].at, pointer).length() < 1);
        QStringList texts;
        for (const auto &one : ghosts) {
            texts << one.text;
            QVERIFY(&one == &ghosts[0] || one.tone == SketchSign::Tone::quiet);
        }
        texts.sort();
        QCOMPARE(texts, (QStringList{u"105°"_s, u"255°"_s, u"75°"_s, u"75°"_s}));
    }
    QVERIFY2(on.hint().contains(u"move into the corner"_s), qPrintable(on.hint()));
    on.pick(22 * std::cos(230 * TURN), 22 * std::sin(230 * TURN));
    QCOMPARE(on.ghost().size(), 1u); // the others go with the click
    on.press(Qt::Key_Return);
    QCOMPARE(on.sizes(), QStringList{u"255°"_s});
}

// R-SKT-029 TC-2
void ViewportDimensionTest::anAngleWithAName() {
    Measuring on;
    on.openWith(CORNER, HELD);
    on.press(Qt::Key_D);
    on.pick(35, 0);
    on.pick(30 * std::cos(105 * TURN), 30 * std::sin(105 * TURN));
    on.pick(20, 20);
    inTheDialog([](QDialog &dialog) {
        auto *line = fieldsIn(dialog)[0]->line();
        line->selectAll();
        QTest::keyClicks(line, u"105"_s);
        QTest::keyClick(line, Qt::Key_Return);
    });
    on.answer(u"=bend_angle"_s);
    QTRY_COMPARE(on.sizes(), QStringList{u"bend_angle = 105°"_s});
    QVERIFY(std::abs(slope(on.shape(u"line-2"_s)) - 105) < 1e-6);
    QVERIFY(runCommand(on.project, "edit_parameter", R"({"parameter":")" + named(on.project, u"bend_angle"_s).id.toUtf8() + R"(","formula":"120 deg"})"));
    QCOMPARE(on.sizes(), QStringList{u"bend_angle = 120°"_s});
    QVERIFY(std::abs(slope(on.shape(u"line-2"_s)) - 120) < 1e-6);
}

// R-SKT-029 C5 and C6 in the menu
void ViewportDimensionTest::aFlipMovesNothing() {
    Measuring on;
    on.openWith(CORNER, JOINED);
    on.press(Qt::Key_D);
    on.pick(35, 0);
    on.pick(30 * std::cos(105 * TURN), 30 * std::sin(105 * TURN));
    on.pick(20, 20);
    on.press(Qt::Key_Return);
    on.press(Qt::Key_Escape);
    const auto before = on.sketch().entities;
    on.choose(u"105°"_s, u"flip"_s, u"Flip to 255°"_s);
    QCOMPARE(on.sizes(), QStringList{u"255°"_s});
    QCOMPARE(on.sketch().entities, before);
    on.choose(u"255°"_s, u"flip"_s, u"Flip to 75°"_s);
    QCOMPARE(on.sizes(), QStringList{u"75°"_s});
    QCOMPARE(on.sketch().entities, before);
    on.project.undo();
    QCOMPARE(on.sizes(), QStringList{u"255°"_s});
}

// R-SKT-030 TC-2
void ViewportDimensionTest::aSlotFromItsCentreLine() {
    Measuring on;
    // The slot stands upright, as its centre line has to be beside the line.
    const QByteArray upright = line("line-1", 3, -12, 3, 12) + R"(,{"id":"arc-2","kind":"arc","center":[0,12],"radius":3,"startAngle":0,"endAngle":3.141592653589793},)" + line("line-3", -3, 12, -3, -12) +
                               R"(,{"id":"arc-4","kind":"arc","center":[0,-12],"radius":3,"startAngle":3.141592653589793,"endAngle":6.283185307179586},)";
    on.openWith(upright + line("line-5", -20, -20, -20, 20), SLOT_RULES);
    const auto accent = viewColours(on.view.palette()).accent;
    const auto middle = [&] { // how much of the centre line is drawn
        const auto picture = on.view.offScreen();
        int seen = 0;
        for (int i = -80; i <= 80; ++i) {
            const auto place = on.at(0, i / 10.0) * on.view.devicePixelRatio();
            seen += hasColour(picture, place - QPointF(1, 0), accent, 0, 60) || hasColour(picture, place, accent, 0, 60) || hasColour(picture, place + QPointF(1, 0), accent, 0, 60);
        }
        return seen;
    };
    on.press(Qt::Key_D);
    on.pick(-20, 5);
    const int before = middle(); // the marks at its ends have this colour too
    on.pick(3, 5);
    on.point(-10, 30);
    QCOMPARE(on.first(), u"20"_s);
    const int dashes = middle() - before;
    QVERIFY2(dashes > 40 && dashes < 161 - before, qPrintable(QString::number(dashes))); // dashed, so not everywhere
    on.pick(-10, 30);
    on.press(Qt::Key_Return);
    QCOMPARE(on.sizes(), QStringList{u"20"_s});

    // The edge itself with Ctrl (C3).
    on.pick(-20, 5);
    on.click(on.at(-3, 5), Qt::ControlModifier);
    on.point(-10, 35);
    QCOMPARE(on.first(), u"17"_s);
}

// R-SKT-030 TC-1
void ViewportDimensionTest::aSlotWhileItIsDrawn() {
    Measuring on;
    QVERIFY(runCommand(on.project, "set_units", R"({"units":"in_fractions"})"));
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":508,"depth":355.6,"distance":19})"));
    QVERIFY2(runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}}})"),
             qPrintable(on.project.problem()));
    on.mode().open(u"sketch-2"_s);
    QTRY_VERIFY(on.mode().sketch()->width > 0);
    QTRY_VERIFY(!on.view.isMoving());
    const double left = -254, front = -177.8;
    on.press(Qt::Key_R);
    on.pick(-200, front);
    on.move(on.at(-190, -front));
    on.type(u"3/4"_s);
    on.press(Qt::Key_Tab);
    on.type(u"2 1/2"_s);
    on.press(Qt::Key_Return);
    QCOMPARE(on.reason(), QString());
    QList<double> sides;
    for (const auto &one : on.shapes(u"line"_s))
        if (!one.contains("source"_L1) && std::abs(point(one["start"_L1]).x - point(one["end"_L1]).x) < 1e-6)
            sides << (point(one["start"_L1]).x - left) / 25.4;
    std::sort(sides.begin(), sides.end());
    QCOMPARE(sides.size(), 2);
    QVERIFY(std::abs(sides[0] - 2.125) < 1e-6);
    QVERIFY(std::abs(sides[1] - 2.875) < 1e-6);
    // The 3/4 is 17 px across on the whole sheet and gives way (R-SKT-046): closer, it is drawn.
    auto camera = on.view.camera();
    camera.height /= 1.5;
    on.view.setCamera(camera);
    QStringList sizes = on.sizes();
    QVERIFY2(sizes.contains(u"2 1/2"_s) && sizes.contains(u"3/4"_s), qPrintable(sizes.join(u'|')));
    // It ends on the centre line.
    const auto middle = on.shapes(u"line"_s, true);
    QCOMPARE(middle.size(), 1);
    bool isThere = false;
    for (const auto &value : on.constraints())
        if (value["type"_L1] == "distance"_L1)
            for (const auto &ref : value["refs"_L1].toArray())
                isThere |= ref["entity"_L1] == middle[0]["id"_L1];
    QVERIFY(isThere);
}

// R-SKT-031 TC-1, TC-5
void ViewportDimensionTest::aMeasuredHeightFollows() {
    Measuring on;
    QVERIFY(runCommand(on.project, "set_units", R"({"units":"in_decimals"})"));
    QVERIFY(add(on.project, "face_angle", "30 deg", "angle"));
    QVERIFY(add(on.project, "depth", "6 in"));
    const double in = 25.4, deep = 6 * in, low = 1.5 * in, high = low + deep * std::tan(30 * TURN);
    on.openWith(line("line-1", 0, 0, deep, 0) + "," + line("line-2", deep, 0, deep, high) + "," + line("line-3", deep, high, 0, low) + "," + line("line-4", 0, low, 0, 0),
                rule("j-1", "coincident", of("line-1", "end") + "," + of("line-2", "start")) + "," + rule("j-2", "coincident", of("line-2", "end") + "," + of("line-3", "start")) + "," +
                    rule("j-3", "coincident", of("line-3", "end") + "," + of("line-4", "start")) + "," + rule("j-4", "coincident", of("line-4", "end") + "," + of("line-1", "start")) + "," +
                    rule("h-1", "horizontal", of("line-1")) + "," + rule("v-2", "vertical", of("line-2")) + "," + rule("v-4", "vertical", of("line-4")) + "," +
                    rule("k-1", "lock", of("line-1", "start"), R"(,"locked":[0,0])"));
    on.view.setCamera({{70, 60, 0}, 0, 90, on.view.height() / 3.0, false});
    on.press(Qt::Key_D);
    on.pick(deep / 2, 0);
    on.pick(deep / 2, -15);
    on.answer(u"=depth"_s);
    on.pick(0, low / 2);
    on.pick(-20, low / 2);
    on.answer(u"1 1/2"_s);
    on.pick(deep / 2, (low + high) / 2);
    on.press(Qt::Key_A); // the slope against the level
    on.pick(deep / 2 + 20, (low + high) / 2 + 2);
    on.answer(u"=face_angle"_s);
    QCOMPARE(on.state(), u"defined"_s);
    on.pick(deep, high / 2);
    on.pick(deep + 25, high / 2);
    on.press(Qt::Key_Return); // there is no room for it, so it measures
    QCOMPARE(on.dimensions(), 4);
    // R-SKT-031 TC-5 (C8): the hint bar says why; the size is written as the list of rules has it, in brackets with its unit.
    QCOMPARE(on.hint(), u"The other sizes give (4.964 in) already, so it only measures"_s);
    auto mark = on.saying(u"(4.964)"_s);
    QVERIFY2(!mark.rule.isEmpty(), qPrintable(on.sizes().join(u'|')));
    QVERIFY(mark.sign.measured && !mark.sign.named);
    QVERIFY(on.saying(u"face_angle = 30°"_s).sign.named);
    QVERIFY(runCommand(on.project, "edit_parameter", R"({"parameter":")" + named(on.project, u"depth"_s).id.toUtf8() + R"(","formula":"7 in"})"));
    QVERIFY2(on.saying(u"(5.541)"_s).sign.measured, qPrintable(on.sizes().join(u'|')));
}

// R-SKT-031 TC-2
void ViewportDimensionTest::fiveLooks() {
    Measuring on({1440, 900});
    QVERIFY(add(on.project, "height", "105 mm"));
    QVERIFY(add(on.project, "width", "60 mm"));
    on.openWith(line("line-1", -120, 0, -80, 0) + "," + line("line-2", -60, -40, -60, 65) + "," + line("line-3", -40, 0, -10, 0) + "," + line("line-4", 10, 0, 35, 0) + "," + line("line-5", 60, 0, 90, 0));
    const auto size = [&](double x, double y, double toX, double toY, const QString &text) {
        on.press(Qt::Key_D);
        on.pick(x, y);
        on.pick(toX, toY);
        text.isEmpty() ? on.press(Qt::Key_Return) : on.answer(text);
        on.press(Qt::Key_Escape);
    };
    size(-100, 0, -100, 10, u"40"_s);
    size(-60, 10, -70, 10, u"=height"_s);
    size(-25, 0, -25, 10, u"=width / 2"_s);
    size(22, 0, 22, 10, {});
    on.choose(u"25"_s, u"switchDriving"_s);
    size(75, 0, 75, 10, {});
    QCOMPARE(on.sizes(), (QStringList{u"40"_s, u"height = 105 mm"_s, u"width / 2 = 30 mm"_s, u"(25)"_s, u"30"_s}));
    QVERIFY(!on.saying(u"40"_s).sign.named && !on.saying(u"40"_s).sign.measured);
    QVERIFY(on.saying(u"height = 105 mm"_s).sign.named);
    QVERIFY(on.saying(u"width / 2 = 30 mm"_s).sign.named);
    QVERIFY(on.saying(u"(25)"_s).sign.measured);
    on.press(Qt::Key_D); // the same line once more, with another length
    on.pick(75, 0);
    on.pick(75, 20);
    on.answer(u"45"_s);
    QVERIFY(on.mode().rules().question());
    QVERIFY(on.saying(u"30"_s).sign.tone == SketchSign::Tone::wrong);
    QVERIFY(on.saying(u"45"_s).sign.tone == SketchSign::Tone::wrong);

    // Told apart on the screen too: the ink of each is in its label.
    const auto colours = viewColours(on.view.palette());
    const auto picture = on.view.offScreen();
    const auto has = [&](const QString &text, const QColor &ink) {
        const auto box = on.saying(text).box;
        const double pixels = on.view.devicePixelRatio();
        return hasColour(picture, box.center() * pixels, ink, int(box.height() * pixels), 60);
    };
    QVERIFY(has(u"30"_s, colours.sketchConflict));
    QVERIFY(has(u"45"_s, colours.sketchConflict));
    QVERIFY(!has(u"40"_s, colours.sketchConflict));
}

// R-SKT-031 TC-3
void ViewportDimensionTest::aDoubleClickAndADrag() {
    Measuring on;
    on.openWith(line("line-1", -40, 0, 0, 0) + "," + line("line-2", 0, 0, 30, 30), rule("j-1", "coincident", of("line-1", "end") + "," + of("line-2", "start")) + "," +
                                                                                         rule("h-1", "horizontal", of("line-1")) + "," + rule("w-1", "length", of("line-1"), R"(,"value":40)") + "," +
                                                                                         rule("w-2", "length", of("line-2"), R"(,"value":42.4264,"driving":false)"));
    QCOMPARE(on.sizes(), (QStringList{u"40"_s, u"(42.43)"_s}));
    on.doubleClick(on.saying(u"40"_s).box.center());
    on.answer(u"45"_s);
    QVERIFY(std::abs(on.length(u"line-1"_s) - 45) < 1e-9);
    on.doubleClick(on.saying(on.sizes()[1]).box.center());
    QVERIFY(!on.inPlace());
    QVERIFY2(on.hint().startsWith(u"This size is measured, so it can't be typed"_s), qPrintable(on.hint()));

    const auto end = point(on.shape(u"line-2"_s)["end"_L1]);
    const auto from = on.at(end.x, end.y);
    on.move(from);
    on.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    QStringList seen;
    for (int i = 1; i <= 5; ++i) {
        on.mouse(QEvent::MouseMove, from + QPointF(16, -8) * i, Qt::NoButton, Qt::LeftButton);
        const auto now = on.sizes();
        QCOMPARE(now[0], u"45"_s);
        QVERIFY2(!seen.contains(now[1]), qPrintable(now[1]));
        seen << now[1];
    }
    on.mouse(QEvent::MouseButtonRelease, from + QPointF(80, -40), Qt::LeftButton, Qt::NoButton);
    QCOMPARE(on.sizes()[1], seen.last());
}

void ViewportDimensionTest::escGoesBackStepByStep() {
    Measuring on;
    on.openWith(line("line-1", -40, 0, 0, 0));
    on.press(Qt::Key_D);
    on.pick(-20, 0);
    on.pick(-20, 15);
    on.type(u"77"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(!on.inPlace());
    QCOMPARE(on.first(), u"40"_s); // the ghost is at the pointer again
    QVERIFY(on.measuring().hasBegun());
    on.press(Qt::Key_Escape);
    QVERIFY(!on.measuring().hasBegun());
    QCOMPARE(on.mode().tool(), u"dimension"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty() && on.mode().sketch());
    QCOMPARE(on.dimensions(), 0);
    QCOMPARE(on.length(u"line-1"_s), 40.0);
}

// R-SKT-028 C8
void ViewportDimensionTest::aWrongValueKeepsTheField() {
    Measuring on;
    on.openWith(line("line-1", -40, 0, 0, 0));
    on.press(Qt::Key_D);
    on.pick(-20, 0);
    on.pick(-20, 15);
    for (const auto &wrong : {u"0"_s, u"-5"_s}) {
        on.line()->selectAll();
        on.answer(wrong);
        QVERIFY(on.inPlace());
        QVERIFY(on.mode().sketch());
        QCOMPARE(on.dimensions(), 0);
        bool isSaid = false;
        for (const auto *label : on.inPlace()->findChildren<QLabel *>())
            isSaid |= label->isVisible() && label->text().contains(u"This size must be more than 0"_s);
        QVERIFY2(isSaid, qPrintable(wrong));
    }
    on.pick(40, 40); // a click elsewhere does not lose it either
    QVERIFY(on.inPlace());
    on.line()->setFocus();
    on.line()->selectAll();
    on.answer(u"35"_s);
    QVERIFY(!on.inPlace());
    QVERIFY(std::abs(on.length(u"line-1"_s) - 35) < 1e-9);
}

void ViewportDimensionTest::aClashLeavesTheField() {
    Measuring on;
    on.openWith(line("line-1", -40, 0, 0, 0), rule("w-1", "length", of("line-1"), R"(,"value":40)"));
    on.press(Qt::Key_D);
    on.pick(-20, 0);
    on.pick(-20, 25);
    on.answer(u"50"_s);
    QVERIFY(!on.inPlace());
    QVERIFY(on.mode().rules().question());
    QVERIFY(on.view.findChild<SketchClashCard *>()->isVisible());
    QCOMPARE(on.dimensions(), 1);
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().rules().question());
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.length(u"line-1"_s), 40.0);
}

// A typed size does not wait for the rebuild of the model, and none of several is lost.
void ViewportDimensionTest::quickSizesAllArrive() {
    Measuring on;
    QByteArray lines;
    for (int i = 0; i < 6; ++i)
        lines += (i ? "," : "") + line(qPrintable(u"line-%1"_s.arg(i + 1)), -40, i * 15, 0, i * 15);
    on.openWith(lines);
    on.press(Qt::Key_D);
    for (int i = 0; i < 6; ++i) { // without giving the event loop a turn
        on.pick(-20, i * 15);
        on.pick(-20, i * 15 + 6);
        on.answer(QString::number(31 + i));
    }
    QCOMPARE(on.dimensions(), 6);
    for (int i = 0; i < 6; ++i)
        QVERIFY(std::abs(on.length(u"line-%1"_s.arg(i + 1)) - (31 + i)) < 1e-6);
}

void ViewportDimensionTest::aLabelIsDragged() {
    Measuring on;
    on.openWith(line("line-1", -40, 0, 0, 0), rule("w-1", "length", of("line-1"), R"(,"value":40)"));
    const auto from = on.saying(u"40"_s).box.center();
    const auto to = on.at(-25, -30);
    const auto shape = on.sketch().entities;
    on.drag(Qt::LeftButton, from, to);
    QVERIFY(QLineF(on.saying(u"40"_s).box.center(), to).length() < 2);
    QCOMPARE(on.sketch().entities, shape);
    on.straight();
    on.wheel(on.at(0, 20), -2); // it stays there in the sketch
    QVERIFY(QLineF(on.saying(u"40"_s).box.center(), on.at(-25, -30)).length() < 2);
    on.straight();
    on.project.undo();
    QVERIFY(QLineF(on.saying(u"40"_s).box.center(), from).length() < 1);
    // Esc drops one that is being dragged.
    on.mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    on.mouse(QEvent::MouseMove, from + QPointF(40, 40), Qt::NoButton, Qt::LeftButton);
    QVERIFY(QLineF(on.saying(u"40"_s).box.center(), from).length() > 40);
    on.press(Qt::Key_Escape);
    on.mouse(QEvent::MouseButtonRelease, from + QPointF(40, 40), Qt::LeftButton, Qt::NoButton);
    QVERIFY(QLineF(on.saying(u"40"_s).box.center(), from).length() < 1);
    QVERIFY(on.mode().sketch());
}

void ViewportDimensionTest::theMenuIsOneStepEach() {
    Measuring on;
    on.openWith(circle("circle-1", 0, 20, 10), rule("d-1", "diameter", of("circle-1"), R"(,"value":20)"));
    const auto round = on.sketch().entities;
    on.choose(u"Ø20"_s, u"switchRound"_s);
    QCOMPARE(on.sizes(), QStringList{u"R10"_s});
    on.choose(u"R10"_s, u"switchDriving"_s, u"Make reference"_s);
    QCOMPARE(on.sizes(), QStringList{u"(R10)"_s});
    on.choose(u"(R10)"_s, u"switchDriving"_s, u"Make driving"_s);
    QCOMPARE(on.sizes(), QStringList{u"R10"_s});
    QCOMPARE(on.sketch().entities, round);
    on.choose(u"R10"_s, u"removeRule"_s);
    QCOMPARE(on.dimensions(), 0);
    for (const auto &before : {u"R10"_s, u"(R10)"_s, u"R10"_s, u"Ø20"_s}) {
        on.project.undo();
        QCOMPARE(on.sizes(), QStringList{before});
    }
}

// SCR-SKETCH-04.A1
void ViewportDimensionTest::byKeyboardAlone() {
    Measuring on;
    on.openWith(line("line-1", -40, 0, 0, 0) + "," + circle("circle-2", 40, 20, 10),
                rule("w-1", "length", of("line-1"), R"(,"value":40)") + "," + rule("d-1", "diameter", of("circle-2"), R"(,"value":20)"));
    on.sizes();
    on.view.setFocus();
    on.press(Qt::Key_Tab); // in reading order: from above to below
    QCOMPARE(on.mode().rules().chosen(), u"d-1"_s);
    on.press(Qt::Key_Tab);
    QCOMPARE(on.mode().rules().chosen(), u"w-1"_s);
    on.press(Qt::Key_F2);
    on.answer(u"45"_s);
    QCOMPARE(on.length(u"line-1"_s), 45.0);
    const auto before = on.saying(u"45"_s).box.center();
    on.press(Qt::Key_Up, Qt::AltModifier);
    QVERIFY(on.saying(u"45"_s).box.center().y() < before.y() - 5);
    on.press(Qt::Key_F10, Qt::ShiftModifier);
    QVERIFY(on.menu());
    on.menu()->close();
    on.press(Qt::Key_Delete);
    QCOMPARE(on.sizes(), QStringList{u"Ø20"_s});
}

void ViewportDimensionTest::ofAProjectedEdge() {
    Measuring on({1440, 900});
    runCommand(on.project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})");
    on.tool(u"project"_s)->trigger();
    on.click(on.at(30, 20));
    on.press(Qt::Key_Escape);
    QCOMPARE(on.shapes(u"line"_s).size(), 1);
    on.press(Qt::Key_D);
    on.pick(20, 20);
    on.pick(20, 30);
    on.press(Qt::Key_Return);
    QCOMPARE(on.sizes(), QStringList{u"(40)"_s}); // the part gives it
    // From it to something that is free, it holds.
    on.press(Qt::Key_Escape);
    on.have("circle", "[20,50],[24,50]", "");
    on.press(Qt::Key_D);
    on.pick(10, 20);
    on.pick(20, 50);
    on.point(30, 35);
    QCOMPARE(on.first(), u"30"_s);
    on.pick(30, 35);
    on.answer(u"35"_s);
    QVERIFY(std::abs(point(on.shapes(u"circle"_s).first()["center"_L1]).y - 55) < 1e-6);
}

// Labels are not on one another, nor on an edge, where there is room: over sizes of the letters and of the view.
void ViewportDimensionTest::labelsKeepApart() {
    for (const int percent : {100, 150, 200})
        for (const int width : {1000, 1280, 1600}) {
            setInterfaceScale(percent);
            Measuring on({width, 900});
            on.have("rectangle", "[-60,-20],[60,60]", "120,80");
            on.have("circle", "[0,20],[15,20]", "30");
            const auto &marks = on.marks();
            std::vector<QRectF> boxes;
            for (const auto &mark : marks)
                if (mark.isSize)
                    boxes.push_back(mark.box);
            QCOMPARE(boxes.size(), 3u);
            for (std::size_t i = 0; i < boxes.size(); ++i)
                for (std::size_t k = i + 1; k < boxes.size(); ++k)
                    QVERIFY(!boxes[i].intersects(boxes[k]));
            for (const auto &box : boxes) {
                QVERIFY(on.view.rect().contains(box.toAlignedRect()));
                for (int i = 0; i <= 100; ++i) {
                    QVERIFY(!box.contains(on.at(-60 + 1.2 * i, -20)) && !box.contains(on.at(-60 + 1.2 * i, 60)));
                    QVERIFY(!box.contains(on.at(-60, -20 + 0.8 * i)) && !box.contains(on.at(60, -20 + 0.8 * i)));
                }
            }
        }
}

// How much work a picture and a move of the pointer are. The time is only printed.
void ViewportDimensionTest::twoHundredSizes() {
    Measuring on({1440, 900});
    QByteArray shapes, rules;
    for (int i = 0; i < 200; ++i) {
        const auto id = QByteArray("line-") + QByteArray::number(i + 1), size = QByteArray("w-") + QByteArray::number(i + 1);
        const double x = -150 + 15 * (i % 20), y = -40 + 11 * (i / 20);
        shapes += (i ? "," : "") + line(id.constData(), x, y, x + 10, y);
        rules += (i ? "," : "") + rule(size.constData(), "length", of(id.constData()), R"(,"value":10)");
    }
    on.openWith(shapes, rules);
    on.sizes();
    QCOMPARE(on.dimensions(), 200);
    QElapsedTimer timer;
    timer.start();
    for (int i = 0; i < 20; ++i)
        on.mode().marks().layOut();
    qInfo() << "Labels of 200 sizes:" << timer.nsecsElapsed() / 20e6 << "ms";
    on.press(Qt::Key_D);
    on.pick(-145, -40);
    // Whether it is fluent does not depend on the machine as long as nothing is read or changed while the pointer moves.
    const QSignalSpy read(&on.mode().rules(), &SketchRules::changed), changed(&on.project, &Project::changed);
    timer.restart();
    for (int i = 0; i < 20; ++i)
        on.point(-145 + i, -35);
    QCOMPARE(read.count(), 0);
    QCOMPARE(changed.count(), 0);
    qInfo() << "One move with the tool:" << timer.nsecsElapsed() / 20e6 << "ms";
    timer.restart();
    on.pick(-120, -35);
    on.press(Qt::Key_Return);
    qInfo() << "Placing one more:" << timer.nsecsElapsed() / 1e6 << "ms";
    QCOMPARE(changed.count(), 1);
    QCOMPARE(on.dimensions(), 201);
}

QTEST_MAIN(ViewportDimensionTest)
#include "viewport_dimension_test.moc"
