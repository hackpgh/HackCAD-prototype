// Linked sketches in the window: placing one, their chips and menus, the banner over their source, what is grey because it would be
// a loop, and the question before a source is deleted (R-SKT-043 TC-1, TC-2, R-SKT-044 TC-1, TC-3, SCR-SKETCH-06, SCR-SKETCH-07).
#include "dialogs.h"
#include "linked_holes.h"
#include "model_tree.h"
#include "sketch_copy_mode.h"
#include "sketch_in_place.h"
#include "sketch_links.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "sketch_shelf.h"
#include "timeline.h"
#include "timeline_step.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAction>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTabWidget>
#include <QToolButton>
#include <QTreeWidget>

#include <QContextMenuEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cmath>
#include <memory>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

using linked_holes::quoted;

struct Shop : Opened, linked_holes::Blocks {
    Shop() : Opened({}, {1700, 1000}) {
        [&] { QVERIFY(make(project)); }();
        [&] { QVERIFY(rebuilt(project)); }();
        frame().setWorkspace(WorkspaceFrame::Model);
        settleLayout();
    }
    WorkspaceFrame &frame() { return *window.findChild<WorkspaceFrame *>(); }
    Timeline &timeline() { return *window.findChild<Timeline *>(); }
    ModelTree &tree() { return *window.findChild<ModelTree *>(); }
    SketchShelf &shelf() { return tree().shelf(); }
    SketchInPlace &inPlace() { return *frame().modes().find<SketchPart>()->inPlace(); }
    SketchCopyMode &copying() { return *frame().modes().find<SketchCopyMode>(); }
    template <typename Widget> Widget *child(const QString &name) { return window.findChild<Widget *>(name); }
    // The first chip in the tree. A chip that was replaced is there until its deletion is handled, which no test loop does by itself.
    QToolButton *chip() {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        return tree().findChild<QToolButton *>(u"sourceChip"_s);
    }
    void select(const QString &id) { window.selection().set({Item{id.toStdString(), Kind::body, 0}}); }
    QStringList selectedIds() {
        QStringList ids;
        for (const auto &item : selected())
            ids << QString::fromStdString(item.body);
        return ids;
    }
    Vec2 centre(const QString &sketch, int circle) const {
        const auto read = readSketch(project, sketch);
        if (!read)
            return {};
        const auto at = read->entities[circle - 1].toObject()[u"center"_s].toArray();
        return {at[0].toDouble(), at[1].toDouble()};
    }
    double spacing(const QString &sketch) const { return length(centre(sketch, 2) - centre(sketch, 1)); }
    // The volumes of the blocks as they are in the view.
    std::vector<double> volumes() {
        [&] { QVERIFY(rebuilt(project)); }();
        std::vector<double> all;
        for (const auto &block : blocks) {
            const auto *body = view.scene().find(block.toStdString());
            all.push_back(body ? volumeOf(*body) : 0);
        }
        return all;
    }
    // Where a point of a sketch on a block is in the view; a sketch starts in the middle of its face.
    QPointF onTop(const Vec2 &at) const { return seen({at.x + 30, at.y + 30, 5}); }
    // Shows the model, seen from above, with the drawing of a sketch selected.
    void showFromAbove(const QString &sketch) {
        select(sketch);
        look(StandardView::top, {30, 30, 5}, 100, false);
        view.grab();
        QTRY_VERIFY(!inPlace().shown().empty() && inPlace().shown().front().id == sketch);
    }
};

// Whether the holes stand 5 mm deep, by volume, as far as triangles tell.
bool isNear(const std::vector<double> &a, const std::vector<double> &b, std::size_t from = 0) {
    for (std::size_t i = from; i < a.size(); ++i)
        if (std::abs(a[i] - b[i]) > 1e-3)
            return false;
    return a.size() == b.size();
}

QAction *entry(QMenu &menu, const QString &name) { return menu.findChild<QAction *>(name, Qt::FindDirectChildrenOnly); }

} // namespace

class SketchLinkTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void oneChangeReachesThreeParts();
    void anInstanceIsPlacedAndNotEdited();
    void placesALinkedOneFromItsCard();
    void unlinksFromItsMenu();
    void aBrokenSourceTurnsTheChipRed();
    void greyWhereItWouldBeALoop();
    void asksBeforeASharedSketchGoes();
    void asksBeforeThePartOfASharedSketchGoes();
};

