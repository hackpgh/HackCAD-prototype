// Another sketch in the open one: the question after a drop and its previews, the choices of the Sketches tab, and how a reference looks,
// snaps, moves and is copied (R-SKT-040 TC-1 to TC-4, R-SKT-041 TC-2 and TC-7, DLG-SKETCH-05, SCR-SKETCH-02.E9).
#include "drawn_fixture.h"
#include "model_tree.h"
#include "overlay_card.h"
#include "overlay_panel.h"
#include "sketch_marks.h"
#include "sketch_overlays.h"
#include "sketch_picks.h"
#include "sketch_shelf.h"
#include "theme.h"

#include <QAbstractButton>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEnterEvent>
#include <QMenu>
#include <QPushButton>
#include <QTabWidget>
#include <QToolButton>
#include <QTreeWidget>

#include <memory>

namespace {

const QByteArray BOARD = R"([{"id":"line-1","kind":"line","start":[0,0],"end":[60,0]},{"id":"line-2","kind":"line","start":[60,0],"end":[60,40]},
{"id":"line-3","kind":"line","start":[60,40],"end":[0,40]},{"id":"line-4","kind":"line","start":[0,40],"end":[0,0]}])";
const QByteArray OPENINGS = R"([{"id":"line-1","kind":"line","start":[20,10],"end":[40,10]},{"id":"line-2","kind":"line","start":[40,10],"end":[40,30]},
{"id":"line-3","kind":"line","start":[40,30],"end":[20,30]},{"id":"line-4","kind":"line","start":[20,30],"end":[20,10]},
{"id":"circle-1","kind":"circle","center":[80,20],"radius":5},{"id":"line-5","kind":"line","start":[70,35],"end":[90,35]}])";

// "Board outline" (sketch-2) is open; "Case openings" (sketch-3) has six shapes on the same plane.
struct Two : Drawn {
    Two() : Drawn({1500, 900}) {
        for (const auto &entities : {BOARD, OPENINGS})
            runCommand(project, "add_sketch", R"({"part":"part-1","constraints":[],"entities":)" + entities + "}");
        runCommand(project, "rename_feature", R"({"feature":"sketch-2","name":"Board outline"})");
        runCommand(project, "rename_feature", R"({"feature":"sketch-3","name":"Case openings"})");
        window.findChild<QTabWidget *>(u"SCR-SHELL-02.E5"_s)->setCurrentIndex(1);
        mode().open(u"sketch-2"_s);
        QApplication::processEvents();
        straight();
    }
    SketchOverlays &overlays() { return mode().overlays(); }
    OverlayCard &card() { return overlays().card(); }
    QTreeWidget &cards() { return *window.findChild<QTreeWidget *>(u"sketches"_s); }
    SketchShelf &shelf() { return window.findChild<ModelTree *>()->shelf(); }
    template <typename Widget> Widget *named(const QString &name) { return window.findChild<Widget *>(name); }
    void select(const QString &id) {
        for (int i = 0; i < cards().topLevelItemCount(); ++i)
            if (cards().topLevelItem(i)->data(0, Qt::UserRole).toString() == id)
                cards().setCurrentItem(cards().topLevelItem(i), 0, QItemSelectionModel::ClearAndSelect);
    }
    // Drags a card over the view and lets it go there; whether the view took it.
    bool drop(const QString &sketch, const QPointF &at) {
        const std::unique_ptr<QMimeData> data(SketchShelf::dragData(sketch));
        QDragEnterEvent enter(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
        QApplication::sendEvent(&view, &enter);
        QDropEvent let(at, Qt::CopyAction, data.get(), Qt::LeftButton, {});
        if (enter.isAccepted())
            QApplication::sendEvent(&view, &let);
        return enter.isAccepted() && let.isAccepted();
    }
    static void point(QWidget &widget) {
        QEnterEvent event(QPointF(5, 5), QPointF(5, 5), widget.mapToGlobal(QPointF(5, 5)));
        QApplication::sendEvent(&widget, &event);
    }
    static void leave(QWidget &widget) {
        QEvent event(QEvent::Leave);
        QApplication::sendEvent(&widget, &event);
    }
    bool showsReference() { return !sketch().overlays.empty(); }
    void showReference() {
        QVERIFY2(runCommand(project, "show_overlay", R"({"feature":"sketch-2","sketch":"sketch-3"})"), qPrintable(project.problem()));
        QCOMPARE(sketch().overlays.size(), std::size_t(1));
    }
    // The document as a whole, for what must not change it.
    QByteArray document() { return project.query(u"sketch"_s, asked()).value_or(QByteArray()) + project.query(u"sketches"_s).value_or(QByteArray()); }
    QImage picture() {
        QApplication::processEvents();
        return view.offScreen().scaled(view.size());
    }
    // How many of the pixels along a line of the sketch have a colour: a dashed line has gaps.
    std::pair<int, int> along(const QImage &image, Vec2 from, Vec2 to, const QColor &colour) {
        int with = 0, all = 0;
        const auto a = at(from.x, from.y), b = at(to.x, to.y);
        for (double t = 0.1; t < 0.9; t += 1 / QLineF(a, b).length()) {
            ++all;
            with += hasColour(image, a + (b - a) * t, colour, 1, 40);
        }
        return {with, all};
    }
    QAction *action(QMenu &menu, const char *name) { return menu.findChild<QAction *>(QLatin1StringView(name)); }
};

} // namespace

class ViewportOverlayTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theQuestion();
    void nothingIsChosen();
    void aChangeClosesTheQuestion();
    void theKeyboardAnswers();
    void whatCannotBeDropped();
    void theChoicesOfTheTab();
    void howAReferenceLooks();
    void aToolSnapsToIt();
    void itIsNotDraggedNorFree();
    void itIsCarried();
    void theMenuOfItsLines();
    void theReferencesSection();
    void aSketchWithOnlyAReferenceStays();
};

VIEWPORT_INIT_TEST_CASE(ViewportOverlayTest)

// R-SKT-040 TC-1: both choices are previewed and neither is chosen before the click; Add is one step of undo.
void ViewportOverlayTest::theQuestion() {
    Two on;
    QCOMPARE(on.sketch().entities.size(), 4);
    const auto colours = viewColours(on.view.palette());
    QVERIFY(on.drop(u"sketch-3"_s, on.at(-20, 10)));
    QVERIFY(on.card().isVisible());
    auto &add = *on.card().button(OverlayUse::add), &reference = *on.card().button(OverlayUse::reference);
    for (auto *button : {&add, &reference}) {
        QVERIFY(!button->hasFocus());
        QVERIFY(!button->isChecked());
        const auto *push = qobject_cast<QPushButton *>(button);
        QVERIFY(!push || !push->isDefault());
    }
    QVERIFY(!on.overlays().previewed());
    Two::point(add);
    QVERIFY(on.overlays().previewed());
    QCOMPARE(on.overlays().previewed()->use, OverlayUse::add);
    QCOMPARE(on.overlays().previewed()->entities.size(), 6);
    const auto [solid, all] = on.along(on.picture(), {70, 35}, {90, 35}, colours.sketchFree);
    QVERIFY2(solid > all * 0.95, qPrintable(u"%1 of %2"_s.arg(solid).arg(all)));
    Two::leave(add);
    QVERIFY(!on.overlays().previewed());
    Two::point(reference);
    QCOMPARE(on.overlays().previewed()->use, OverlayUse::reference);
    const auto [dashes, whole] = on.along(on.picture(), {70, 35}, {90, 35}, colours.overlay);
    QVERIFY2(dashes > whole * 0.3 && dashes < whole * 0.9, qPrintable(u"%1 of %2"_s.arg(dashes).arg(whole)));
    QCOMPARE(on.sketch().entities.size(), 4);
    Two::leave(reference);
    add.click();
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.sketch().entities.size(), 10);
    QVERIFY(on.sketch().overlays.empty());
    on.project.undo();
    QCOMPARE(on.sketch().entities.size(), 4);
}

