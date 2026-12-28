// A line of text in an open sketch: written where a click puts it, shown as it is typed, opened again by a double-click, dragged and
// removed as one item (R-SKT-042 TC-5; F-SKT-9; SCR-SKETCH-05).
#include "font_letters.h"
#include "plane_sketch_fixture.h"
#include "sketch_text.h"
#include "sketch_text_panel.h"
#include "text_fields.h"
#include "value_field.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QFontDatabase>
#include <QPushButton>

#include <algorithm>
#include <cmath>

class ViewportSketchTextTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aTextIsWritten();
    void theFieldIsEmpty();
    void aCharacterTheFontLacks();
    void enterAndEscape();
    void aNarrowWindow();
    void itIsChanged();
    void itsFontIsNotHere();
    void itsHeightIsAParameter();
    void itIsPickedDraggedAndRemoved();
    void theOutlinesAreAProfile();
};

VIEWPORT_INIT_TEST_CASE(ViewportSketchTextTest)

namespace {

const QString BOXES = u"HackCAD Test Boxes"_s; // it has no ß

struct Writing : OnAPlane {
    Writing() { sketchOn(R"({"plane":"top"})"); }

    SketchText &tool() { return mode().text(); }
    SketchTextPanel &panel() const { return *window.findChild<SketchTextPanel *>(); }
    QLineEdit &words() const { return panel().text().words(); }
    // Puts the tool up and clicks where the text goes.
    void start(double x, double y) {
        bar().findChild<QAction *>(u"sketch-text"_s)->trigger();
        QCOMPARE(mode().tool(), u"text"_s);
        QCOMPARE(hint(), u"Click where the text goes"_s);
        QVERIFY(!panel().isVisible());
        pick(x, y);
        settleLayout();
        QVERIFY(panel().isVisible());
        QVERIFY(words().hasFocus());
    }
    void write(const QString &text) {
        words().selectAll();
        if (text.isEmpty())
            QTest::keyClick(&words(), Qt::Key_Delete);
        else
            words().insert(text);
        emit words().textEdited(words().text());
    }
    const SketchState::Text &text(int index = 0) { return sketch().texts.at(index); }
    qsizetype texts() { return sketch().texts.size(); }
    QPointF startOf(const QString &line) {
        const auto at = placeOf(sketch().entities, line, u"start"_s);
        return at ? QPointF(at->x, at->y) : QPointF(1e9, 1e9);
    }
    // What the tool draws now, and how much that is.
    std::size_t drawn() { return picture().layers.size(); }
    render::View picture() {
        render::View picture;
        picture.camera = view.camera();
        picture.size = view.pixelSize();
        picture.scale = view.devicePixelRatio();
        tool().draw(picture, viewColours(view.palette()));
        return picture;
    }
    void written(double x, double y, const QString &text) {
        start(x, y);
        write(text);
        panel().ok().click();
        QApplication::processEvents();
        QVERIFY(!panel().isVisible());
    }
};

bool hasBoxes() {
    static const int id = QFontDatabase::addApplicationFont(QStringLiteral(HACKCAD_TEST_FONTS "/boxes.ttf"));
    return id >= 0 && font_letters::isInstalled(BOXES);
}

} // namespace

// trace: R-SKT-042.C1, C4, C9
void ViewportSketchTextTest::aTextIsWritten() {
    Writing on;
    on.start(-20, 5);
    QCOMPARE(on.panel().text().font().itemText(0), u"Inter Bold"_s);
    QCOMPARE(on.panel().height().formula(), u"10 mm"_s); // a project in millimetres
    QVERIFY(on.panel().alignButton(u"left"_s).isChecked());
    on.panel().alignButton(u"centre"_s).click();
    on.write(u"POCKET"_s);
    QCOMPARE(on.texts(), 0); // OK writes it
    QCOMPARE(on.drawn(), std::size_t(1));
    on.pick(0, 0); // it goes elsewhere
    QVERIFY(on.words().hasFocus());
    QCOMPARE(on.words().text(), u"POCKET"_s);
    on.panel().ok().click();
    QApplication::processEvents();
    QCOMPARE(on.texts(), 1);
    QCOMPARE(on.text().words, u"POCKET"_s);
    QCOMPARE(on.text().font, u"Inter Bold"_s);
    QCOMPARE(on.text().align, u"centre"_s);
    const auto at = on.startOf(on.text().line);
    QVERIFY(std::hypot(at.x(), at.y()) < 0.5);
    QCOMPARE(on.mode().tool(), QString());
    QVERIFY(!on.panel().isVisible());
}

