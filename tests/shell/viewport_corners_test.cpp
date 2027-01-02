// The Corners panel and the badges of the corners in the view (R-SKT-034 to R-SKT-036, SCR-SKETCH-03).
#include "corners_panel.h"
#include "dimension_fixture.h"
#include "sketch_corners.h"
#include "sketch_marks.h"
#include "sketch_rules.h"
#include "value_form.h"

#include <QAbstractButton>
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QScopedValueRollback>
#include <QStringList>

class ViewportCornersTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void groupsOnTheMap();
    void groupsWithTheBadges();
    void lettersAndColours();
    void openOutlinesAndCircles();
    void theKeysAndTheNames();
    void tooLargeIsRefused();
    void oneRowForEachGroup();
    void readAgainWhileRowsAppear();
};

VIEWPORT_INIT_TEST_CASE(ViewportCornersTest)

namespace {

// A rectangle 240 by 105 mm, seen whole, and selected by its bottom side; in a window wide enough for the panels beside the view.
struct Cornered : Measuring {
    Cornered() : Measuring({1600, 1000}) {
        have("rectangle", "[-120,-30],[120,75]", "240,105");
        view.setCamera({{0, 22, 0}, 0, 90, 260, false});
        pick(0, -30);
    }
    CornersPanel &panel() { return *window.findChild<CornersPanel *>(); }
    SketchCorners &corners() { return mode().corners(); }
    const CornersState &state() { return corners().state(); }
    // The letters on the map, the top corners and then the bottom ones, left to right: "AA/BB".
    QString map() {
        const auto &all = state().corners;
        if (all.size() != 4)
            return u"?"_s;
        return all[0].letter + all[1].letter + u'/' + all[3].letter + all[2].letter;
    }
    QAbstractButton *chip(const QString &name) {
        for (auto *button : panel().findChildren<QAbstractButton *>(name))
            if (button->isVisible())
                return button;
        return nullptr;
    }
    QAbstractButton *button(int corner) { return static_cast<QAbstractButton *>(panel().cornerButton(corner)); }
    ValueField *field(const QString &letter) {
        auto *row = panel().groupRow(letter);
        return row ? row->findChild<ValueField *>() : nullptr;
    }
    // Types a size into the field of a group, and Enter.
    void size(const QString &letter, const QString &text) {
        auto *one = field(letter);
        QVERIFY2(one, qPrintable(letter));
        one->line()->setFocus(Qt::OtherFocusReason);
        one->line()->selectAll();
        QTest::keyClicks(one->line(), text);
        QTest::keyClick(one->line(), Qt::Key_Return);
    }
    // A new name, which asks for its value.
    void sizeNamed(const QString &letter, const QString &text, const QString &value) {
        inTheDialog([value](QDialog &dialog) {
            auto *line = fieldsIn(dialog).first()->line();
            line->selectAll();
            QTest::keyClicks(line, value);
            QTest::keyClick(line, Qt::Key_Return);
        });
        size(letter, text);
        window.activateWindow(); // the window has the keys again after the question
        QVERIFY(QTest::qWaitForWindowActive(&window));
    }
    // What the field of a group says under it, in red when it refused.
    QString below(const QString &letter) {
        for (const auto *label : field(letter)->findChildren<QLabel *>())
            if (label->isVisible() && label->parent() == field(letter))
                return label->text();
        return {};
    }
    // Drags a corner of the map onto a widget, as the pointer would.
    void dragOnto(QWidget *from, QWidget *onto) {
        const QPointF start = QRectF(from->rect()).center();
        const QPointF end = onto->mapToGlobal(QRectF(onto->rect()).center());
        const auto send = [from](QEvent::Type type, const QPointF &local, const QPointF &global, Qt::MouseButton button, Qt::MouseButtons buttons) {
            QMouseEvent event(type, local, global, button, buttons, {});
            QApplication::sendEvent(from, &event);
        };
        send(QEvent::MouseButtonPress, start, from->mapToGlobal(start), Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseMove, start + QPointF(30, 0), from->mapToGlobal(start + QPointF(30, 0)), Qt::NoButton, Qt::LeftButton);
        send(QEvent::MouseMove, from->mapFromGlobal(end), end, Qt::NoButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, from->mapFromGlobal(end), end, Qt::LeftButton, Qt::NoButton);
    }
    QWidget *letterOf(const QString &letter) {
        for (auto *widget : panel().groupRow(letter)->findChildren<QWidget *>())
            if (widget->accessibleName() == u"Group "_s + letter)
                return widget;
        return nullptr;
    }
    QList<double> radii() {
        QList<double> found;
        for (const auto &arc : shapes(u"arc"_s))
            found << arc["radius"_L1].toDouble();
        return found;
    }
    QStringList cornerRows() {
        QStringList found;
        for (const auto &row : mode().rules().rows())
            if (row.type == u"corners"_s)
                found << row.text;
        return found;
    }
    // Top corners A at =r_corner (12), bottom ones B at =r_grip (30).
    void topAndBottom() {
        QVERIFY(chip(u"all"_s));
        chip(u"all"_s)->click();
        sizeNamed(u"A"_s, u"=r_corner"_s, u"12"_s);
        chip(u"top_bottom"_s)->click();
        sizeNamed(u"B"_s, u"=r_grip"_s, u"30"_s);
    }
};

} // namespace

