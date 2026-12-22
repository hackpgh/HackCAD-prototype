// The Sketches panel and Use here ▸ Copy: the cards, their filters and thumbnails, opening a sketch from its card, and placing a copy on a
// face (R-SKT-038 TC-1 to TC-4, R-SKT-039 TC-1 and TC-5, SCR-SKETCH-06).
#include "model_tree.h"
#include "sketch_canvas.h"
#include "sketch_copy_mode.h"
#include "sketch_mode.h"
#include "sketch_shelf.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAction>
#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTreeWidget>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

const QByteArray RECTANGLE = R"([{"id":"line-1","kind":"line","start":[0,0],"end":[40,0]},{"id":"line-2","kind":"line","start":[40,0],"end":[40,20]},
{"id":"line-3","kind":"line","start":[40,20],"end":[0,20]},{"id":"line-4","kind":"line","start":[0,20],"end":[0,0]}])";
const QByteArray CIRCLE = R"([{"id":"circle-1","kind":"circle","center":[0,0],"radius":5}])";
const QByteArray HOLES = R"([{"id":"circle-1","kind":"circle","center":[0,0],"radius":1.5},{"id":"circle-2","kind":"circle","center":[31,0],"radius":1.5},
{"id":"circle-3","kind":"circle","center":[0,10],"radius":1.5}])";

void addSketch(Project &project, const char *part, const QByteArray &entities) {
    runCommand(project, "add_sketch", R"({"part":")" + QByteArray(part) + R"(","constraints":[],"attachment":{"plane":"top"},"entities":)" + entities + "}");
}

// The sketches of a project, in the order of its parts and steps.
QStringList sketchIds(const Project &project) {
    QStringList ids;
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            if (feature.type == u"sketch"_s)
                ids << feature.id;
    return ids;
}

// A window whose Sketches tab is shown.
struct Panel : Opened {
    explicit Panel(const QByteArray &sizes = {}) : Opened(sizes, {1700, 1000}) {}
    WorkspaceFrame &frame() { return *window.findChild<WorkspaceFrame *>(); }
    SketchShelf &shelf() { return window.findChild<ModelTree *>()->shelf(); }
    QTreeWidget &cards() { return *window.findChild<QTreeWidget *>(u"sketches"_s); }
    SketchCopyMode &copying() { return *frame().modes().find<SketchCopyMode>(); }
    void showCards() {
        frame().setWorkspace(WorkspaceFrame::Model);
        window.findChild<QTabWidget *>(u"SCR-SHELL-02.E5"_s)->setCurrentIndex(1);
        settleLayout();
    }
    QTreeWidgetItem *card(const QString &id) {
        for (int i = 0; i < cards().topLevelItemCount(); ++i)
            if (cards().topLevelItem(i)->data(0, Qt::UserRole).toString() == id)
                return cards().topLevelItem(i);
        return nullptr;
    }
    // Draws every card; the list may be too short to show all of them at once.
    void drawCards() {
        for (int i = 0; i < cards().topLevelItemCount(); ++i) {
            cards().scrollToItem(cards().topLevelItem(i));
            cards().grab();
        }
    }
    QStringList shown() {
        QStringList ids;
        for (int i = 0; i < cards().topLevelItemCount(); ++i)
            if (!cards().topLevelItem(i)->isHidden())
                ids << cards().topLevelItem(i)->data(0, Qt::UserRole).toString();
        return ids;
    }
    template <typename Widget> Widget &child(const QString &name) { return *window.findChild<Widget *>(name); }
    void choose(const QString &combo, const QString &text) {
        auto &box = child<QComboBox>(combo);
        box.setCurrentIndex(box.findText(text));
    }
    void select(const QString &id) { cards().setCurrentItem(card(id), 0, QItemSelectionModel::ClearAndSelect); }
};

// Case with three sketches, the first one built into two extrudes; Board with two. The first sketch of each is tagged "openings".
struct Shelf : Panel {
    QStringList ids;
    Shelf() {
        runCommand(project, "create_part", R"({"name":"Case"})");
        runCommand(project, "create_part", R"({"name":"Board"})");
        addSketch(project, "part-1", RECTANGLE);
        addSketch(project, "part-1", CIRCLE);
        addSketch(project, "part-1", CIRCLE);
        addSketch(project, "part-2", RECTANGLE);
        addSketch(project, "part-2", CIRCLE);
        ids = sketchIds(project);
        const auto first = ids.value(0).toUtf8();
        for (const char *distance : {"10", "5"})
            runCommand(project, "add_extrude",
                       R"({"part":"part-1","sketch":")" + first + R"(","regions":["line-1+line-2+line-3+line-4"],"distance":")" + distance + R"("})");
        for (const auto &id : {ids.value(0), ids.value(3)})
            runCommand(project, "tag_sketch", R"({"feature":")" + id.toUtf8() + R"(","tags":["openings"]})");
        [&] { QVERIFY(rebuilt(project)); }();
        showCards();
    }
};

