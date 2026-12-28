// Names and formulas for the sizes of a sketch: in the fields at the pointer, and for the sizes that are there already
// (R-PRM-006 to R-PRM-008, SCR-PARAM-02, SCR-SKETCH-04).
#include "drawn_fixture.h"
#include "parameters_panel.h"
#include "parameters_tree.h"
#include "sketch_marks.h"
#include "sketch_rules.h"
#include "tolerance_mode.h"
#include "tolerance_panel.h"
#include "uses_popup.h"
#include "value_form.h"

#include <QContextMenuEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QStringList>

#include <cmath>

using namespace Qt::StringLiterals;

namespace {

// The names that the field with the focus offers.
QStringList offered(const Drawn &on) {
    QStringList texts;
    if (const auto *list = on.window.focusWidget()->findChild<QListWidget *>(); list && list->isVisible())
        for (int i = 0; i < list->count(); ++i)
            texts << list->item(i)->text();
    return texts;
}

// The formulas of the sizes of the open sketch, in their order.
QStringList formulas(Drawn &on) {
    QStringList found;
    const auto text = on.project.query(u"sketch_rules"_s, on.asked());
    const auto rules = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["rows"_L1].toArray();
    for (const auto &rule : rules)
        if (const auto formula = rule["formula"_L1].toString(); !formula.isEmpty())
            found << formula;
    return found;
}

// The largest x or y that a line has, minus the smallest.
QSizeF measured(Drawn &on) {
    QRectF all;
    for (const auto &line : on.shapes(u"line"_s))
        for (const auto *end : {"start", "end"}) {
            const auto at = point(line[QLatin1String(end)]);
            all |= QRectF(at.x, at.y, 1e-9, 1e-9);
        }
    return all.size();
}

// The row of a size, by what it is the size of.
SketchRow sizeOf(Drawn &on, const QString &label, int which = 0) {
    for (const auto &row : on.mode().rules().rows())
        if (row.label == label && which-- == 0)
            return row;
    return {};
}

// The marks as a drawn view has them.
const std::vector<SketchMarks::Mark> &marksOf(Drawn &on) {
    on.view.offScreen();
    return on.mode().marks().marks();
}

// What stands beside the shape for a size, and where.
QString textOf(Drawn &on, const SketchRow &size) {
    for (const auto &mark : marksOf(on))
        if (mark.rule == size.id())
            return mark.sign.text;
    return {};
}
QPointF markOf(Drawn &on, const SketchRow &size) {
    for (const auto &mark : marksOf(on))
        if (mark.rule == size.id())
            return mark.box.center();
    return {};
}

// The menu of a size; the one before goes.
QMenu *menuOf(Drawn &on, const SketchRow &size) {
    for (auto *open : on.view.findChildren<QMenu *>(u"sizeMenu"_s))
        delete open;
    const auto at = markOf(on, size);
    on.mouse(QEvent::MouseButtonPress, at, Qt::RightButton, Qt::RightButton);
    on.mouse(QEvent::MouseButtonRelease, at, Qt::RightButton, Qt::NoButton);
    return on.view.findChild<QMenu *>(u"sizeMenu"_s);
}
QAction *entry(const QMenu *menu, const QString &name) { return menu ? menu->findChild<QAction *>(name) : nullptr; }

// What the popup of the size under the pointer says, line by line.
QStringList uses(Drawn &on) {
    QStringList texts;
    for (const auto *label : on.view.findChild<UsesPopup *>()->findChildren<QLabel *>())
        if (label->isVisible())
            texts << label->text();
    return texts;
}

// Gives the only field of the dialog another text, and Enter.
void answer(const QDialog &dialog, const QString &text) {
    const auto fields = fieldsIn(dialog);
    QCOMPARE(fields.size(), 1);
    fields[0]->line()->selectAll();
    QTest::keyClicks(fields[0]->line(), text);
    QTest::keyClick(fields[0]->line(), Qt::Key_Return);
}

// The rectangle of the examples: the width, a distance and another parameter's formula use `wall`.
void haveWall(Drawn &on) {
    QVERIFY(add(on.project, "wall", "20 mm"));
    QVERIFY(add(on.project, "lip", "wall * 2"));
    on.have("rectangle", "[0,0],[30,40]", R"("wall","lip")");
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":"wall"})"));
}

} // namespace

class ViewportNamesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aNewNameForAWidth();
    void namesAndFormulas();
    void escKeepsTheText();
    void aNameNeedsEnter();
    void aFilletTakesAFormula();
    void aDimensionTakesAFormula();
    void sidesAreNumbers();
    void aNewNameForASize();
    void oneParameterForSeveral();
    void unequalSizesSayWhy();
    void aNamedSizeSaysItsUses();
    void aDoubleClickChangesTheParameter();
    void aFormulaChangesAlone();
    void aClashOpensTheCard();
    void keysRightAfterADoubleClick_data();
    void keysRightAfterADoubleClick();
    void whatOnlyMeasures();
    void aUseIsShown();
    void aToleranceFromTheMenu();
};

VIEWPORT_INIT_TEST_CASE(ViewportNamesTest)

// R-PRM-006 TC-1, while the rectangle is drawn
void ViewportNamesTest::aNewNameForAWidth() {
    Drawn on;
    on.press(Qt::Key_R);
    on.pick(0, 0);
    on.mouse(QEvent::MouseMove, on.at(42, 20), Qt::NoButton, Qt::NoButton);
    on.type(u"=grid"_s); // the first key comes to the view
    QCOMPARE(on.fields()[0]->text(), u"=grid"_s);
    QCOMPARE(on.reason(), u"grid is not a parameter yet. Press Enter to make it, or pick another name"_s);
    inTheDialog([](QDialog &dialog) {
        const auto fields = fieldsIn(dialog);
        QCOMPARE(fields.size(), 1);
        QCOMPARE(fields[0]->line()->text(), u"42"_s); // what the mouse gave
        QTest::keyClick(fields[0]->line(), Qt::Key_Return);
    });
    on.press(Qt::Key_Return);
    QCOMPARE(named(on.project, u"grid"_s).result.shown, u"42 mm"_s);
    QCOMPARE(on.shapes(u"line"_s).size(), 4);
    QCOMPARE(formulas(on), QStringList{u"grid"_s});
    QVERIFY(std::abs(measured(on).width() - 42) < 1e-6);
    on.project.undo(); // all of it is one step
    QVERIFY(on.shapes(u"line"_s).isEmpty());
    QVERIFY(named(on.project, u"grid"_s).id.isEmpty());
}

// R-PRM-006 C1 to C3
void ViewportNamesTest::namesAndFormulas() {
    Drawn on;
    QVERIFY(add(on.project, "width", "40 mm"));
    QVERIFY(add(on.project, "box_width", "60 mm"));
    on.press(Qt::Key_R);
    on.pick(0, 0);
    on.mouse(QEvent::MouseMove, on.at(30, 20), Qt::NoButton, Qt::NoButton);
    on.type(u"=wi"_s);
    QCOMPARE(offered(on), (QStringList{u"width   40 mm"_s, u"box_width   60 mm"_s}));
    QTest::keyClick(on.window.focusWidget(), Qt::Key_Tab); // takes the name, and stays
    QCOMPARE(on.fields()[0]->text(), u"=width"_s);
    QVERIFY(on.fields()[0]->hasFocus());
    QCOMPARE(on.reason(), u"= 40 mm"_s);
    on.press(Qt::Key_Tab);
    QVERIFY(on.fields()[1]->hasFocus());
    on.type(u"width / 2"_s); // the = is not needed
    QCOMPARE(on.reason(), u"Width = 40 mm\nHeight = 20 mm"_s);
    on.press(Qt::Key_Return); // the name is whole: one Enter is enough
    QCOMPARE(on.reason(), QString());
    QCOMPARE(formulas(on), (QStringList{u"width"_s, u"width / 2"_s}));
    QVERIFY(runCommand(on.project, "edit_parameter", R"({"parameter":")" + named(on.project, u"width"_s).id.toUtf8() + R"(","formula":"50 mm"})"));
    QVERIFY(std::abs(measured(on).width() - 50) < 1e-6);
    QVERIFY(std::abs(measured(on).height() - 25) < 1e-6);
}

