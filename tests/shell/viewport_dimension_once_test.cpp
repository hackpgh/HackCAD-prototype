// The Dimension tool never places a size twice: a size that is there is offered to change, one that the others give is placed as a
// reference, and the conflict card stays for typed values (R-SKT-049, SCR-SKETCH-04 S6, S7, I7).
#include "dimension_fixture.h"
#include "interface_scale.h"
#include "sketch_clash_card.h"

#include <QSet>

#include <cmath>

class ViewportDimensionOnceTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup() { setInterfaceScale(100); }
    void aSizeThatIsThereIsChanged();
    void aSizeTheOthersGiveOnlyMeasures();
    void theCardStaysForTypedValues();
};

VIEWPORT_INIT_TEST_CASE(ViewportDimensionOnceTest)

namespace {

// A line of 105 that slants, so that above it is its width, and a circle of 30 across.
const QByteArray SLANTED = line("line-1", -50, -20, 34, 43) + "," + circle("circle-2", 40, -10, 15);
const QByteArray SIZED = rule("w-1", "length", of("line-1"), R"(,"value":105)") + "," + rule("d-2", "diameter", of("circle-2"), R"(,"value":30)");

QByteArray joined(const char *id, const char *line, const char *next) { return rule(id, "coincident", of(line, "end") + "," + of(next, "start")); }

// A rectangle of 100 by 60, its width on the top edge and its height on the left one.
const QByteArray BOX = line("line-1", -50, -10, 50, -10) + "," + line("line-2", 50, -10, 50, 50) + "," + line("line-3", 50, 50, -50, 50) + "," +
                       line("line-4", -50, 50, -50, -10);
const QByteArray BOX_RULES = joined("j-1", "line-1", "line-2") + "," + joined("j-2", "line-2", "line-3") + "," + joined("j-3", "line-3", "line-4") + "," +
                             joined("j-4", "line-4", "line-1") + "," + rule("h-1", "horizontal", of("line-1")) + "," + rule("v-2", "vertical", of("line-2")) + "," +
                             rule("h-3", "horizontal", of("line-3")) + "," + rule("v-4", "vertical", of("line-4")) + "," +
                             rule("w-1", "length", of("line-3"), R"(,"value":100)") + "," + rule("w-2", "length", of("line-4"), R"(,"value":60)");

// A triangle with sides of 40 and 30 that are sized, and the third side free.
const QByteArray TRIANGLE = line("line-1", -20, -10, 20, -10) + "," + line("line-2", 20, -10, -20, 20) + "," + line("line-3", -20, 20, -20, -10);
const QByteArray TRIANGLE_RULES = joined("j-1", "line-1", "line-2") + "," + joined("j-2", "line-2", "line-3") + "," + joined("j-3", "line-3", "line-1") + "," +
                                  rule("w-1", "length", of("line-1"), R"(,"value":40)") + "," + rule("w-2", "length", of("line-3"), R"(,"value":30)");

} // namespace

// R-SKT-049 TC-1: C1, C2.
void ViewportDimensionOnceTest::aSizeThatIsThereIsChanged() {
    Measuring on;
    on.openWith(SLANTED, SIZED);
    const auto count = on.dimensions();
    on.press(Qt::Key_D);
    on.pick(-8, 11.5); // the middle of the line
    on.point(-2, 6);   // beside it, for its length
    QVERIFY2(on.ghost().empty(), qPrintable(on.first()));
    QCOMPARE(on.mode().rules().lit(), u"w-1"_s);
    QCOMPARE(on.hint(), u"Line 1 already has a size, 105. Click to change it"_s);
    on.pick(-2, 6);
    QVERIFY(on.inPlace());
    QCOMPARE(on.line()->text(), u"105"_s);
    QCOMPARE(on.dimensions(), count);
    on.line()->selectAll();
    on.answer(u"90"_s);
    QVERIFY(!on.inPlace());
    QVERIFY(!on.mode().rules().question());
    QVERIFY(std::abs(on.length(u"line-1"_s) - 90) < 1e-6);
    QCOMPARE(on.dimensions(), count);
    QCOMPARE(on.measuring().active(), u"dimension"_s);

    on.pick(55, -10); // the circle
    on.point(70, 8);
    QVERIFY(on.ghost().empty());
    QCOMPARE(on.mode().rules().lit(), u"d-2"_s);
    QCOMPARE(on.hint(), u"Circle 1 already has a size, Ø30. Click to change it"_s);
    on.pick(70, 8);
    QVERIFY(on.inPlace());
    QCOMPARE(on.line()->text(), u"30"_s);
    on.press(Qt::Key_Escape); // the field, and the tool stays
    QVERIFY(!on.inPlace());
    QCOMPARE(on.measuring().active(), u"dimension"_s);
    QCOMPARE(on.dimensions(), count);

    // Above the line it is its width, another kind of size: that one is offered as before.
    const auto shape = on.shape(u"line-1"_s);
    const auto from = point(shape["start"_L1]), to = point(shape["end"_L1]);
    const Vec2 middle{(from.x + to.x) / 2, (from.y + to.y) / 2};
    on.pick(middle.x, middle.y); // the line, now 90 long
    on.point(middle.x, 70);
    QVERIFY(!on.ghost().empty());
    QCOMPARE(on.ghost().front().tone, SketchSign::Tone::ghost);
    QVERIFY(!on.ghost().front().measured);
    QVERIFY(on.mode().rules().lit().isEmpty());
}