// A block of 100 x 100 x 10 mm from the origin, its middle at (50,50), and three holes at (0,0), (31,0) and (0,10) on the Top plane, seen from above.
struct Holes : Panel {
    QString source;
    Holes() : Panel(R"("width":100,"depth":100,"distance":10)") {
        addSketch(project, "part-1", HOLES);
        source = sketchIds(project).value(0);
        [&] { QVERIFY(rebuilt(project)); }();
        showCards();
        look(StandardView::top, {50, 50, 10}, 160, false);
    }
    // Use here ▸ Copy on the card of the holes, and a click on the top of the block away from its middle.
    void startCopy() {
        select(source);
        QTRY_VERIFY(child<QWidget>(u"SCR-SKETCH-06.E5"_s).isVisible());
        QTest::mouseClick(&child<QPushButton>(u"useCopy"_s), Qt::LeftButton);
        QVERIFY(copying().isActive());
        click(seen({80, 20, 10}));
        QTRY_VERIFY2(copying().isPlacing(), qPrintable(copying().hint().value_or(u"no hint"_s)));
    }
};

} // namespace

class SketchShelfTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void listsEverySketchWithItsUses();
    void filtersCombine();
    void redrawsOnlyAChangedThumbnail();
    void opensFromItsCardAndSaysWhenThereAreNone();
    void placesATurnedAndMirroredCopy();
    void escapeMakesNothingAndOneUndoTakesTheCopyBack();
};

VIEWPORT_INIT_TEST_CASE(SketchShelfTest)

// R-SKT-038 TC-1: five cards with a thumbnail, a name and a part; the extruded sketch is used twice, the others not.
void SketchShelfTest::listsEverySketchWithItsUses() {
    Shelf on;
    QCOMPARE(on.ids.size(), 5);
    QCOMPARE(on.shown(), on.ids);
    on.drawCards();
    QTRY_COMPARE(on.shelf().thumbnails().drawn(), 5);
    QCOMPARE(on.card(on.ids[0])->data(0, Qt::AccessibleTextRole).toString(), u"Sketch 1, sketch in Case, used 2 times"_s);
    QCOMPARE(on.card(on.ids[1])->data(0, Qt::AccessibleTextRole).toString(), u"Sketch 2, sketch in Case, not used"_s);
    QCOMPARE(on.card(on.ids[4])->data(0, Qt::AccessibleTextRole).toString(), u"Sketch 5, sketch in Board, not used"_s);
    QCOMPARE(on.shelf().tagsOf(on.ids[0]), QStringList{u"openings"_s});
}

// R-SKT-038 TC-2: Case leaves three, "openings" as well one, Not used as well none; Clear filters shows all again.
void SketchShelfTest::filtersCombine() {
    Shelf on;
    on.choose(u"sketchPart"_s, u"Case"_s);
    QCOMPARE(on.shown(), on.ids.mid(0, 3));
    on.choose(u"sketchTag"_s, u"openings"_s);
    QCOMPARE(on.shown(), QStringList{on.ids[0]});
    QTest::mouseClick(&on.child<QPushButton>(u"sketchNotUsed"_s), Qt::LeftButton);
    QVERIFY(on.shown().isEmpty());
    QVERIFY(on.child<QLabel>(u"noSketchMatches"_s).isVisible());
    QCOMPARE(on.child<QLabel>(u"noSketchMatches"_s).text(), u"No sketch matches"_s);
    auto &clear = on.child<QPushButton>(u"clearFilters"_s);
    QVERIFY(clear.isVisible());
    QTest::mouseClick(&clear, Qt::LeftButton);
    QCOMPARE(on.shown(), on.ids);
    QVERIFY(!on.child<QLabel>(u"noSketchMatches"_s).isVisible());
}

// R-SKT-038 TC-3: after one sketch's circle is enlarged, drawing the list again renders one thumbnail, at 160 x 110.
void SketchShelfTest::redrawsOnlyAChangedThumbnail() {
    Shelf on;
    on.drawCards();
    QTRY_COMPARE(on.shelf().thumbnails().drawn(), 5);
    runCommand(on.project, "add_rule", R"({"feature":")" + on.ids[1].toUtf8() + R"(","type":"radius","items":[{"entity":"circle-1"}],"value":"8"})");
    QTRY_VERIFY(readSketch(on.project, on.ids[1])->entities[0].toObject()[u"radius"_s].toDouble() > 5);
    on.drawCards();
    QTRY_COMPARE(on.shelf().thumbnails().drawn(), 6);
    QCOMPARE(on.shelf().thumbnails().lastSize(), QSize(160, 110));
}