// R-PRM-006 C7 and C9
void ViewportNamesTest::escKeepsTheText() {
    Drawn on;
    on.press(Qt::Key_R);
    on.pick(0, 0);
    on.mouse(QEvent::MouseMove, on.at(42, 20), Qt::NoButton, Qt::NoButton);
    on.type(u"=grid"_s);
    inTheDialog([](QDialog &dialog) { QTest::keyClick(&dialog, Qt::Key_Escape); });
    on.press(Qt::Key_Return);
    QVERIFY(named(on.project, u"grid"_s).id.isEmpty());
    QVERIFY(on.shapes(u"line"_s).isEmpty());
    QCOMPARE(on.fields().size(), 2); // the rectangle is still being drawn
    QCOMPARE(on.fields()[0]->text(), u"=grid"_s);
    // The view moves, the project changes: the text stays.
    on.view.setCamera({{0, 20, 0}, 0, 90, on.view.height() / 6.0, false});
    QVERIFY(add(on.project, "other", "3 mm"));
    QCOMPARE(on.fields()[0]->text(), u"=grid"_s);
    QVERIFY(add(on.project, "grid", "12 mm")); // somebody makes it in the panel
    on.mouse(QEvent::MouseMove, on.at(30, 20), Qt::NoButton, Qt::NoButton);
    QVERIFY(windowHasKeys(on.window));
    on.fields()[0]->setFocus();
    on.press(Qt::Key_Return);
    QCOMPARE(on.reason(), QString());
    QCOMPARE(formulas(on), QStringList{u"grid"_s});
}

// A click does not make a parameter of a name that may be mistyped.
void ViewportNamesTest::aNameNeedsEnter() {
    Drawn on;
    QVERIFY(add(on.project, "wall", "2 mm"));
    on.press(Qt::Key_R);
    on.pick(0, 0);
    on.mouse(QEvent::MouseMove, on.at(42, 20), Qt::NoButton, Qt::NoButton);
    on.type(u"=wal * 2"_s);
    on.pick(30, 20);
    QVERIFY(on.shapes(u"line"_s).isEmpty());
    QCOMPARE(readParameters(on.project).size(), 1);
    QCOMPARE(on.fields()[0]->text(), u"=wal * 2"_s);
    QVERIFY(on.reason().startsWith(u"wal is not a parameter yet"_s));
    // A formula that no value would help is only explained.
    on.fields()[0]->setFocus();
    on.fields()[0]->selectAll();
    on.type(u"=wall +"_s);
    on.press(Qt::Key_Return);
    QVERIFY2(on.reason().contains(u"after 'wall +'"_s), qPrintable(on.reason()));
    QVERIFY(on.shapes(u"line"_s).isEmpty());
    on.press(Qt::Key_Escape); // gives the size of the mouse back
    QVERIFY(!on.fields()[0]->text().contains(u"wall"_s));
    QCOMPARE(on.fields().size(), 2);
}

