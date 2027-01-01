// The tools Text and Engrave in the window: words with the fonts of this computer, drawing files, scales, and what the panel warns about
// and refuses (R-SKT-042 TC-5, R-FEAT-027, R-FEAT-028 TC-3 and TC-4, R-FEAT-029, SCR-MODEL-14).
#include "artwork_mode.h"
#include "artwork_panel.h"
#include "decoration_table.h"
#include "drawing_fields.h"
#include "font_letters.h"
#include "place_fields.h"
#include "preview_ghost.h"
#include "text_fields.h"
#include "theme.h"
#include "viewport_fixture.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QFontDatabase>
#include <QPushButton>
#include <QToolButton>

class ViewportArtworkTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theFontsAndTheirLetters();
    void wordsOnAFace();
    void aCharacterTheFontLacks();
    void aFontThatIsNotHere();
    void thinLinesAndThrough();
    void thePanelFitsProperties();
    void itIsDragged();
    void aDroppedDrawing();
    void aDrawingInMillimetres();
    void whatADrawingLeavesOut();
    void filesThatCannotBeUsed();
    void aSketchOnTheFace();
    void aRuler();
    void aFenceScale();
    void theStepOpensAgain();
};

VIEWPORT_INIT_TEST_CASE(ViewportArtworkTest)

namespace {

using namespace decoration_table;

const QString BOXES = u"HackCAD Test Boxes"_s; // letters, figures and signs of ASCII: it has no ß

struct Decorating : Table {
    using Table::Table;

    ArtworkMode &mode() const { return *window.findChild<ArtworkMode *>(); }
    ArtworkPanel &panel() const { return mode().panel(); }
    void start(const QString &tool = u"text"_s) {
        window.tools().start(tool);
        settleLayout();
    }
    void write(const QString &words) const { type(panel().text().words(), words); }
    static void type(QLineEdit &line, const QString &words) {
        line.setFocus();
        line.selectAll();
        if (words.isEmpty())
            QTest::keyClick(&line, Qt::Key_Delete);
        else
            line.insert(words);
        emit line.textEdited(line.text());
    }
    bool shown() const {
        return QTest::qWaitFor([this] { return mode().shownGhost().isCurrent() && (mode().shownGhost().body() || mode().shownGhost().isFailed()); }, 30000);
    }
    QPushButton &ok() const { return *panel().findChild<QPushButton *>(u"artworkOk"_s); }
    QString text(const QString &name) const {
        const auto *label = panel().findChild<QLabel *>(name);
        return label->isVisible() ? label->text() : QString();
    }
    QString problem() const { return text(u"artworkProblem"_s); }
    QString warning() const { return text(u"artworkWarning"_s); }
    Project::Feature last() const { return project.parts().first().features.last(); }
    QJsonObject settingsOf(const QString &step) const {
        const auto read = project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, step}}).toJson());
        return QJsonDocument::fromJson(read.value_or(QByteArray())).object()["settings"_L1].toObject();
    }
    bool accept() {
        const auto before = last().id;
        ok().click();
        return rebuilt(project) && last().id != before;
    }
};

bool hasBoxes() {
    static const int id = QFontDatabase::addApplicationFont(QStringLiteral(HACKCAD_TEST_FONTS "/boxes.ttf"));
    return id >= 0 && font_letters::isInstalled(BOXES);
}

const char *const WINGS = R"(<svg xmlns="http://www.w3.org/2000/svg" width="60mm" height="30mm" viewBox="0 0 60 30">
<path d="M2 2H28V28H2Z M8 8H22V22H8Z" fill-rule="evenodd"/><path d="M32 2H58V28H40" fill="none" stroke="black"/></svg>)";

} // namespace