VIEWPORT_INIT_TEST_CASE(SketchLinkTest)

// R-SKT-043 TC-1: a double click on the instance in Bracket opens the pattern in Plate, which says that three parts change with it.
void SketchLinkTest::oneChangeReachesThreeParts() {
    Shop on;
    QVERIFY(!on.child<QWidget>(u"SCR-SKETCH-07.E3"_s)->isVisible());
    on.showFromAbove(on.instances[0]);
    on.doubleClick(on.onTop({-20, -20}));
    QTRY_VERIFY(on.frame().sketchMode().sketch());
    QCOMPARE(on.frame().sketchMode().sketch()->id, on.source);
    auto *banner = on.child<QWidget>(u"SCR-SKETCH-07.E3"_s);
    QVERIFY(banner->isVisible());
    QCOMPARE(on.child<QLabel>(u"changesAffect"_s)->text(), u"Changes affect 3 parts"_s);
    QCOMPARE(banner->accessibleDescription(), u"Bracket, Cover, Lid"_s);
    runCommand(on.project, "change_rule", R"({"feature":)" + quoted(on.source) + R"(,"rule":"gap","value":35})");
    on.frame().sketchMode().finish();
    QTRY_VERIFY(!banner->isVisible());
    QVERIFY(rebuilt(on.project));
    for (const auto &sketch : QStringList{on.source} + on.instances)
        QVERIFY2(std::abs(on.spacing(sketch) - 35) < 1e-6, qPrintable(sketch + u' ' + QString::number(on.spacing(sketch))));
}

// R-SKT-043 TC-2: a hole of an instance cannot be dragged, the whole turns, and the chip leads to the source.
void SketchLinkTest::anInstanceIsPlacedAndNotEdited() {
    Shop on;
    const auto instance = on.instances[0];
    const auto words = u"Linked · Hole pattern in Plate"_s;
    on.showFromAbove(instance);
    const auto before = on.centre(instance, 2);
    on.drag(Qt::LeftButton, on.onTop({11, -20}), on.onTop({15, -10}));
    QVERIFY(length(on.centre(instance, 2) - before) < 1e-9);

    // Its chips: in the view, in the tree and in the history.
    on.showFromAbove(instance);
    QCOMPARE(on.inPlace().shown().front().label, words);
    auto *spoken = on.child<QLabel>(u"SCR-SKETCH-07.E1"_s);
    QTRY_VERIFY(spoken || (spoken = on.child<QLabel>(u"SCR-SKETCH-07.E1"_s)));
    QCOMPARE(spoken->accessibleName(), u"Linked sketch, source Hole pattern in Plate"_s);
    on.click(on.inPlace().shown().front().labelPlace.center());
    QCOMPARE(on.selectedIds(), QStringList{on.source});

    auto *chip = on.chip();
    QVERIFY(chip);
    QVERIFY2(chip->toolTip().startsWith(words), qPrintable(chip->toolTip()));
    on.select(instance);
    chip->click();
    QTRY_COMPARE(on.selectedIds(), QStringList{on.source});

    on.select(instance);
    QTRY_VERIFY(on.timeline().button(instance));
    auto *step = dynamic_cast<TimelineStep *>(on.timeline().button(instance));
    QVERIFY(step);
    QVERIFY2(step->accessibleDescription().contains(u"Linked sketch, source Hole pattern in Plate"_s), qPrintable(step->accessibleDescription()));
    QTest::mouseClick(step, Qt::LeftButton, {}, step->chainRect().center());
    QTRY_COMPARE(on.selectedIds(), QStringList{on.source});

    // Place again… turns the whole instance by 90° around its first hole.
    const std::unique_ptr<QMenu> menu(on.tree().rowMenu(instance));
    auto *place = entry(*menu, u"placeAgain"_s);
    QVERIFY(place);
    place->trigger();
    QTRY_VERIFY(on.copying().isPlacing());
    QVERIFY(!on.child<QWidget>(u"copyAnchor"_s)->isVisible());
    QTest::mouseClick(on.child<QPushButton>(u"copyRotate"_s), Qt::LeftButton);
    QTest::mouseClick(on.child<QPushButton>(u"copyOk"_s), Qt::LeftButton);
    QTRY_VERIFY(!on.copying().isActive());
    QVERIFY(length(on.centre(instance, 1) - Vec2{-20, -20}) < 1e-6);
    QVERIFY(length(on.centre(instance, 2) - Vec2{-20, 11}) < 1e-6);
    QVERIFY(length(on.centre(instance, 4) - Vec2{-51, -20}) < 1e-6);
    QVERIFY(length(on.centre(on.source, 2) - Vec2{11, -20}) < 1e-6);
    QVERIFY(linkOf(on.project, instance));
}