// R-PRM-006 TC-3 for the tools that change a sketch
void ViewportNamesTest::aFilletTakesAFormula() {
    Drawn on;
    QVERIFY(add(on.project, "wall", "2 mm"));
    on.have("rectangle", "[0,0],[40,20]", "40,20");
    on.tool(u"fillet"_s)->trigger();
    on.pick(40, 20);
    QCOMPARE(on.fields().size(), 1);
    on.type(u"=wall*2"_s);
    QCOMPARE(on.reason(), u"= 4 mm"_s);
    on.press(Qt::Key_Return);
    QCOMPARE(formulas(on), QStringList{u"wall*2"_s});
    QCOMPARE(on.shapes(u"arc"_s).size(), 1);
    on.pick(0, 0);
    on.type(u"=round"_s); // a new name here as well
    inTheDialog([](QDialog &dialog) {
        auto *line = fieldsIn(dialog)[0]->line();
        line->selectAll();
        QTest::keyClicks(line, u"3"_s);
        QTest::keyClick(line, Qt::Key_Return);
    });
    on.press(Qt::Key_Return);
    QCOMPARE(formulas(on), (QStringList{u"wall*2"_s, u"round"_s}));
    QCOMPARE(named(on.project, u"round"_s).result.shown, u"3 mm"_s);
}

// R-PRM-006 TC-3 for a dimension of a sketch, and what is typed there while it is wrong
void ViewportNamesTest::aDimensionTakesAFormula() {
    Drawn on;
    QVERIFY(add(on.project, "wall", "2 mm"));
    on.have("rectangle", "[0,0],[40,20]", "");
    on.press(Qt::Key_D);
    on.pick(40, 10);
    on.pick(55, 10);
    on.type(u"=wall * 2"_s);
    QLabel *result = nullptr;
    for (auto *label : on.inPlace()->findChildren<QLabel *>())
        if (label->isVisible() && label->text() == u"= 4 mm"_s)
            result = label;
    QVERIFY(result);
    on.press(Qt::Key_Return);
    QCOMPARE(formulas(on), QStringList{u"wall * 2"_s});
    QVERIFY(std::abs(measured(on).height() - 4) < 1e-6);
}

// The number of sides takes no name yet, and says so instead of taking the number only.
void ViewportNamesTest::sidesAreNumbers() {
    Drawn on;
    QVERIFY(add(on.project, "n", "5", "number"));
    on.tool(u"polygon"_s)->trigger();
    on.pick(0, 0);
    on.mouse(QEvent::MouseMove, on.at(20, 0), Qt::NoButton, Qt::NoButton);
    QCOMPARE(on.fields().size(), 2);
    on.press(Qt::Key_Tab);
    on.press(Qt::Key_Tab);
    on.type(u"=n"_s);
    on.press(Qt::Key_Return);
    QCOMPARE(on.reason(), u"This number can't follow a formula yet. Type a whole number"_s);
    QVERIFY(on.shapes(u"line"_s).isEmpty());
    on.fields()[1]->setFocus();
    on.fields()[1]->selectAll();
    on.type(u"=5"_s);
    on.press(Qt::Key_Return);
    QCOMPARE(on.shapes(u"line"_s).size(), 5);
}

// R-PRM-006 TC-1 for a size that is there already
void ViewportNamesTest::aNewNameForASize() {
    Drawn on;
    on.have("rectangle", "[0,0],[42,20]", "42,20");
    const auto width = sizeOf(on, u"width"_s);
    QCOMPARE(textOf(on, width), u"42"_s);
    on.doubleClick(markOf(on, width));
    QVERIFY(on.line());
    QCOMPARE(on.inPlace()->accessibleName(), u"Width"_s);
    QCOMPARE(on.line()->text(), u"42"_s);
    inTheDialog([](QDialog &question) { answer(question, u"45"_s); });
    on.answer(u"=grid"_s);
    QTRY_COMPARE(formulas(on), QStringList{u"grid"_s});
    QCOMPARE(textOf(on, width), u"grid = 45 mm"_s);
    QCOMPARE(named(on.project, u"grid"_s).result.shown, u"45 mm"_s);
    QVERIFY(std::abs(measured(on).width() - 45) < 1e-6);
    QVERIFY(!on.inPlace());
    on.project.undo();
    QCOMPARE(textOf(on, width), u"42"_s);
    QVERIFY(named(on.project, u"grid"_s).id.isEmpty());
}