// R-SKT-040 TC-2: Esc and a click elsewhere change nothing, and the click does nothing else.
void ViewportOverlayTest::nothingIsChosen() {
    Two on;
    const auto before = on.document();
    QVERIFY(on.drop(u"sketch-3"_s, on.at(-20, 10)));
    on.press(Qt::Key_Escape);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.mode().sketch()); // Esc closed the question, not the sketch
    QCOMPARE(on.document(), before);
    QVERIFY(on.drop(u"sketch-3"_s, on.at(-20, 10)));
    on.pick(30, 0); // on a line of the sketch
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.mode().picks().items().isEmpty());
    QCOMPARE(on.document(), before);
    QVERIFY(on.drop(u"sketch-3"_s, on.at(-20, 10)));
    QTest::mouseClick(on.cards().viewport(), Qt::LeftButton);
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.document(), before);
    on.pick(30, 0);
    QCOMPARE(on.mode().picks().items().size(), 1); // and all is as before
}

// UXR-SKETCH-003.C3: the question is about the sketch as it was.
void ViewportOverlayTest::aChangeClosesTheQuestion() {
    Two on;
    QVERIFY(on.drop(u"sketch-3"_s, on.at(-20, 10)));
    on.have("circle", "[-30,0],[-25,0]", "");
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.mode().tool().isEmpty());
}

// DLG-SKETCH-05: the question has the focus; the arrow keys go to a choice, which is previewed, and Space takes it.
void ViewportOverlayTest::theKeyboardAnswers() {
    Two on;
    QVERIFY(on.drop(u"sketch-3"_s, on.at(-20, 10)));
    on.press(Qt::Key_Return);
    QVERIFY(on.card().isVisible()); // nothing is chosen yet
    QCOMPARE(on.sketch().entities.size(), 4);
    on.press(Qt::Key_Right);
    QVERIFY(on.overlays().previewed());
    on.press(Qt::Key_Right);
    QCOMPARE(on.window.focusWidget(), on.card().button(OverlayUse::reference));
    QCOMPARE(on.overlays().previewed()->use, OverlayUse::reference);
    on.press(Qt::Key_Space);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.showsReference());
}

// R-SKT-040 C6, and a drop with no sketch open or of something else.
void ViewportOverlayTest::whatCannotBeDropped() {
    Two on;
    QVERIFY(!on.drop(u"sketch-2"_s, on.at(-20, 10)));
    QVERIFY(!on.drop(u"sketch-1"_s, on.at(-20, 10)) || !on.card().isVisible()); // it is empty
    on.mode().finish();
    QVERIFY(!on.drop(u"sketch-3"_s, {300, 300}));
    QVERIFY(!on.card().isVisible());
}

// R-SKT-040 TC-3: the selected card has both choices, the card of the open sketch has none. TC-4: shown already.
void ViewportOverlayTest::theChoicesOfTheTab() {
    Two on;
    auto *choices = on.named<QWidget>(u"SCR-SKETCH-06.E4"_s), *copies = on.named<QWidget>(u"SCR-SKETCH-06.E5"_s);
    auto *add = on.named<QPushButton>(u"useAdd"_s), *reference = on.named<QPushButton>(u"useReference"_s);
    on.select(u"sketch-2"_s);
    QVERIFY(choices->isHidden() && copies->isHidden());
    on.select(u"sketch-3"_s);
    QVERIFY(!choices->isHidden());
    QVERIFY(copies->isHidden());
    QVERIFY(add->isEnabled() && reference->isEnabled());
    Two::point(*reference);
    QVERIFY(on.overlays().previewed());
    Two::leave(*reference);
    QVERIFY(!on.overlays().previewed());
    reference->click();
    QVERIFY(on.showsReference());
    QVERIFY(!reference->isEnabled()); // it is shown already, and the button says so
    QVERIFY(!reference->toolTip().isEmpty());
    add->click();
    QCOMPARE(on.sketch().entities.size(), 4 + 6 + 6);
    on.mode().finish();
    on.select(u"sketch-3"_s);
    QVERIFY(choices->isHidden());
    QVERIFY(!copies->isHidden());
}