// R-SKT-043 C1: Use here ▸ Linked on the card, a face and a click make an instance.
void SketchLinkTest::placesALinkedOneFromItsCard() {
    Shop on;
    on.child<QTabWidget>(u"SCR-SHELL-02.E5"_s)->setCurrentIndex(1);
    settleLayout();
    on.timeline().showPart(on.parts[1]);
    auto &cards = *on.child<QTreeWidget>(u"sketches"_s);
    for (int i = 0; i < cards.topLevelItemCount(); ++i)
        if (cards.topLevelItem(i)->data(0, Qt::UserRole).toString() == on.source)
            cards.setCurrentItem(cards.topLevelItem(i), 0, QItemSelectionModel::ClearAndSelect);
    auto *linked = on.child<QPushButton>(u"useLinked"_s);
    QTRY_VERIFY(linked->isVisible() && linked->isEnabled());
    QTest::mouseClick(linked, Qt::LeftButton);
    QVERIFY(on.copying().isActive());
    on.look(StandardView::top, {30, 30, 5}, 100, false);
    on.click(on.onTop({0, 0}));
    QTRY_VERIFY2(on.copying().isPlacing(), qPrintable(on.copying().hint().value_or(QString())));
    const auto count = on.project.parts();
    QTest::keyClick(&on.view, Qt::Key_Return);
    QTRY_VERIFY(!on.copying().isActive());
    int more = 0;
    for (qsizetype i = 0; i < count.size(); ++i)
        if (on.project.parts()[i].features.size() > count[i].features.size()) {
            ++more;
            QCOMPARE(linkOf(on.project, on.project.parts()[i].features.last().id).sketch, on.source);
        }
    QCOMPARE(more, 1);
}

// SCR-SKETCH-07.E2: Unlink in the menu of the tree, of the history and of the view; one undo links it again.
void SketchLinkTest::unlinksFromItsMenu() {
    Shop on;
    const auto instance = on.instances[2];
    const auto before = on.volumes();
    const std::unique_ptr<QMenu> tree(on.tree().rowMenu(instance));
    QVERIFY(entry(*tree, u"SCR-SKETCH-07.E2"_s));
    entry(*tree, u"SCR-SKETCH-07.E2"_s)->trigger();
    QTRY_VERIFY(!linkOf(on.project, instance));
    QVERIFY(isNear(on.volumes(), before));
    on.child<QAction>(u"editUndo"_s)->trigger();
    QTRY_VERIFY(linkOf(on.project, instance));

    on.showFromAbove(instance);
    const std::unique_ptr<QMenu> history(on.timeline().menu(instance));
    QVERIFY(entry(*history, u"SCR-SKETCH-07.E2"_s));
    const auto at = on.inPlace().shown().front().labelPlace.center().toPoint();
    QContextMenuEvent event(QContextMenuEvent::Mouse, at, on.view.mapToGlobal(at));
    QApplication::sendEvent(&on.view, &event);
    auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    QVERIFY(menu && entry(*menu, u"SCR-SKETCH-07.E2"_s));
    entry(*menu, u"SCR-SKETCH-07.E2"_s)->trigger();
    menu->close();
    QTRY_VERIFY(!linkOf(on.project, instance));
    const std::unique_ptr<QMenu> after(on.tree().rowMenu(instance));
    QVERIFY(!entry(*after, u"SCR-SKETCH-07.E2"_s));
}