// R-PRM-007 TC-3
void ViewportNamesTest::oneParameterForSeveral() {
    Drawn on;
    for (const auto *points : {"[-40,0],[-38,0]", "[0,0],[2,0]", "[40,0],[42,0]"})
        on.have("circle", points, "3.4");
    // 3.4 mm holes are 14 px across at the usual 4 px/mm and their sizes give way (R-SKT-046): closer, at 8 px/mm, they are drawn.
    on.view.setCamera({{0, 20, 0}, 0, 90, on.view.height() / 8.0, false});
    const auto hole = [&](int which) { return sizeOf(on, u"diameter"_s, which); };
    on.click(markOf(on, hole(0)));
    on.click(markOf(on, hole(1)), Qt::ShiftModifier);
    on.click(markOf(on, hole(2)), Qt::ShiftModifier);
    QCOMPARE(on.mode().rules().allChosen().size(), 3);
    auto *menu = menuOf(on, hole(1)); // one of them: all stay chosen
    QCOMPARE(on.mode().rules().allChosen().size(), 3);
    QVERIFY(!entry(menu, u"makeParameter"_s)->isEnabled());
    QCOMPARE(entry(menu, u"makeParameter"_s)->text(), u"Make parameter · 3 sizes are chosen: let them use one"_s);
    inTheDialog([](QDialog &dialog) {
        auto *name = dialog.findChild<QLineEdit *>(u"DLG-PARAM-01.E3"_s);
        QVERIFY(name);
        const auto *note = dialog.findChild<QLabel *>(u"newParameterNote"_s);
        QVERIFY(note);
        QCOMPARE(note->text(), u"3 sizes will use it"_s);
        name->selectAll();
        QTest::keyClicks(name, u"screw_d"_s);
        QTest::keyClick(name, Qt::Key_Return);
    });
    entry(menu, u"newParameter"_s)->trigger();
    QCOMPARE(formulas(on), (QStringList{u"screw_d"_s, u"screw_d"_s, u"screw_d"_s}));
    QCOMPARE(named(on.project, u"screw_d"_s).result.shown, u"3.4 mm"_s);
    QVERIFY(runCommand(on.project, "edit_parameter", R"({"parameter":")" + named(on.project, u"screw_d"_s).id.toUtf8() + R"(","formula":"4.5"})"));
    for (int i = 0; i < 3; ++i)
        QCOMPARE(hole(i).size, u"Ø4.5 mm"_s);
    on.project.undo();
    on.project.undo(); // one step for all three
    QVERIFY(formulas(on).isEmpty());
    QVERIFY(readParameters(on.project).isEmpty());
    // Delete takes all that are chosen, in one step as well.
    on.press(Qt::Key_Delete);
    QVERIFY(sizeOf(on, u"diameter"_s).rules.isEmpty());
    on.project.undo();
    QVERIFY(!hole(2).rules.isEmpty());
}

// R-PRM-007 TC-4, and one that exists
void ViewportNamesTest::unequalSizesSayWhy() {
    Drawn on;
    QVERIFY(add(on.project, "bolt", "6 mm"));
    QVERIFY(add(on.project, "tilt", "15", "angle"));
    on.have("circle", "[-30,0],[-26,0]", "8");
    on.have("circle", "[30,0],[35,0]", "10");
    // 3.4 mm holes are 14 px across at the usual 4 px/mm and their sizes give way (R-SKT-046): closer, at 8 px/mm, they are drawn.
    on.view.setCamera({{0, 20, 0}, 0, 90, on.view.height() / 8.0, false});
    const auto hole = [&](int which) { return sizeOf(on, u"diameter"_s, which); };
    on.click(markOf(on, hole(0)));
    on.click(markOf(on, hole(1)), Qt::ShiftModifier);
    auto *menu = menuOf(on, hole(0));
    auto *one = menu->findChild<QMenu *>(u"useOneParameter"_s);
    QVERIFY(!one->menuAction()->isEnabled());
    QCOMPARE(one->menuAction()->text(), u"Use one parameter · These sizes aren't equal: 8 and 10"_s);
    on.click(markOf(on, hole(1)));
    QCOMPARE(on.mode().rules().allChosen().size(), 1);
    menu = menuOf(on, hole(1));
    one = menu->findChild<QMenu *>(u"useOneParameter"_s);
    QVERIFY(one->menuAction()->isEnabled());
    const auto offered = one->findChildren<QAction *>(u"useParameter"_s);
    QCOMPARE(offered.size(), 1); // no angle for a length
    offered[0]->trigger();
    QCOMPARE(textOf(on, hole(1)), u"bolt = Ø6 mm"_s);
}