// In a narrow window the fields come over the view with the first click and leave with the tool.
void ViewportSketchTextTest::aNarrowWindow() {
    Writing on;
    on.window.resize(on.window.minimumSizeHint().width(), on.window.height());
    settleLayout();
    QVERIFY(!on.panel().parentWidget()->isVisible());
    on.view.setCamera({{0, 0, 0}, -90, 90, 200, false});
    on.start(-20, 5);
    on.write(u"POCKET"_s);
    QTest::keyClick(&on.words(), Qt::Key_Return);
    settleLayout();
    QCOMPARE(on.texts(), 1);
    QVERIFY(!on.panel().parentWidget()->isVisible());
    // A window that becomes narrow while a text is written keeps its fields.
    on.window.resize(1600, on.window.height());
    settleLayout();
    on.start(-20, 20);
    on.write(u"ARCADE"_s);
    on.window.resize(on.window.minimumSizeHint().width(), on.window.height());
    settleLayout();
    QVERIFY(on.words().isVisible());
    QTest::keyClick(&on.words(), Qt::Key_Return);
    settleLayout();
    QCOMPARE(on.texts(), 2);
    QVERIFY(!on.panel().parentWidget()->isVisible());
}

// trace: R-SKT-042.TC-5, C7
void ViewportSketchTextTest::theFieldIsEmpty() {
    Writing on;
    on.start(0, 0);
    QVERIFY(!on.panel().ok().isEnabled());
    QCOMPARE(on.words().placeholderText(), u"Type your text"_s);
    bool wasThere = false, wasGone = false; // the mark blinks where the words begin (S1)
    QVERIFY(QTest::qWaitFor([&] {
        (on.drawn() ? wasThere : wasGone) = true;
        return wasThere && (wasGone || QApplication::cursorFlashTime() <= 0);
    }));
    on.write(u"A"_s);
    QVERIFY(on.panel().ok().isEnabled());
    on.write({});
    QVERIFY(!on.panel().ok().isEnabled());
    QTest::keyClick(&on.words(), Qt::Key_Return);
    QVERIFY(on.panel().isVisible());
    QCOMPARE(on.texts(), 0);
}

// trace: R-SKT-042.TC-5, C8
void ViewportSketchTextTest::aCharacterTheFontLacks() {
    QVERIFY(hasBoxes());
    Writing on;
    on.start(0, 0);
    font_letters::choose(on.panel().text().font(), BOXES);
    on.write(u"Maß"_s);
    QCOMPARE(on.panel().text().note(), u"ß isn't in this font; shown in the built-in font"_s);
    QVERIFY(on.panel().ok().isEnabled());
    on.panel().ok().click();
    QApplication::processEvents();
    QCOMPARE(on.texts(), 1);
    QCOMPARE(on.text().words, u"Maß"_s);
    QCOMPARE(on.text().font, BOXES);
    QCOMPARE(on.text().missing, QStringList{u"ß"_s});
}

// SCR-SKETCH-05.I2
void ViewportSketchTextTest::enterAndEscape() {
    Writing on;
    on.start(0, 0);
    on.write(u"ONE"_s);
    QTest::keyClick(&on.words(), Qt::Key_Return);
    QApplication::processEvents();
    QCOMPARE(on.texts(), 1);
    on.start(0, 20);
    on.write(u"TWO"_s);
    on.press(Qt::Key_Escape);
    QVERIFY(!on.panel().isVisible());
    QCOMPARE(on.texts(), 1);
    QVERIFY(on.mode().sketch()); // the sketch stays open
    on.start(0, 20);
    on.write(u"THREE"_s);
    on.view.setFocus();
    on.press(Qt::Key_Return);
    QApplication::processEvents();
    QCOMPARE(on.texts(), 2);
}

// trace: R-SKT-042.C4, C5
void ViewportSketchTextTest::itIsChanged() {
    Writing on;
    on.written(-20, 0, u"HI"_s);
    const auto line = on.text().line;
    const auto letter = on.at(-18.5, 2); // on the H
    on.doubleClick(letter);
    QTRY_VERIFY(on.panel().isVisible());
    QCOMPARE(on.tool().edited(), line);
    QCOMPARE(on.words().text(), u"HI"_s);
    QCOMPARE(on.panel().height().formula(), on.text().height);
    const auto letters = on.picture(); // the same outlines at the same place as in the sketch
    QCOMPARE(letters.layers.size(), std::size_t(1));
    render::Vec2 low{1e9, 1e9}, high{-1e9, -1e9};
    for (const auto &piece : letters.layers.front().body->segments) {
        low = {std::min(low.x, double(piece.from[0])), std::min(low.y, double(piece.from[1]))};
        high = {std::max(high.x, double(piece.from[0])), std::max(high.y, double(piece.from[1]))};
    }
    QVERIFY(std::abs(low.x + 20) < 1.5 && std::abs(low.y) < 0.1 && std::abs(high.y - 10) < 0.1 && high.x > low.x + 8);
    on.write(u"HELLO"_s);
    on.panel().ok().click();
    QApplication::processEvents();
    QCOMPARE(on.texts(), 1);
    QCOMPARE(on.text().line, line);
    QCOMPARE(on.text().words, u"HELLO"_s);
    on.project.undo();
    QApplication::processEvents();
    QCOMPARE(on.text().words, u"HI"_s); // one step
    on.doubleClick(on.at(-18.5, 2));
    QTRY_VERIFY(on.panel().isVisible());
    on.panel().findChild<QPushButton *>(u"sketchTextCancel"_s)->click();
    QCOMPARE(on.text().words, u"HI"_s);
    QVERIFY(!on.panel().isVisible());
}