// trace: R-SKT-042.C1, C8, C9
void ViewportArtworkTest::theFontsAndTheirLetters() {
    QVERIFY(hasBoxes());
    const auto all = font_letters::all();
    QCOMPARE(all.first(), u"Inter Bold"_s);
    QCOMPARE(font_letters::builtIn(), all.first());
    QVERIFY(all.contains(BOXES));
    QCOMPARE(all.count(all.first()), 1);
    QVERIFY(!font_letters::lettersOf(all.first(), u"A"_s)); // the core has them
    QVERIFY(!font_letters::lettersOf(u"No Such Font"_s, u"A"_s));
    const auto letters = font_letters::lettersOf(BOXES, u"aHßa"_s).value();
    QCOMPARE(letters.size(), 2); // each once, without the one it lacks
    for (const auto &one : letters) {
        const auto letter = one.toObject();
        QVERIFY(std::abs(letter["advance"_L1].toDouble() - 600.0 / 700) < 1e-3); // for a capital H of height 1
        QVERIFY(!letter["outlines"_L1].toArray().isEmpty());
    }
}

// trace: R-FEAT-028.C1, C4, R-SKT-042.TC-5
void ViewportArtworkTest::wordsOnAFace() {
    Decorating on;
    on.start();
    QCOMPARE(on.window.tools().active(), u"text"_s);
    QCOMPARE(on.hint(), u"Type text, or drop an SVG or DXF file on a face"_s); // S1
    QVERIFY(on.panel().text().words().hasFocus());
    QCOMPARE(on.panel().text().font().itemText(0), u"Inter Bold"_s);
    QVERIFY(on.panel().isRaised());
    QVERIFY(!on.ok().isEnabled());
    on.click(on.seen(100, 100));
    QVERIFY(!on.mode().face().isEmpty());
    QVERIFY(!on.ok().isEnabled()); // no words yet
    on.write(u"TOAST"_s);
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY(on.ok().isEnabled());
    QCOMPARE(on.hint(), u"Drag it to move it · it snaps to the middle of the face · Enter adds the step · Esc cancels"_s);
    QTest::keyClick(&on.panel().text().words(), Qt::Key_Return);
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.last().name, u"Text · TOAST"_s); // A1
    const auto settings = on.settingsOf(on.last().id);
    QCOMPARE(settings["words"_L1].toString(), u"TOAST"_s);
    QCOMPARE(settings["font"_L1].toString(), u"Inter Bold"_s);
    QCOMPARE(settings["depth"_L1].toDouble(), 0.6);
    QCOMPARE(settings["height"_L1].toDouble(), 12.7);
}

// trace: R-SKT-042.TC-5, C7, C8
void ViewportArtworkTest::aCharacterTheFontLacks() {
    QVERIFY(hasBoxes());
    Decorating on;
    on.start();
    on.click(on.seen(100, 100));
    font_letters::choose(on.panel().text().font(), BOXES);
    on.write(u"Maß"_s);
    QCOMPARE(on.panel().text().note(), u"ß isn't in this font; shown in the built-in font"_s);
    QVERIFY(on.shown());
    QVERIFY(on.ok().isEnabled());
    on.write(u"Mass"_s);
    QCOMPARE(on.panel().text().note(), QString());
    on.write({});
    QVERIFY(!on.ok().isEnabled());
}

// trace: R-FEAT-028.TC-3, R-SKT-042.C5
void ViewportArtworkTest::aFontThatIsNotHere() {
    QVERIFY(hasBoxes());
    Decorating on;
    auto letters = font_letters::lettersOf(BOXES, u"TOAST"_s).value();
    QVERIFY(run(on.project, u"add_artwork"_s, {{u"face"_s, on.top()}, {u"source"_s, u"text"_s}, {u"words"_s, u"TOAST"_s}, {u"font"_s, u"Bakery Sans"_s}, {u"letters"_s, letters}, {u"height"_s, 20}, {u"raise"_s, true}, {u"depth"_s, 0.6}}));
    QVERIFY(rebuilt(on.project));
    const auto step = on.last().id;
    QVERIFY(on.mode().editStep(step, u"artwork"_s, u"text"_s));
    auto &text = on.panel().text();
    QCOMPARE(text.words().text(), u"TOAST"_s);
    QVERIFY2(text.note().startsWith(u"This computer doesn't have Bakery Sans."_s), qPrintable(text.note()));
    // Another height keeps its letters.
    type(on.panel().field(u"height"_s), u"25 mm"_s);
    on.ok().click();
    QVERIFY2(rebuilt(on.project), qPrintable(on.project.problem()));
    QCOMPARE(on.settingsOf(step)["font"_L1].toString(), u"Bakery Sans"_s);
    QVERIFY(on.mode().editStep(step, u"artwork"_s, u"text"_s));
    on.write(u"TOASTER"_s);
    QCOMPARE(text.note(), u"This computer doesn't have Bakery Sans. Inter Bold is used instead."_s);
    on.ok().click();
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.settingsOf(step)["words"_L1].toString(), u"TOASTER"_s);
    QCOMPARE(on.settingsOf(step)["font"_L1].toString(), u"Inter Bold"_s);
}