// R-SKT-041 TC-2, C1, UXR-SKETCH-001: violet dashes and one REF, and violet for nothing else; the contrast holds in every theme.
void ViewportOverlayTest::howAReferenceLooks() {
    Two on;
    on.showReference();
    const auto colours = viewColours(on.view.palette());
    const auto image = on.picture();
    const auto [dashes, whole] = on.along(image, {70, 35}, {90, 35}, colours.overlay);
    QVERIFY2(dashes > whole * 0.3 && dashes < whole * 0.9, qPrintable(u"%1 of %2"_s.arg(dashes).arg(whole)));
    QCOMPARE(on.along(image, {0, 0}, {60, 0}, colours.overlay).first, 0);
    int labels = 0;
    for (const auto &mark : on.mode().marks().marks())
        labels += mark.sign.rule == u"reference"_s;
    QCOMPARE(labels, 1);
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        const auto all = viewColours(themePalette(theme));
        QVERIFY(contrast(all.overlay, all.background) >= 3);
        for (const auto &other : {all.sketchFree, all.sketchDefined, all.reference})
            QVERIFY(difference(all.overlay.rgb(), other.rgb()) > 24);
    }
}

// R-SKT-041 C2: a line that is drawn to a corner of the reference is tied to it.
void ViewportOverlayTest::aToolSnapsToIt() {
    Two on;
    on.showReference();
    on.tool(u"line"_s)->trigger();
    on.pick(100, 0);
    on.pick(89.6, 34.7); // near the end of line 5
    on.press(Qt::Key_Escape);
    on.press(Qt::Key_Escape);
    bool isTied = false;
    for (const auto &rule : on.constraints()) {
        const auto text = QJsonDocument(rule.toObject()).toJson(QJsonDocument::Compact);
        for (const auto &shape : on.sketch().entities)
            isTied |= !overlayOf(shape.toObject()).isEmpty() && text.contains('"' + shape["id"_L1].toString().toUtf8() + '"');
    }
    QVERIFY(isTied);
}

// R-SKT-041 C3: it does not follow a drag, and the drag says why.
void ViewportOverlayTest::itIsNotDraggedNorFree() {
    Two on;
    on.showReference();
    const auto before = on.document();
    on.pull(80, 35, 80, 50);
    QCOMPARE(on.document(), before);
    QVERIFY(!on.hint().isEmpty());
    for (const auto &id : on.mode().rules().freeEntities())
        for (const auto &shape : on.sketch().entities)
            QVERIFY(shape["id"_L1].toString() != id || overlayOf(shape.toObject()).isEmpty());
}