// R-PRM-008 TC-3
void ViewportNamesTest::aNamedSizeSaysItsUses() {
    Drawn on;
    haveWall(on);
    const auto width = sizeOf(on, u"width"_s);
    QCOMPARE(textOf(on, width), u"wall = 20 mm"_s);
    on.move(markOf(on, width));
    auto *popup = on.view.findChild<UsesPopup *>();
    QVERIFY(!popup->isVisible());
    QTRY_VERIFY(popup->isVisible());
    const auto said = uses(on).join(u'\n');
    QVERIFY2(said.contains(u"Extrude 1 distance"_s), qPrintable(said));
    QVERIFY2(said.contains(u"lip"_s), qPrintable(said));
    QVERIFY2(!said.contains(u"width"_s), qPrintable(said)); // not the one that it is about
    on.move(on.at(-60, -60));
    QTRY_VERIFY(!popup->isVisible());
    // The list says it too, for those who cannot see the purple.
    bool isSaid = false;
    for (const auto *row : on.window.findChildren<QWidget *>())
        isSaid = isSaid || row->accessibleName().endsWith(u", from parameter wall"_s);
    QVERIFY(isSaid);
    // Nothing may be left behind when the sketch is closed while it is open.
    on.move(markOf(on, width));
    QTRY_VERIFY(popup->isVisible());
    on.mode().finish();
    QVERIFY(!popup->isVisible());
}

// R-PRM-008 TC-4
void ViewportNamesTest::aDoubleClickChangesTheParameter() {
    Drawn on;
    haveWall(on);
    const auto width = [&] { return sizeOf(on, u"width"_s); };
    on.doubleClick(markOf(on, width()));
    QVERIFY(on.line());
    QCOMPARE(on.inPlace()->accessibleName(), u"wall"_s);
    on.answer(u"30"_s);
    QTRY_COMPARE(named(on.project, u"wall"_s).result.shown, u"30 mm"_s);
    QCOMPARE(textOf(on, width()), u"wall = 30 mm"_s);
    QCOMPARE(named(on.project, u"wall"_s).uses.size(), 3);
    auto *menu = menuOf(on, width());
    QVERIFY(entry(menu, u"changeSize"_s)->isEnabled());
    QCOMPARE(entry(menu, u"changeSize"_s)->text(), u"Change only this size…"_s);
    entry(menu, u"changeSize"_s)->trigger();
    on.answer(u"24"_s);
    QCOMPARE(textOf(on, width()), u"24"_s);
    QCOMPARE(named(on.project, u"wall"_s).result.shown, u"30 mm"_s);
    QCOMPARE(named(on.project, u"wall"_s).uses.size(), 2);
}

// SCR-MACH-02.I1: the menu of a size opens the tool with this size, and the sketch stays open.
void ViewportNamesTest::aToleranceFromTheMenu() {
    Drawn on;
    haveWall(on);
    auto *tolerance = entry(menuOf(on, sizeOf(on, u"width"_s)), u"tolerance"_s);
    QVERIFY(tolerance && tolerance->isEnabled());
    tolerance->trigger();
    const auto *mode = on.window.findChild<ToleranceMode *>();
    QVERIFY(mode->isOn());
    QVERIFY(mode->panel().isVisible());
    QVERIFY(!on.window.tools().held().isEmpty());
}