// trace: R-FEAT-028.TC-4, C6, C7
void ViewportArtworkTest::thinLinesAndThrough() {
    Decorating on(u"print3d"_s, 2);
    const auto path = on.file(u"lines.svg"_s, R"(<svg xmlns="http://www.w3.org/2000/svg" width="20mm" height="10mm" viewBox="0 0 20 10"><rect x="0" y="0" width="20" height="0.3"/><rect x="0" y="5" width="20" height="5"/></svg>)");
    on.start(u"engrave"_s);
    QVERIFY(!on.panel().isRaised());
    on.mode().bringIn(path, on.seen(100, 100, 2));
    QVERIFY(QTest::qWaitFor([&] { return on.panel().drawing().hasDrawing(); }, 10000));
    type(on.panel().field(u"bit"_s), u"0.4 mm"_s);
    type(on.panel().field(u"depth"_s), u"0.5 mm"_s);
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY2(on.warning().contains(u"0.3 mm"_s), qPrintable(on.warning()));
    QVERIFY(on.ok().isEnabled());
    type(on.panel().field(u"depth"_s), u"2 mm"_s);
    QVERIFY(on.shown());
    QVERIFY2(on.problem().startsWith(u"This goes through the part"_s), qPrintable(on.problem()));
    QVERIFY(!on.ok().isEnabled());
    on.panel().through().setChecked(true);
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY(on.accept());
}

// Properties has no scroll bar at its foot: what is wider than it is cut off. (SCR-MODEL-14 E1, E3–E6, E9)
void ViewportArtworkTest::thePanelFitsProperties() {
    Decorating on;
    on.start(u"text"_s);
    for (const auto &source : {u"text"_s, u"sketch"_s, u"scale"_s, u"drawing"_s}) {
        on.panel().setSource(source);
        settleLayout();
        QVERIFY2(isWholeIn(on.panel()), qPrintable(source));
    }
    on.mode().bringIn(on.file(u"a drawing with a long name.svg"_s, R"(<svg xmlns="http://www.w3.org/2000/svg" width="20mm" height="10mm" viewBox="0 0 20 10"><rect width="5" height="5"/><path d="M10 0L15 5"/></svg>)"), on.seen(100, 100));
    QVERIFY(QTest::qWaitFor([&] { return on.panel().drawing().hasDrawing(); }, 10000));
    settleLayout();
    QVERIFY(isWholeIn(on.panel()));
    on.mode().bringIn(on.file(u"a_damaged_drawing_with_a_name_that_has_no_space.svg"_s, "<svg"), on.seen(100, 100));
    QVERIFY(QTest::qWaitFor([&] { return !on.panel().drawing().problem().isEmpty(); }, 10000));
    settleLayout();
    QVERIFY(isWholeIn(on.panel()));
}

// SCR-MODEL-14 E5
void ViewportArtworkTest::itIsDragged() {
    Decorating on;
    on.start();
    on.click(on.seen(100, 100));
    type(on.panel().field(u"height"_s), u"2 in"_s);
    on.write(u"HH"_s);
    QVERIFY(on.shown());
    on.drag(on.seen(100, 100), on.seen(130, 120));
    auto at = on.panel().place().position();
    QVERIFY2(std::abs(at.x() - 30) < 2 && std::abs(at.y() - 20) < 2, qPrintable(u"%1 %2"_s.arg(at.x()).arg(at.y())));
    QVERIFY(on.shown());
    on.drag(on.seen(130, 120), on.seen(100.5, 119.5)); // close to the middle of the width
    at = on.panel().place().position();
    QCOMPARE(at.x(), 0.0);
    QVERIFY(at.y() > 15);
    QVERIFY(on.shown());
    // Beyond the edge it is said, and nothing is blocked (S4).
    on.panel().place().setPosition({0, 95});
    QVERIFY(on.shown());
    QCOMPARE(on.warning(), u"Runs over the edge of the face."_s);
    QVERIFY(on.ok().isEnabled());
    // Beside the letters a click picks a face and drags nothing.
    on.drag(on.seen(20, 20), on.seen(60, 60));
    QCOMPARE(on.panel().place().position().y(), 95.0);
}

// trace: R-FEAT-027.C2, C3, C4, C6
void ViewportArtworkTest::aDroppedDrawing() {
    Decorating on;
    const auto path = on.file(u"wings.svg"_s, WINGS);
    QVERIFY(on.drop(path, on.seen(100, 100)));
    QCOMPARE(on.window.tools().active(), u"text"_s); // I1
    QCOMPARE(on.panel().source(), u"drawing"_s);
    QVERIFY(QTest::qWaitFor([&] { return on.panel().drawing().hasDrawing(); }, 10000));
    QVERIFY(QFile::remove(path)); // it is in the project from now on
    QCOMPARE(on.panel().drawing().fileButton().text(), u"wings.svg"_s);
    QCOMPARE(on.panel().drawing().report(), u"2 closed outlines · 1 open"_s); // E9
    QVERIFY(on.panel().drawing().reportLabel().isVisible());
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QCOMPARE(on.mode().shownGhost().marks()["open"_L1].toArray().size(), 1);
    const auto segments = [&] {
        render::View view;
        on.mode().draw(view, ViewColours());
        return view.layers.size();
    };
    const auto without = segments();
    on.panel().drawing().showButton().click();
    QVERIFY(on.panel().drawing().showsEnds());
    QCOMPARE(segments(), without + 1); // the two ends are ringed
    type(on.panel().drawing().width(), u"4 in"_s);
    QVERIFY(on.shown());
    const auto low = on.mode().shownGhost().marks()["low"_L1].toArray(), high = on.mode().shownGhost().marks()["high"_L1].toArray();
    // The whole drawing, of which the open outline is the right half, is 4 in wide around the middle; what is made is its left half.
    QVERIFY(std::abs(low[0].toDouble() + 50.8) < 0.01 && std::abs(high[0].toDouble() - (-50.8 + 101.6 * 26 / 56)) < 0.01);
    QVERIFY(on.accept());
    QCOMPARE(on.last().name, u"Drawing · wings"_s);
}

// trace: R-FEAT-027.C1, C5
void ViewportArtworkTest::aDrawingInMillimetres() {
    Decorating on(u"print3d"_s);
    on.start();
    on.click(on.seen(100, 100));
    on.panel().setSource(u"drawing"_s);
    QVERIFY(!on.ok().isEnabled());
    // Four lines of which two ends are 0.005 mm apart.
    const auto line = [](double x1, double y1, double x2, double y2) {
        return "0\nLINE\n8\n0\n10\n" + QByteArray::number(x1) + "\n20\n" + QByteArray::number(y1) + "\n11\n" + QByteArray::number(x2, 'g', 12) + "\n21\n" + QByteArray::number(y2) + "\n";
    };
    const auto path = on.file(u"plate.dxf"_s, "0\nSECTION\n2\nHEADER\n9\n$INSUNITS\n70\n4\n0\nENDSEC\n0\nSECTION\n2\nENTITIES\n" + line(0, 0, 40, 0) + line(40, 0, 40, 20) + line(40, 20, 0, 20) + line(0, 20, 0.005, 0) + "0\nENDSEC\n0\nEOF\n");
    on.panel().drawing().setAsk([&] { return path; });
    on.panel().drawing().fileButton().click();
    QVERIFY(QTest::qWaitFor([&] { return on.panel().drawing().hasDrawing(); }, 10000));
    QCOMPARE(on.panel().drawing().report(), u"0 closed outlines · 1 open"_s);
    QVERIFY(on.panel().drawing().closeGaps().isVisible());
    on.panel().drawing().closeGaps().click();
    QCOMPARE(on.panel().drawing().report(), u"1 closed outline"_s);
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QCOMPARE(on.panel().drawing().width().formula(), u"40 mm"_s);
    QVERIFY(on.accept());
}

// trace: R-FEAT-027.C8, C11
void ViewportArtworkTest::whatADrawingLeavesOut() {
    Decorating on;
    on.start();
    on.click(on.seen(100, 100));
    on.mode().bringIn(on.file(u"label.svg"_s, R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 96"><path d="M0 0H96V96H0Z"/><text x="5" y="5">Hi</text></svg>)"), on.seen(100, 100));
    QVERIFY(QTest::qWaitFor([&] { return on.panel().drawing().hasDrawing(); }, 10000));
    QCOMPARE(on.panel().drawing().report(), u"1 closed outline · 1 text left out: turn it into paths first · the file names no unit: check the width"_s);
    // What is not read as it is drawn is named, and the rest can still be used.
    on.mode().bringIn(on.file(u"plate.dxf"_s, "0\nSECTION\n2\nENTITIES\n0\nCIRCLE\n10\n5\n20\n5\n40\n3\n0\nHATCH\n91\n0\n0\nHATCH\n91\n0\n0\nENDSEC\n0\nEOF\n"), on.seen(100, 100));
    QVERIFY(QTest::qWaitFor([&] { return on.panel().drawing().report().contains(u"HATCH"_s); }, 10000));
    QVERIFY2(on.panel().drawing().report().contains(u"not read as drawn: HATCH (2)"_s), qPrintable(on.panel().drawing().report()));
    QVERIFY(on.panel().drawing().hasDrawing());
}

// trace: R-FEAT-027.C7
void ViewportArtworkTest::filesThatCannotBeUsed() {
    Decorating on;
    on.start();
    on.click(on.seen(100, 100));
    on.mode().bringIn(on.file(u"empty.svg"_s, R"(<svg xmlns="http://www.w3.org/2000/svg" width="10" height="10"/>)"), on.seen(100, 100));
    QVERIFY(QTest::qWaitFor([&] { return !on.panel().drawing().problem().isEmpty(); }, 10000));
    settleLayout();
    QCOMPARE(on.problem(), u"empty.svg: This file has no outlines: it is empty, or has only pictures."_s); // S2
    QVERIFY(!on.ok().isEnabled());
    on.mode().bringIn(on.file(u"broken.svg"_s, "<svg><path d="), on.seen(100, 100));
    QVERIFY(QTest::qWaitFor([&] { return on.problem().contains(u"SVG file"_s); }, 10000));
    on.mode().bringIn(on.folder.filePath(u"gone.svg"_s), on.seen(100, 100));
    QVERIFY(QTest::qWaitFor([&] { return !on.panel().drawing().isReading(); }, 10000));
    QVERIFY(!on.panel().drawing().hasDrawing() && !on.ok().isEnabled());
    // Another kind of file is not taken.
    QVERIFY(!on.drop(on.file(u"notes.txt"_s, "x"), on.seen(100, 100)));
    on.mode().bringIn(on.file(u"wings.svg"_s, WINGS), on.seen(100, 100));
    QVERIFY(QTest::qWaitFor([&] { return on.panel().drawing().hasDrawing(); }, 10000));
    QCOMPARE(on.problem(), QString());
    QVERIFY(on.shown());
    QVERIFY(on.ok().isEnabled());
}

void ViewportArtworkTest::aSketchOnTheFace() {
    Decorating on;
    QVERIFY(on.draw(star(80)));
    on.window.selection().set({{u"sketch-1"_s.toStdString(), render::Kind::body, 0}});
    on.start(u"engrave"_s);
    QCOMPARE(on.panel().source(), u"sketch"_s);
    QVERIFY(!on.mode().face().isEmpty()); // the one the sketch lies on
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY(on.accept());
    QCOMPARE(on.last().name, u"Engrave 1"_s);
}

// trace: R-FEAT-029.C1, C3
void ViewportArtworkTest::aRuler() {
    Decorating on;
    on.start(u"engrave"_s);
    on.panel().setSource(u"scale"_s);
    QCOMPARE(on.hint(), u"Click the face for the scale, or a round edge to set zero"_s);
    QCOMPARE(on.panel().zeroText(), u"Middle of the face"_s);
    on.click(on.seen(100, 100));
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY(on.accept());
    QCOMPARE(on.last().name, u"Scale 1"_s);
}

// trace: R-FEAT-029.C4, C5, C6
void ViewportArtworkTest::aFenceScale() {
    Decorating on(u"woodworking"_s, TOP, 600);
    QVERIFY(run(on.project, u"add_hole"_s, {{u"part"_s, u"part-1"_s}, {u"kind"_s, u"simple"_s}, {u"size"_s, u"custom"_s}, {u"diameter"_s, 38.1}, {u"through"_s, true},
                                            {u"positions"_s, QJsonArray{QJsonObject{{u"x"_s, 300}, {u"y"_s, 250}}}}, {u"face"_s, on.top()}}));
    QVERIFY(rebuilt(on.project));
    const auto direction = render::direction(render::StandardView::top);
    on.view.setCamera({{300, 300, 0}, direction.azimuth, direction.elevation, 700, false});
    settleLayout();
    on.start(u"engrave"_s);
    on.panel().setSource(u"scale"_s);
    on.panel().presetBox().setCurrentIndex(on.panel().presetBox().findData(u"fence"_s));
    QCOMPARE(on.hint(), u"Pick the bit opening to set zero · rules run toward the fence"_s);
    QCOMPARE(on.panel().field(u"length"_s).formula(), u"7 1/2 in"_s); // E7
    QCOMPARE(on.panel().field(u"tick"_s).formula(), u"1/4 in"_s);
    QCOMPARE(on.panel().field(u"numberEvery"_s).formula(), u"1 in"_s);
    QCOMPARE(on.panel().field(u"depth"_s).formula(), u"0.02 in"_s);
    QCOMPARE(on.panel().directionBox().currentText(), u"Front to back"_s);
    QVERIFY(on.panel().leftRight().isVisible() && !on.panel().leftRight().isChecked()); // E8
    QCOMPARE(on.panel().zeroText(), u"Click the bit opening"_s);
    on.click(on.seen(300 + 19.05, 250));
    QCOMPARE(on.panel().zeroText(), u"Bit opening"_s);
    QVERIFY(!on.panel().opening().isEmpty() && !on.mode().face().isEmpty());
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY(on.accept());
    QCOMPARE(on.last().name, u"Fence scale 1"_s);
}

// SCR-MODEL-14 I2
void ViewportArtworkTest::theStepOpensAgain() {
    Decorating on;
    QVERIFY(on.drop(on.file(u"wings.svg"_s, WINGS), on.seen(100, 100)));
    QVERIFY(QTest::qWaitFor([&] { return on.panel().drawing().hasDrawing(); }, 10000));
    type(on.panel().drawing().width(), u"3 in"_s);
    on.panel().place().setPosition({5, 7});
    QVERIFY(on.shown());
    QVERIFY(on.accept());
    const auto step = on.last().id;
    const auto before = on.settingsOf(step);
    QVERIFY(on.mode().editStep(step, u"artwork"_s, u"text"_s));
    QCOMPARE(on.panel().source(), u"drawing"_s);
    QCOMPARE(on.panel().drawing().fileButton().text(), u"wings.svg"_s);
    QCOMPARE(on.panel().drawing().report(), u"2 closed outlines · 1 open"_s);
    QCOMPARE(on.panel().drawing().width().formula(), u"3 in"_s);
    QCOMPARE(on.panel().place().position(), QPointF(5, 7));
    on.ok().click();
    QCOMPARE(on.settingsOf(step), before); // nothing changed, nothing sent
    QVERIFY(on.mode().editStep(step, u"artwork"_s, u"text"_s));
    on.panel().resultButton(false).click();
    on.ok().click();
    QVERIFY2(rebuilt(on.project), qPrintable(on.project.problem()));
    const auto after = on.settingsOf(step);
    QVERIFY(!after["raise"_L1].toBool());
    QCOMPARE(after["width"_L1], before["width"_L1]);
    QCOMPARE(after["x"_L1].toDouble(), 5.0);
}

QTEST_MAIN(ViewportArtworkTest)
#include "viewport_artwork_test.moc"