// R-SKT-041 C6: Move carries it by its nearest point, onto a point of the sketch; R and M turn and mirror it; Esc leaves it.
void ViewportOverlayTest::itIsCarried() {
    Two on;
    on.showReference();
    const auto id = on.sketch().overlays.front().id;
    on.overlays().carry(id, on.at(21, 11)); // the corner at (20, 10)
    QCOMPARE(on.mode().tool(), QString(SketchOverlays::MOVE));
    on.move(on.at(30, 30));
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    QCOMPARE(on.sketch().overlays.front().shift, Vec2{});
    on.overlays().carry(id, on.at(21, 11));
    on.click(on.at(0.5, 0.4)); // near the corner of the board
    const auto shift = on.sketch().overlays.front().shift;
    QVERIFY2(apart(shift, {-20, -10}) < 1e-6, qPrintable(u"%1, %2"_s.arg(shift.x).arg(shift.y)));
    QVERIFY(on.mode().tool().isEmpty());
    on.overlays().carry(id, on.at(1, 1));
    on.press(Qt::Key_R);
    QCOMPARE(on.sketch().overlays.front().rotation, 1);
    on.press(Qt::Key_M);
    QCOMPARE(on.sketch().overlays.front().rotation, 3);
    QVERIFY(on.sketch().overlays.front().mirrored);
    on.click(on.at(60.3, 40.2)); // the held corner is still the one that was taken
    bool isThere = false;
    for (const auto &shape : on.sketch().entities)
        isThere |= !overlayOf(shape.toObject()).isEmpty() && shape["kind"_L1] == u"line"_s && length(point(shape["start"_L1]) - Vec2{60, 40}) < 1e-6;
    QVERIFY(isThere);
}

// R-SKT-041 C7, C8: the menu of a selected line of a reference.
void ViewportOverlayTest::theMenuOfItsLines() {
    Two on;
    on.pick(30, 0);
    QMenu own;
    on.overlays().addSelected(own, on.at(30, 0));
    QVERIFY(own.isEmpty());
    on.showReference();
    on.pick(80, 35);
    QVERIFY(on.hint().contains(u"Case openings"_s));
    QMenu menu;
    on.overlays().addSelected(menu, on.at(80, 35));
    on.action(menu, "copyOverlayLines")->trigger();
    int ownShapes = 0;
    for (const auto &shape : on.sketch().entities)
        ownShapes += overlayOf(shape.toObject()).isEmpty();
    QCOMPARE(ownShapes, 5);
    QVERIFY(on.showsReference());
    on.action(menu, "copyOverlay")->trigger();
    QVERIFY(!on.showsReference());
    QCOMPARE(on.sketch().entities.size(), 10);
}

// R-SKT-041 TC-7 and C8, SCR-SKETCH-02.E9: hidden, shown again and removed from the panel.
void ViewportOverlayTest::theReferencesSection() {
    Two on;
    auto *panel = on.window.findChild<OverlayPanel *>();
    QVERIFY(panel->isHidden());
    on.showReference();
    QVERIFY(!panel->isHidden());
    QCOMPARE(panel->findChild<QLabel *>(u"overlayName"_s)->text(), u"Case openings"_s);
    const auto press = [&] {
        panel->findChild<QToolButton *>(u"overlayShown"_s)->click();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    };
    press();
    QVERIFY(on.sketch().overlays.front().hidden);
    QCOMPARE(on.sketch().entities.size(), 4); // what the view draws
    const auto colours = viewColours(on.view.palette());
    QCOMPARE(on.along(on.picture(), {70, 35}, {90, 35}, colours.overlay).first, 0);
    press();
    QCOMPARE(on.sketch().entities.size(), 10);
    QMenu menu;
    on.overlays().addTo(menu, on.sketch().overlays.front().id, {}, {});
    on.action(menu, "removeOverlay")->trigger();
    QVERIFY(!on.showsReference());
    QVERIFY(panel->isHidden());
}

// A sketch that shows a reference is not unused, also when the reference is hidden.
void ViewportOverlayTest::aSketchWithOnlyAReferenceStays() {
    Two on;
    on.mode().finish();
    on.mode().open(u"sketch-1"_s);
    QVERIFY(runCommand(on.project, "show_overlay", R"({"feature":"sketch-1","sketch":"sketch-3"})"));
    on.overlays().setHidden(on.sketch().overlays.front().id, true);
    QVERIFY(on.sketch().entities.isEmpty());
    on.mode().finish();
    on.mode().open(u"sketch-1"_s);
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.sketch().overlays.size(), std::size_t(1));
}

QTEST_MAIN(ViewportOverlayTest)
#include "viewport_overlay_test.moc"