// R-SKT-035 TC-1
void ViewportCornersTest::groupsOnTheMap() {
    Cornered on;
    QVERIFY(on.panel().isVisible());
    QCOMPARE(on.panel().objectName(), u"SCR-SKETCH-03"_s);
    QVERIFY(on.chip(u"all"_s));
    on.chip(u"all"_s)->click();
    QCOMPARE(on.map(), u"AA/AA"_s);
    on.sizeNamed(u"A"_s, u"=r_corner"_s, u"12"_s);
    QCOMPARE(named(on.project, u"r_corner"_s).text, u"12"_s);
    QCOMPARE(on.radii(), (QList<double>{12, 12, 12, 12}));
    on.chip(u"top_bottom"_s)->click();
    QCOMPARE(on.map(), u"AA/BB"_s);
    QVERIFY(on.chip(u"top_bottom"_s)->isChecked());
    on.sizeNamed(u"B"_s, u"=r_grip"_s, u"30"_s);
    QCOMPARE(on.state().group(u"B"_s)->value, 30.0);
    QTest::mouseClick(on.button(1), Qt::LeftButton, Qt::AltModifier); // the top right one
    QCOMPARE(on.map(), u"AC/BB"_s);
    QCOMPARE(on.state().group(u"C"_s)->value, 12.0); // at its present value (I2)
    on.size(u"C"_s, u"4"_s);
    QCOMPARE(on.state().group(u"C"_s)->value, 4.0);
    on.dragOnto(on.button(1), on.letterOf(u"A"_s));
    QCOMPARE(on.map(), u"AA/BB"_s);
    QCOMPARE(on.state().group(u"A"_s)->value, 12.0);
    QVERIFY(!on.state().group(u"C"_s));
}

// R-SKT-035 TC-2
void ViewportCornersTest::groupsWithTheBadges() {
    Cornered on;
    on.chip(u"all"_s)->click();
    on.size(u"A"_s, u"5"_s);
    on.chip(u"each"_s)->click();
    QCOMPARE(on.map(), u"AB/DC"_s);
    QCOMPARE(on.radii(), (QList<double>{5, 5, 5, 5}));
    const auto top = on.corners().badgeOf(0), right = on.corners().badgeOf(1);
    QVERIFY(top && right);
    on.click(*top, Qt::ShiftModifier);
    on.click(*right, Qt::ShiftModifier);
    QCOMPARE(on.corners().chosen(), (QList<int>{0, 1}));
    auto *equal = on.panel().findChild<QAbstractButton *>(u"SCR-SKETCH-03.E7"_s);
    QVERIFY(equal && equal->isVisible());
    equal->click();
    const auto map = on.map();
    QCOMPARE(map[0], map[1]);
    on.drag(Qt::LeftButton, *on.corners().badgeOf(3), *on.corners().badgeOf(2));
    const auto after = on.map();
    QCOMPARE(after[0], after[1]);
    QCOMPARE(after[3], after[4]);
    QVERIFY(after[0] != after[3]);
    QCOMPARE(on.state().groups.size(), 2);
    // the map says the same
    QVERIFY(on.button(0)->accessibleName().contains(u"group "_s + after[0]));
    QVERIFY(on.button(3)->accessibleName().contains(u"group "_s + after[3]));
}

// R-SKT-035 TC-3
void ViewportCornersTest::lettersAndColours() {
    Cornered on;
    on.topAndBottom();
    QCOMPARE(on.map(), u"AA/BB"_s);
    const auto blue = cornerColour(u"A"_s), green = cornerColour(u"B"_s);
    QVERIFY(blue.blue() > blue.red() && blue.blue() > blue.green());
    QVERIFY(green.green() > green.red() && green.green() > green.blue());
    const auto labels = on.mode().marks().labels(DimensionStyle::Guided);
    for (const auto &text : {u"r_corner = R12 mm"_s, u"= A"_s, u"r_grip = R30 mm"_s, u"= B"_s})
        QVERIFY2(labels.count(text) == 1, qPrintable(text + u" in " + labels.join(u" | "_s)));
    QCOMPARE(on.corners().spoken(0), u"Top left corner, group A, 12 mm"_s);
    QCOMPARE(on.corners().spoken(3), u"Bottom left corner, group B, 30 mm"_s);
}