// A formula is no parameter: only its own size changes, and Make parameter keeps it (R-PRM-007 TC-2 in the view).
void ViewportNamesTest::aFormulaChangesAlone() {
    Drawn on;
    QVERIFY(add(on.project, "width", "40 mm"));
    on.have("rectangle", "[0,0],[30,40]", R"("width / 2 + 0 + 0 + 0 + 0 + 0 + 0 + 0",10)");
    const auto width = [&] { return sizeOf(on, u"width"_s); };
    QCOMPARE(textOf(on, width()), u"width / 2 + 0 + 0 + 0 + 0 +… = 20 mm"_s); // cut, and whole in the popup
    on.move(markOf(on, width()));
    QTRY_VERIFY(on.view.findChild<UsesPopup *>()->isVisible());
    QVERIFY(uses(on).join(u'\n').contains(u"width / 2 + 0 + 0 + 0 + 0 + 0 + 0 + 0 = 20 mm"_s));
    on.doubleClick(markOf(on, width()));
    on.answer(u"width / 4"_s);
    QTRY_COMPARE(textOf(on, width()), u"width / 4 = 10 mm"_s);
    QCOMPARE(named(on.project, u"width"_s).result.shown, u"40 mm"_s);
    auto *menu = menuOf(on, width());
    inTheDialog([](QDialog &dialog) {
        auto *name = dialog.findChild<QLineEdit *>(u"DLG-PARAM-01.E3"_s);
        name->selectAll();
        QTest::keyClicks(name, u"quarter"_s);
        QTest::keyClick(name, Qt::Key_Return);
    });
    entry(menu, u"makeParameter"_s)->trigger();
    QCOMPARE(named(on.project, u"quarter"_s).text, u"width / 4"_s);
    QCOMPARE(textOf(on, width()), u"quarter = 10 mm"_s);
}

// A size that fights another rule gets the card, with a formula as well as with a number.
void ViewportNamesTest::aClashOpensTheCard() {
    Drawn on;
    QVERIFY(add(on.project, "wall", "25 mm"));
    on.openWith(R"({"id":"line-1","kind":"line","start":[0,0],"end":[20,0]})",
                R"({"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":20},
                   {"id":"p-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[0,0]},
                   {"id":"p-2","type":"lock","refs":[{"entity":"line-1","at":"end"}],"locked":[20,0]})");
    auto &rules = on.mode().rules();
    const auto before = rules.rows();
    on.doubleClick(markOf(on, before.first()));
    on.answer(u"wall"_s);
    QTRY_VERIFY(rules.question());
    QCOMPARE(rules.rows(), before); // nothing has changed yet
}

// Who types on at once after a double-click types into the field of the size, and does nothing to the sketch.
void ViewportNamesTest::keysRightAfterADoubleClick_data() {
    QTest::addColumn<Qt::Key>("key");
    QTest::addColumn<Qt::KeyboardModifiers>("held");
    QTest::addColumn<bool>("isOpen");
    QTest::newRow("enter") << Qt::Key_Return << Qt::KeyboardModifiers() << false;
    QTest::newRow("enter of the keypad") << Qt::Key_Enter << Qt::KeyboardModifiers(Qt::KeypadModifier) << false;
    QTest::newRow("remove the size") << Qt::Key_Delete << Qt::KeyboardModifiers() << true;
    QTest::newRow("a tool") << Qt::Key_L << Qt::KeyboardModifiers() << true;
    QTest::newRow("undo") << Qt::Key_Z << Qt::KeyboardModifiers(Qt::ControlModifier) << true;
}

void ViewportNamesTest::keysRightAfterADoubleClick() {
    QFETCH(const Qt::Key, key);
    QFETCH(const Qt::KeyboardModifiers, held);
    QFETCH(const bool, isOpen);
    Drawn on;
    on.have("rectangle", "[0,0],[42,20]", "42,20");
    const auto tool = on.mode().tool();
    on.doubleClick(markOf(on, sizeOf(on, u"width"_s)));
    QTest::keyClick(on.window.windowHandle(), key, held); // to the window, as the system does it, and not to a widget
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.mode().tool(), tool);
    QCOMPARE(textOf(on, sizeOf(on, u"width"_s)), u"42"_s);
    QCOMPARE(on.inPlace() != nullptr, isOpen);
    if (key != Qt::Key_Return)
        return;
    QTest::keyClick(on.window.windowHandle(), key, held); // the same key, when nobody is asked
    QVERIFY(!on.mode().sketch());
}