// SCR-SKETCH-07.S2: when the source cannot be solved, the instance keeps its shape and its chips say why, in red.
void SketchLinkTest::aBrokenSourceTurnsTheChipRed() {
    Shop on;
    const auto instance = on.instances[0];
    QVERIFY(on.tieToWays(on.project));
    const auto before = on.volumes();
    QVERIFY(on.breakWays(on.project));
    QVERIFY(isNear(on.volumes(), before, 1));
    QVERIFY(!linkOf(on.project, instance).problem.isEmpty());
    auto *chip = on.chip();
    QVERIFY(chip && chip->property("broken").toBool());
    QVERIFY2(chip->accessibleName().contains(u"It keeps its last shape"_s), qPrintable(chip->accessibleName()));
}

// R-SKT-044 TC-1: while Plate is rolled back to before its block, neither what is drawn on the block nor what follows that can be linked.
void SketchLinkTest::greyWhereItWouldBeALoop() {
    Opened on({}, {1700, 1000});
    for (const auto *name : {"Plate", "Cover"})
        runCommand(on.project, "create_part", R"({"name":")" + QByteArray(name) + R"("})");
    const auto plate = on.project.parts()[0].id, cover = on.project.parts()[1].id;
    const auto last = [&](int part) { return on.project.parts()[part].features.last().id; };
    runCommand(on.project, "add_sketch", R"({"part":)" + quoted(plate) + R"(,"attachment":{"plane":"top"},"constraints":[],"entities":[
        {"id":"line-1","kind":"line","start":[0,0],"end":[40,0]},{"id":"line-2","kind":"line","start":[40,0],"end":[40,20]},
        {"id":"line-3","kind":"line","start":[40,20],"end":[0,20]},{"id":"line-4","kind":"line","start":[0,20],"end":[0,0]}]})");
    const auto first = last(0);
    runCommand(on.project, "add_extrude", R"({"part":)" + quoted(plate) + R"(,"sketch":)" + quoted(first) + R"(,"regions":["line-1+line-2+line-3+line-4"],"distance":10})");
    const auto block = last(0);
    QVERIFY(rebuilt(on.project));
    runCommand(on.project, "add_sketch", R"({"part":)" + quoted(plate) + R"(,"constraints":[],"attachment":{"face":{"feature":)" + quoted(block) + R"(,"path":)" +
                                             quoted(block + u"/region(line-1,line-2,line-3,line-4)/end"_s) + R"(}},"entities":[{"id":"circle-1","kind":"circle","center":[10,10],"radius":3}]})");
    const auto fourth = last(0);
    runCommand(on.project, "rename_feature", R"({"feature":)" + quoted(fourth) + R"(,"name":"Sketch 4"})");
    runCommand(on.project, "add_sketch", R"({"part":)" + quoted(cover) + R"(,"attachment":{"plane":"top"},"constraints":[],"entities":[]})");
    const auto follower = last(1);
    runCommand(on.project, "show_overlay", R"({"feature":)" + quoted(follower) + R"(,"sketch":)" + quoted(fourth) + "}");
    QCOMPARE(readSketch(on.project, follower)->overlays.size(), std::size_t(1));

    runCommand(on.project, "roll_back", R"({"part":)" + quoted(plate) + R"(,"at":)" + quoted(first) + "}");
    auto &frame = *on.window.findChild<WorkspaceFrame *>();
    frame.setWorkspace(WorkspaceFrame::Model);
    on.window.findChild<Timeline *>()->showPart(plate);
    on.window.findChild<QTabWidget *>(u"SCR-SHELL-02.E5"_s)->setCurrentIndex(1);
    settleLayout();
    auto &cards = *on.window.findChild<QTreeWidget *>(u"sketches"_s);
    const auto choose = [&](const QString &id) {
        for (int i = 0; i < cards.topLevelItemCount(); ++i)
            if (cards.topLevelItem(i)->data(0, Qt::UserRole).toString() == id)
                cards.setCurrentItem(cards.topLevelItem(i), 0, QItemSelectionModel::ClearAndSelect);
    };
    auto *linked = on.window.findChild<QPushButton *>(u"useLinked"_s), *copy = on.window.findChild<QPushButton *>(u"useCopy"_s);
    choose(fourth);
    QTRY_VERIFY(!linked->isEnabled());
    QVERIFY(copy->isVisible() && copy->isEnabled());
    QCOMPARE(linked->accessibleDescription(), u"This would make a loop: Sketch 4 is built from Extrude 1 in Plate"_s);
    choose(follower);
    QTRY_COMPARE(linked->accessibleDescription(), u"This would make a loop: Sketch 3 is built from Sketch 4 in Plate"_s);
    QVERIFY(!linked->isEnabled() && copy->isEnabled());
    choose(first);
    QTRY_VERIFY(linked->isEnabled());
}

