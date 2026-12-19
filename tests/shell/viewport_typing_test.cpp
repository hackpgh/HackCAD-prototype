// The fields beside the pointer while a shape is drawn show that they take typing: a frame, a label before each, the line that says
// how, until the member has typed on three shapes, and − and + for a count (R-SKT-053, SCR-SKETCH-01.E4 E16 I20).
#include "dialogs.h"
#include "drawn_fixture.h"
#include "settings_dialog.h"

#include <QAbstractButton>
#include <QColor>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRect>

#include <cmath>

using namespace Qt::StringLiterals;

namespace {

const auto HOW = u"Type a value · Tab for the next · Enter to place"_s;

// The window with an open sketch, guided mode off, as for a member who knows the app.
struct Typing : Drawn {
    Typing() { settings.setGuided(false); }

    QWidget &card() { return *view.findChild<QWidget *>(u"SCR-SKETCH-01.E4"_s); }
    QLabel *how() { return view.findChild<QLabel *>(u"SCR-SKETCH-01.E16"_s); }
    bool isHowShown() { return how() && how()->isVisible() && how()->text() == HOW; }

    // Begins a rectangle at a place of its own, with the pointer at its other corner.
    void beginRectangle(int number) {
        if (mode().drawing().active() != "rectangle"_L1) // the tool stays on after a shape
            tool(u"rectangle"_s)->trigger();
        pick(-60 + 30 * number, 20);
        move(at(-45 + 30 * number, 5));
    }
    // Types the width of the rectangle that has begun, and places it.
    void typeAndPlace(const QString &width) {
        type(width);
        press(Qt::Key_Return);
    }

    // The lines of the polygon that is shown before it is placed.
    QList<QJsonObject> previewLines() {
        QList<QJsonObject> lines;
        for (const auto &value : mode().drawing().preview())
            if (value["kind"_L1].toString() == "line"_L1 && !value["construction"_L1].toBool())
                lines << value.toObject();
        return lines;
    }
    // Whether a corner of the polygon shown is at a place of the sketch.
    bool hasCornerAt(double x, double y) {
        for (const auto &line : previewLines()) {
            const auto start = line["start"_L1].toArray();
            if (std::hypot(start[0].toDouble() - x, start[1].toDouble() - y) < 0.05)
                return true;
        }
        return false;
    }
    QAbstractButton *stepButton(const QString &name) {
        auto *button = view.findChild<QAbstractButton *>(name);
        return button && button->isVisible() ? button : nullptr;
    }
};

} // namespace

class ViewportTypingTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theLineGoesAfterThreeShapes();
    void aCountStepsByOne();
};

VIEWPORT_INIT_TEST_CASE(ViewportTypingTest)

// R-SKT-053 TC-1: the fields have frames and labels; the line shows for the first three shapes typed on, not for the fourth, again
// after Reset hints, and always in guided mode; the profile counts 3; nothing of them is over a button over the canvas.
void ViewportTypingTest::theLineGoesAfterThreeShapes() {
    Typing on;
    QCOMPARE(on.settings.typedShapes(), 0);
    for (int number = 0; number < 3; ++number) {
        on.beginRectangle(number);
        const auto fields = on.fields();
        QCOMPARE(fields.size(), 2);
        for (auto *field : fields) {
            // C1: a frame of 1 px in another colour than the field, and the label before the field.
            const auto picture = field->grab().toImage();
            const QColor edge = picture.pixelColor(0, picture.height() / 2), inside = field->palette().color(QPalette::Base);
            QVERIFY2(contrast(edge, inside) > 1.2, qPrintable(edge.name() + u" on "_s + inside.name()));
            QLabel *label = nullptr;
            for (auto *one : on.view.findChildren<QLabel *>())
                if (one->buddy() == field)
                    label = one;
            QVERIFY(label && label->isVisible());
            QCOMPARE(label->text(), field->accessibleName());
            QVERIFY(label->mapTo(&on.view, QPoint()).x() + label->width() <= field->mapTo(&on.view, QPoint()).x());
            // C1: what the pointer gives is selected, so that typing replaces it.
            QVERIFY(!field->text().isEmpty());
            QCOMPARE(field->selectedText(), field->text());
        }
        QVERIFY2(on.isHowShown(), qPrintable(u"shape %1"_s.arg(number + 1)));
        // C6: the line is in the card, and the card is in the view and off every button over it.
        const QRect card = on.card().geometry();
        QVERIFY(card.contains(QRect(on.how()->mapTo(&on.view, QPoint()), on.how()->size())));
        QVERIFY(on.view.rect().contains(card));
        for (const auto *button : on.view.findChildren<QAbstractButton *>())
            if (button->isVisible() && !on.card().isAncestorOf(button))
                QVERIFY2(!card.intersects(QRect(button->mapTo(&on.view, QPoint()), button->size())), qPrintable(button->accessibleName()));
        on.typeAndPlace(u"10"_s);
        QCOMPARE(on.shapes(u"line"_s).size(), 4 * (number + 1));
    }
    QCOMPARE(on.settings.typedShapes(), 3); // C3
    on.beginRectangle(3);
    QCOMPARE(on.fields().size(), 2);
    QVERIFY(!on.isHowShown()); // C2
    on.press(Qt::Key_Escape);

    QVERIFY(dialogCame<SettingsDialog>([&] { on.window.findChild<QAction *>(u"fileSettings"_s)->trigger(); }, [](SettingsDialog &dialog) {
        auto *reset = dialog.findChild<QPushButton *>(u"resetHints"_s);
        QVERIFY(reset);
        QVERIFY(!reset->accessibleName().isEmpty());
        reset->click();
    }));
    on.window.activateWindow(); // after the dialog
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    QCOMPARE(on.settings.typedShapes(), 0); // C3
    on.beginRectangle(3);
    QVERIFY(on.isHowShown()); // C2, again after Reset hints
    on.typeAndPlace(u"10"_s);

    for (int number = 4; number < 6; ++number) {
        on.beginRectangle(number);
        on.typeAndPlace(u"10"_s);
    }
    QCOMPARE(on.settings.typedShapes(), 3);
    on.beginRectangle(6);
    QVERIFY(!on.isHowShown());
    on.settings.setGuided(true);
    QVERIFY(on.isHowShown()); // C2, always in guided mode
    on.typeAndPlace(u"10"_s);
    QCOMPARE(on.settings.typedShapes(), 3); // no more than three
    on.beginRectangle(7);
    QVERIFY(on.isHowShown());
}