// A size that only measures says so, and takes no name.
void ViewportNamesTest::whatOnlyMeasures() {
    Drawn on;
    on.have("rectangle", "[0,0],[42,20]", "42,20");
    QVERIFY2(runCommand(on.project, "add_rule",
                        R"({"feature":"sketch-1","type":"length","items":[{"entity":")" + on.shapes(u"line"_s)[2]["id"_L1].toString().toUtf8() +
                            R"("}],"value":42,"measure":true})"),
             qPrintable(on.project.problem()));
    SketchRow measure;
    for (const auto &row : on.mode().rules().rows())
        if (row.isDimension() && !row.driving)
            measure = row;
    QCOMPARE(measure.size, u"(42 mm)"_s);
    auto *menu = menuOf(on, measure);
    for (const auto *action : {entry(menu, u"makeParameter"_s), entry(menu, u"changeSize"_s), menu->findChild<QMenu *>(u"useOneParameter"_s)->menuAction()}) {
        QVERIFY(!action->isEnabled());
        QVERIFY2(action->text().endsWith(u" · This size only measures"_s), qPrintable(action->text()));
    }
    QVERIFY(entry(menu, u"removeRule"_s)->isEnabled());
}

// R-PRM-008 C3: the panel shows where a value is used, and what is open there.
void ViewportNamesTest::aUseIsShown() {
    Drawn on;
    haveWall(on);
    const auto wall = named(on.project, u"wall"_s), lip = named(on.project, u"lip"_s);
    const auto useIn = [&wall](const QString &feature) {
        for (const auto &use : wall.uses)
            if (use.id == feature)
                return use;
        return ParameterShown::Use{};
    };
    const auto show = [&on](const ParameterShown::Use &use) {
        on.project.showPlace(use.id, use.field);
        QCoreApplication::processEvents();
    };
    auto *panel = on.window.findChild<ParametersPanel *>();
    // The open sketch stays open: the value of a parameter is asked for over it.
    inTheDialog([](QDialog &dialog) {
        QCOMPARE(fieldsIn(dialog).first()->line()->text(), u"wall * 2"_s);
        dialog.reject();
    });
    show(useIn(lip.id));
    QVERIFY(on.mode().sketch());
    QVERIFY(!panel->isVisible());
    // A feature that is no sketch ends it.
    show(useIn(u"extrude-1"_s));
    QVERIFY(!on.mode().sketch());
    QCOMPARE(on.selected().size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(on.selected()[0].body), u"extrude-1"_s);
    show(useIn(lip.id));
    QVERIFY(panel->isVisible());
    QVERIFY(panel->findChild<ParametersTree *>()->rowOf(lip.id)->isSelected());
    // A size of a sketch opens it, with the size chosen.
    const auto size = useIn(u"sketch-1"_s);
    show(size);
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.mode().rules().chosen(), size.field);
    QVERIFY(!size.field.isEmpty());
    QVERIFY(!panel->isVisible());
}

QTEST_MAIN(ViewportNamesTest)
#include "viewport_names_test.moc"