// R-SKT-049 TC-2: C3, C5, C6.
void ViewportDimensionOnceTest::aSizeTheOthersGiveOnlyMeasures() {
    Measuring on;
    on.openWith(BOX, BOX_RULES);
    const auto shapes = on.sketch().entities;
    on.press(Qt::Key_D);
    on.pick(0, -10); // the bottom edge
    on.point(0, -25);
    QCOMPARE(on.first(), u"(100)"_s);
    QVERIFY(on.ghost().front().measured);
    QCOMPARE(on.hint(), u"The other sizes give 100 already, so this one would only measure"_s);
    QVERIFY(on.mode().rules().lit().isEmpty());
    on.pick(0, -25);
    QVERIFY(!on.inPlace());
    QVERIFY(!on.mode().rules().question());
    QVERIFY(!on.view.findChild<SketchClashCard *>()->isVisible());
    QCOMPARE(on.dimensions(), 3);
    bool isReference = false;
    for (const auto &row : on.mode().rules().rows())
        isReference |= row.isDimension() && row.items.value(0).entity == u"line-1"_s && !row.driving;
    QVERIFY(isReference);
    QVERIFY2(on.sizes().contains(u"(100)"_s), qPrintable(on.sizes().join(u", "_s)));
    QCOMPARE(on.sketch().entities, shapes);
}

// R-SKT-049 TC-4: C7.
void ViewportDimensionOnceTest::theCardStaysForTypedValues() {
    Measuring on;
    on.openWith(TRIANGLE, TRIANGLE_RULES);
    on.press(Qt::Key_D);
    on.pick(0, 5);   // the middle of the slanting side
    on.point(-6, 0); // inside, for its length
    QCOMPARE(on.first(), u"50"_s);
    QVERIFY(!on.ghost().front().measured);
    on.pick(-6, 0);
    QVERIFY(on.inPlace());
    QVERIFY(!on.mode().rules().question());
    QVERIFY(!on.view.findChild<SketchClashCard *>()->isVisible());
    QCOMPARE(on.dimensions(), 2);
    on.line()->selectAll();
    on.answer(u"80"_s); // longer than the other two together
    QVERIFY(!on.inPlace()); // the clash leaves the field
    const auto &question = on.mode().rules().question();
    QVERIFY(question);
    QVERIFY(on.view.findChild<SketchClashCard *>()->isVisible());
    QSet<QString> named;
    for (const auto &said : question->said)
        for (const auto &rule : said.rules)
            named << rule;
    QVERIFY2(named.contains(u"w-1"_s) && named.contains(u"w-2"_s), qPrintable(QStringList(named.values()).join(u", "_s)));
    QCOMPARE(on.dimensions(), 2);
    on.press(Qt::Key_Escape);
    QVERIFY(!on.mode().rules().question());
    QVERIFY(on.mode().sketch());
    QVERIFY(std::abs(on.length(u"line-2"_s) - 50) < 1e-6);
}

QTEST_MAIN(ViewportDimensionOnceTest)
#include "viewport_dimension_once_test.moc"