// R-SKT-038 TC-4: Enter on a card opens that sketch; a new project says how to make the first one.
void SketchShelfTest::opensFromItsCardAndSaysWhenThereAreNone() {
    Shelf on;
    on.select(on.ids[2]);
    on.cards().setFocus();
    QTest::keyClick(&on.cards(), Qt::Key_Return);
    QTRY_VERIFY(on.frame().sketchMode().sketch());
    QCOMPARE(on.frame().sketchMode().sketch()->id, on.ids[2]);
    on.frame().sketchMode().finish();
    QTRY_VERIFY(!on.frame().sketchMode().sketch());

    Panel fresh;
    fresh.showCards();
    auto *empty = fresh.window.findChild<QLabel *>(u"noSketches"_s);
    QVERIFY(empty);
    QTRY_VERIFY(empty->isVisible());
    QCOMPARE(empty->text(), u"No sketches yet · Click a face and press S to draw one"_s);
    QVERIFY(!fresh.child<QWidget>(u"SCR-SKETCH-06.E2"_s).isVisible());
}

// R-SKT-039 TC-1: by the first hole, turned once and mirrored, at the middle of the face: the holes are at (0,0), (0,31) and (10,0).
void SketchShelfTest::placesATurnedAndMirroredCopy() {
    Holes on;
    on.startCopy();
    QCOMPARE(on.copying().anchors()[on.copying().anchor()].name, u"Centre of circle 1"_s);
    QVERIFY(on.child<QFrame>(u"SCR-SKETCH-06.E6"_s).isVisible());
    QTest::keyClick(&on.view, Qt::Key_R);
    QTest::keyClick(&on.view, Qt::Key_M);
    QCOMPARE(on.copying().turns(), 3);
    QVERIFY(on.copying().isMirrored());
    on.move(on.seen({50.3, 49.8, 10})); // near enough to the middle to snap to it
    const auto before = sketchIds(on.project);
    QTest::keyClick(&on.view, Qt::Key_Return);
    QTRY_VERIFY(!on.copying().isActive());
    const auto after = sketchIds(on.project);
    QCOMPARE(after.size(), before.size() + 1);
    const auto copy = readSketch(on.project, after.last());
    QVERIFY(copy);
    const auto middle = copy->place.from({50, 50, 10});
    std::vector<render::Vec2> centres;
    for (const auto &value : copy->entities)
        if (value.toObject()[u"kind"_s].toString() == u"circle"_s) {
            const auto at = value.toObject()[u"center"_s].toArray();
            centres.push_back({at[0].toDouble() - middle.x, at[1].toDouble() - middle.y});
        }
    const std::vector<render::Vec2> wanted{{0, 0}, {0, 31}, {10, 0}};
    QCOMPARE(centres.size(), wanted.size());
    for (std::size_t i = 0; i < wanted.size(); ++i) {
        QVERIFY2(std::hypot(centres[i].x - wanted[i].x, centres[i].y - wanted[i].y) < 1e-6,
                 qPrintable(u"hole %1 at %2, %3"_s.arg(i + 1).arg(centres[i].x).arg(centres[i].y)));
    }
}

// R-SKT-039 TC-5: Esc makes nothing; a finished copy is one step that one undo takes back.
void SketchShelfTest::escapeMakesNothingAndOneUndoTakesTheCopyBack() {
    Holes on;
    const auto before = sketchIds(on.project).size();
    on.startCopy();
    QTest::keyClick(&on.view, Qt::Key_Escape);
    QTRY_VERIFY(!on.copying().isActive());
    QVERIFY(!on.child<QFrame>(u"SCR-SKETCH-06.E6"_s).isVisible());
    QCOMPARE(sketchIds(on.project).size(), before);

    on.startCopy();
    QTest::mouseClick(&on.child<QPushButton>(u"copyRotate"_s), Qt::LeftButton);
    QCOMPARE(on.copying().turns(), 1);
    QTest::mouseClick(&on.child<QPushButton>(u"copyOk"_s), Qt::LeftButton);
    QTRY_COMPARE(sketchIds(on.project).size(), before + 1);
    on.window.findChild<QAction *>(u"editUndo"_s)->trigger();
    QTRY_COMPARE(sketchIds(on.project).size(), before);
}

QTEST_MAIN(SketchShelfTest)
#include "sketch_shelf_test.moc"