// R-SKT-053 TC-2: Up and Down, − and + change the number of sides by one, within 3 to 64, with the corner where the pointer is; the
// next polygon of the sketch starts with as many.
void ViewportTypingTest::aCountStepsByOne() {
    Typing on;
    on.tool(u"polygon"_s)->trigger();
    on.pick(0, 0);
    on.move(on.at(15, 5));
    QCOMPARE(on.previewLines().size(), 6);
    QVERIFY(on.stepButton(u"countLess"_s));
    QVERIFY(on.stepButton(u"countMore"_s));
    QVERIFY(!on.stepButton(u"countMore"_s)->accessibleName().isEmpty());
    // C4: after the field of the count.
    const auto *sides = on.fields()[1];
    QVERIFY(on.stepButton(u"countLess"_s)->mapTo(&on.view, QPoint()).x() >= sides->mapTo(&on.view, QPoint()).x() + sides->width());
    on.press(Qt::Key_Up);
    on.press(Qt::Key_Up);
    QCOMPARE(on.previewLines().size(), 8);
    QCOMPARE(on.fields()[1]->text(), u"8"_s);
    QVERIFY(on.hasCornerAt(15, 5));
    QTest::mouseClick(on.stepButton(u"countMore"_s), Qt::LeftButton);
    QCOMPARE(on.previewLines().size(), 9);
    QVERIFY(on.hasCornerAt(15, 5));
    on.press(Qt::Key_Down);
    QCOMPARE(on.previewLines().size(), 8);
    QVERIFY(on.hasCornerAt(15, 5));
    on.pick(15, 5);
    QCOMPARE(on.shapes(u"line"_s).size(), 8);

    // C5: the next polygon has as many sides.
    on.pick(60, 0);
    on.move(on.at(75, 5));
    QCOMPARE(on.fields()[1]->text(), u"8"_s);
    QCOMPARE(on.previewLines().size(), 8);
    for (int i = 0; i < 10; ++i)
        on.press(Qt::Key_Down);
    QCOMPARE(on.fields()[1]->text(), u"3"_s);
    QCOMPARE(on.previewLines().size(), 3);
    QTest::mouseClick(on.stepButton(u"countLess"_s), Qt::LeftButton);
    QCOMPARE(on.previewLines().size(), 3); // not below 3
    // A typed count steps from what was typed.
    on.press(Qt::Key_Tab);
    on.press(Qt::Key_Tab);
    on.type(u"63"_s);
    on.press(Qt::Key_Up);
    QCOMPARE(on.fields()[1]->text(), u"64"_s);
    on.press(Qt::Key_Up);
    QCOMPARE(on.fields()[1]->text(), u"64"_s); // not above 64
    QCOMPARE(on.previewLines().size(), 64);
}

QTEST_MAIN(ViewportTypingTest)
#include "viewport_typing_test.moc"