// R-SKT-035 TC-4
void ViewportCornersTest::openOutlinesAndCircles() {
    Measuring on({1600, 1000});
    on.openWith(line("line-1", 0, 0, 60, 0) + "," + line("line-2", 60, 0, 60, 40) + "," + line("line-3", 60, 40, 0, 40),
                rule("j-1", "coincident", of("line-1", "end") + "," + of("line-2", "start")) + "," +
                    rule("j-2", "coincident", of("line-2", "end") + "," + of("line-3", "start")));
    on.pick(30, 0);
    auto &panel = *on.window.findChild<CornersPanel *>();
    QVERIFY(panel.isVisible());
    const auto *open = panel.findChild<QLabel *>(u"cornersOpen"_s);
    QVERIFY(open->isVisible());
    QCOMPARE(open->text(), u"Close this outline to set its corners"_s);
    QVERIFY(!panel.cornerButton(0) || !panel.cornerButton(0)->isVisible());
    on.press(Qt::Key_Escape);
    on.openWith(circle("circle-1", 0, 20, 15));
    on.pick(15, 20);
    QVERIFY(!panel.isVisible());
}

// R-SKT-035 TC-5
void ViewportCornersTest::theKeysAndTheNames() {
    Cornered on;
    on.topAndBottom();
    QTest::mouseClick(on.button(1), Qt::LeftButton, Qt::AltModifier);
    on.size(u"C"_s, u"4"_s);
    on.button(0)->setFocus(Qt::TabFocusReason);
    QTest::keyClick(on.button(0), Qt::Key_Right);
    QCOMPARE(QApplication::focusWidget(), on.button(1));
    QCOMPARE(on.button(1)->accessibleName(), u"Top right corner, group C, 4 mm"_s);
    QTest::keyClick(on.button(1), Qt::Key_Right);
    QCOMPARE(QApplication::focusWidget(), on.button(2));
    QTest::keyClick(on.button(2), Qt::Key_Left);
    QCOMPARE(QApplication::focusWidget(), on.button(1));
}

// R-SKT-036 TC-1
void ViewportCornersTest::tooLargeIsRefused() {
    Cornered on;
    on.chip(u"all"_s)->click();
    on.size(u"A"_s, u"12"_s);
    on.size(u"A"_s, u"60"_s);
    QCOMPARE(on.radii(), (QList<double>{12, 12, 12, 12})); // the size in force stays
    QCOMPARE(on.below(u"A"_s), u"Too large: the corners take more than their side"_s);
    const auto &refused = on.state().refused;
    QVERIFY(refused);
    QCOMPARE(refused->corners.size(), 4);
    QCOMPARE(refused->sides.size(), 2);
    for (const auto &side : refused->sides) { // the two sides of 105
        const auto shape = on.shape(side);
        QCOMPARE(shape["start"_L1][0].toDouble(), shape["end"_L1][0].toDouble());
    }
    auto *largest = on.panel().findChild<QAbstractButton *>(u"largestThatFits"_s);
    QVERIFY(largest && largest->isVisible());
    QCOMPARE(largest->text(), u"Largest that fits: 52.5"_s);
    largest->click();
    QCOMPARE(on.radii(), (QList<double>{52.5, 52.5, 52.5, 52.5}));
    QVERIFY(!on.state().refused);
    QVERIFY(!largest->isVisible());
    QVERIFY2(!on.below(u"A"_s).startsWith(u"Too large"_s), qPrintable(on.below(u"A"_s))); // "= 52.5 mm" while the field has the focus
}

// R-SKT-034 TC-4
void ViewportCornersTest::oneRowForEachGroup() {
    Cornered on;
    on.topAndBottom();
    QCOMPARE(on.cornerRows(), (QStringList{u"Corners A (top) equal · R = r_corner"_s, u"Corners B (bottom) equal · R = r_grip"_s}));
    for (const auto &row : on.mode().rules().rows())
        QVERIFY2(row.type != u"tangent"_s && row.type != u"radius"_s && row.type != u"equal"_s, qPrintable(row.type + u": "_s + row.text));
}

// A new row under the pointer makes the line that was there tell the sketch that the pointer left, which fills the panel once more in between.
void ViewportCornersTest::readAgainWhileRowsAppear() {
    struct Again : QObject {
        explicit Again(SketchCorners &corners) : corners(corners) {}
        bool eventFilter(QObject *watched, QEvent *event) override {
            if (event->type() == QEvent::ShowToParent && !isIn && watched->parent() && watched->parent()->objectName() == u"SCR-SKETCH-03.E3"_s) {
                const QScopedValueRollback in(isIn, true);
                ++times;
                emit corners.changed();
            }
            return false;
        }
        SketchCorners &corners;
        bool isIn = false;
        int times = 0;
    };
    Cornered at;
    Again again(at.corners());
    qApp->installEventFilter(&again);
    at.chip(u"each"_s)->click();
    qApp->removeEventFilter(&again);
    QVERIFY(again.times > 0);
    QCOMPARE(at.state().groups.size(), 4);
    const auto *rows = at.panel().findChild<QWidget *>(u"SCR-SKETCH-03.E3"_s);
    QCOMPARE(rows->findChildren<ValueField *>().size(), 4);
}

QTEST_MAIN(ViewportCornersTest)
#include "viewport_corners_test.moc"