// R-SKT-044 TC-3: the question names the three parts; Cancel changes nothing, the other answer keeps every volume, and one undo brings all back.
void SketchLinkTest::asksBeforeASharedSketchGoes() {
    Shop on;
    const auto before = on.volumes();
    const auto links = [&] {
        int count = 0;
        for (const auto &one : on.instances)
            count += linkOf(on.project, one) ? 1 : 0;
        return count;
    };
    const auto hasSource = [&] { return readSketch(on.project, on.source).has_value(); };
    {
        Answers cancel({u"Cancel"_s});
        emit on.tree().removeWanted(on.source);
        QCOMPARE(cancel.asked, QStringList{u"SCR-SKETCH-06.S4"_s});
        QCOMPARE(cancel.said.first(), u"3 parts link to this sketch"_s);
        QVERIFY2(cancel.said[1].contains(u"Bracket, Cover, Lid"_s), qPrintable(cancel.said[1]));
        QVERIFY(cancel.offered.contains(u"Unlink all and delete"_s));
    }
    QVERIFY(hasSource());
    QCOMPARE(links(), 3);
    QVERIFY(isNear(on.volumes(), before));
    {
        Answers yes({u"Unlink all and delete"_s});
        emit on.tree().removeWanted(on.source);
        QVERIFY(yes.allUsed());
    }
    QVERIFY(!hasSource());
    QCOMPARE(links(), 0);
    QVERIFY(isNear(on.volumes(), before, 1)); // the three parts; Plate lost the holes that it cut with the sketch
    on.child<QAction>(u"editUndo"_s)->trigger();
    QTRY_VERIFY(hasSource());
    QCOMPARE(links(), 3);
    QVERIFY(isNear(on.volumes(), before));
}

// R-SKT-044 C5, C6: the same question when the part goes that holds the sketch; none for a part that only has an instance.
void SketchLinkTest::asksBeforeThePartOfASharedSketchGoes() {
    Shop on;
    const auto before = on.volumes();
    const auto remove = [&](const QString &part) {
        const std::unique_ptr<QMenu> menu(on.tree().rowMenu(part));
        menu->findChild<QAction *>(u"delete"_s)->trigger();
    };
    const auto count = [&] { return on.project.parts().size(); };
    {
        Answers cancel({u"Cancel"_s});
        remove(on.parts[0]);
        QTRY_VERIFY(cancel.allUsed());
        QCOMPARE(cancel.asked, QStringList{u"SCR-SKETCH-06.S4"_s});
        QCOMPARE(cancel.said.first(), u"3 parts link to a sketch that is deleted with Plate"_s);
        QVERIFY2(cancel.said[1].contains(u"Bracket, Cover, Lid"_s) && cancel.said[1].contains(u"Hole pattern"_s), qPrintable(cancel.said[1]));
    }
    QCOMPARE(count(), 4);
    QVERIFY(linkOf(on.project, on.instances[0]));
    {
        Answers none({u"Cancel"_s});
        remove(on.parts[3]);
        QTRY_COMPARE(count(), 3);
        QVERIFY(none.asked.isEmpty());
    }
    on.child<QAction>(u"editUndo"_s)->trigger();
    QTRY_COMPARE(count(), 4);
    {
        Answers yes({u"Unlink all and delete"_s});
        remove(on.parts[0]);
        QTRY_COMPARE(count(), 3);
        QVERIFY(yes.allUsed());
    }
    for (const auto &one : on.instances)
        QVERIFY(!linkOf(on.project, one));
    on.child<QAction>(u"editUndo"_s)->trigger();
    QTRY_COMPARE(count(), 4);
    QVERIFY(linkOf(on.project, on.instances[0]));
    QVERIFY(isNear(on.volumes(), before));
}

QTEST_MAIN(SketchLinkTest)
#include "sketch_link_test.moc"