// trace: R-SKT-042.C5
void ViewportSketchTextTest::itsFontIsNotHere() {
    Writing on;
    const auto letters = R"([{"char":"T","advance":1,"outlines":[[[0,0,0.8,0],[0.8,0,0.8,1],[0.8,1,0,1],[0,1,0,0]]]}])"_ba;
    QVERIFY2(runCommand(on.project, "add_sketch_text",
                        R"({"feature":"sketch-2","words":"T","font":"Futura Nowhere","letters":)" + letters + R"(,"at":[0,0],"height":10})"),
             qPrintable(on.project.problem()));
    QApplication::processEvents();
    on.doubleClick(on.at(4, 5));
    QTRY_VERIFY(on.panel().isVisible());
    QVERIFY(on.panel().ok().isEnabled());
    on.panel().height().line()->selectAll();
    on.panel().height().line()->insert(u"20 mm"_s);
    emit on.panel().height().line()->textEdited(u"20 mm"_s);
    on.panel().ok().click(); // a new height needs no font
    QApplication::processEvents();
    QCOMPARE(on.text().font, u"Futura Nowhere"_s);
    QVERIFY(on.text().height.contains(u"20"_s));
    on.doubleClick(on.at(8, 10));
    QTRY_VERIFY(on.panel().isVisible());
    on.write(u"TT"_s);
    QCOMPARE(on.panel().text().note(), u"This computer doesn't have Futura Nowhere. Pick another font to change the words."_s); // S3
    QVERIFY(!on.panel().ok().isEnabled());
    font_letters::choose(on.panel().text().font(), font_letters::builtIn());
    QVERIFY(on.panel().ok().isEnabled());
}

// trace: R-SKT-042.C2, C10
void ViewportSketchTextTest::itsHeightIsAParameter() {
    Writing on;
    QVERIFY(runCommand(on.project, "add_parameter", R"({"name":"tall","formula":"16 mm"})"));
    on.start(0, 0);
    on.write(u"H"_s);
    on.panel().height().line()->selectAll();
    on.panel().height().line()->insert(u"tall"_s);
    emit on.panel().height().line()->textEdited(u"tall"_s);
    on.panel().ok().click();
    QApplication::processEvents();
    QCOMPARE(on.texts(), 1);
    QCOMPARE(on.text().height, u"tall"_s);
    const auto end = placeOf(on.sketch().entities, on.text().line, u"end"_s); // the line under the text is as long as a capital H is high
    QVERIFY(end && std::abs(end->x - on.startOf(on.text().line).x() - 16) < 1e-6);
}

// trace: R-SKT-042.C3
void ViewportSketchTextTest::itIsPickedDraggedAndRemoved() {
    Writing on;
    on.written(-20, 0, u"HH"_s);
    const auto before = on.startOf(on.text().line);
    on.pick(-18.5, 2); // on a letter
    QVERIFY(on.hint().startsWith(u"Double-click changes the text"_s));
    on.pull(-18.5, 2, -8.5, 12);
    QTRY_VERIFY(std::abs(on.startOf(on.text().line).x() - before.x() - 10) < 1);
    const auto after = on.startOf(on.text().line);
    QVERIFY(std::abs(after.y() - before.y() - 10) < 1);
    const auto end = placeOf(on.sketch().entities, on.text().line, u"end"_s);
    QVERIFY(end && std::abs(end->y - after.y()) < 1e-6); // it stands as it stood
    on.pick(after.x() + 1.5, after.y() + 2);
    on.press(Qt::Key_Delete);
    QApplication::processEvents();
    QCOMPARE(on.texts(), 0);
    QVERIFY(std::ranges::none_of(on.sketch().entities, [](const QJsonValue &one) { return one["id"_L1].toString() == "line-5"_L1; }));
}

// trace: R-SKT-042.C6
void ViewportSketchTextTest::theOutlinesAreAProfile() {
    Writing on;
    on.written(-10, 0, u"H"_s);
    const auto line = on.text().line;
    QVERIFY2(runCommand(on.project, "add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":[")" + line.toUtf8() + R"("],"distance":3})"),
             qPrintable(on.project.problem()));
    QVERIFY(rebuilt(on.project));
    QVERIFY(!on.view.scene().bodies().empty());
}

QTEST_MAIN(ViewportSketchTextTest)
#include "viewport_sketch_text_test.moc"
