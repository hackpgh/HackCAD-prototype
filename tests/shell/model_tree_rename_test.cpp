// Renaming parts, sketches and steps in place in the model tree and the Sketches tab, and opening a sketch from them (R-APP-028,
// R-SKT-038 TC-5, SCR-MODEL-01.E1 E2 I4 I6, SCR-SKETCH-06.I2 I4).
#include "model_tree.h"
#include "sketch_canvas.h"
#include "sketch_in_place.h"
#include "sketch_mode.h"
#include "timeline.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QTabWidget>
#include <QToolButton>
#include <QTreeWidget>

#include <memory>

using namespace Qt::StringLiterals;

namespace {

QStringList said; // what screen readers were told, through hear()

void hear(QAccessibleEvent *event) {
    if (event->type() == QAccessible::Announcement)
        said << static_cast<QAccessibleAnnouncementEvent *>(event)->message();
}

// The lines of a rectangle of 40 x 20 mm.
const QByteArray RECTANGLE = R"([{"id":"line-1","kind":"line","start":[0,0],"end":[40,0]},{"id":"line-2","kind":"line","start":[40,0],"end":[40,20]},
{"id":"line-3","kind":"line","start":[40,20],"end":[0,20]},{"id":"line-4","kind":"line","start":[0,20],"end":[0,0]}])";

// Part 1 with Sketch 1 on the Top plane and Extrude 1 made from it (R-APP-028 TC-1).
struct Named : Opened {
    Named() : Opened({}, {1700, 1000}) { // wide enough for the panels to show
        runCommand(project, "create_part", R"({"name":"Part 1"})");
        runCommand(project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":{"plane":"top"},"entities":)" + RECTANGLE + "}");
        runCommand(project, "add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":"10"})");
        [&] { QVERIFY(rebuilt(project)); }();
        frame().setWorkspace(WorkspaceFrame::Model);
        settleLayout();
    }
    WorkspaceFrame &frame() { return *window.findChild<WorkspaceFrame *>(); }
    ModelTree &tree() { return *window.findChild<ModelTree *>(); }
    QTreeWidget &parts() { return *window.findChild<QTreeWidget *>(u"parts"_s); }
    QTreeWidget &cards() { return *window.findChild<QTreeWidget *>(u"sketches"_s); }
    SketchMode &mode() { return frame().sketchMode(); }
    Timeline &timeline() { return *window.findChild<Timeline *>(); }
    QLineEdit *field() {
        auto *found = window.findChild<QLineEdit *>(u"newName"_s);
        return found && found->isVisible() ? found : nullptr;
    }
    QString reason() {
        const auto *label = window.findChild<QLabel *>(u"nameReason"_s);
        return label && label->isVisible() ? label->text() : QString();
    }
    void showList(QTreeWidget &list) { window.findChild<QTabWidget *>(u"SCR-SHELL-02.E5"_s)->setCurrentIndex(&list == &cards() ? 1 : 0); }
    QTreeWidgetItem *row(QTreeWidget &list, const QString &id) {
        for (auto *found : list.findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive))
            if (found->data(0, Qt::UserRole).toString() == id)
                return found;
        return nullptr;
    }
    QString text(QTreeWidget &list, const QString &id) {
        const auto *found = row(list, id);
        return found ? found->text(0) : QString();
    }
    QPoint centre(QTreeWidget &list, const QString &id) {
        auto *found = row(list, id);
        list.scrollToItem(found);
        return list.visualItemRect(found).center();
    }
    // A double-click on the name of a row; whether the field came.
    bool doubleClick(QTreeWidget &list, const QString &id) {
        showList(list);
        const auto at = centre(list, id);
        QTest::mouseClick(list.viewport(), Qt::LeftButton, {}, at); // a double-click starts with a click
        QTest::mouseDClick(list.viewport(), Qt::LeftButton, {}, at);
        return QTest::qWaitFor([this] { return field() != nullptr; });
    }
    // Types a name over what the field has, and presses a key.
    void type(const QString &name, Qt::Key key) {
        auto *edit = field();
        QVERIFY(edit);
        edit->selectAll();
        QTest::keyClick(edit, Qt::Key_Backspace);
        QTest::keyClicks(edit, name);
        QTest::keyClick(edit, key);
    }
    // Makes a row the current one of its list, as the arrow keys do, and presses a key on the list.
    void press(QTreeWidget &list, const QString &id, Qt::Key key) {
        showList(list);
        list.setCurrentItem(row(list, id), 0, QItemSelectionModel::ClearAndSelect);
        list.setFocus();
        QTest::keyClick(&list, key);
    }
    QString name(const QString &id) {
        for (const auto &part : project.parts()) {
            if (part.id == id)
                return part.name;
            for (const auto &feature : part.features)
                if (feature.id == id)
                    return feature.name;
        }
        return {};
    }
    QString stepName(const QString &id) { return window.findChild<QToolButton *>(u"step-"_s + id)->accessibleName().section(u',', 0, 0); }
    QString label(const QString &id) {
        view.capture();
        for (const auto &one : view.findChild<SketchInPlace *>()->shown())
            if (one.id == id)
                return one.label;
        return {};
    }
    QStringList entries(const QString &id) {
        const std::unique_ptr<QMenu> menu(tree().rowMenu(id));
        QStringList texts;
        for (const auto *action : menu->actions())
            if (!action->isSeparator())
                texts << action->text();
        return texts;
    }
    void choose(const QString &id, const QString &entry) {
        const std::unique_ptr<QMenu> menu(tree().rowMenu(id));
        for (auto *action : menu->actions())
            if (action->text() == entry)
                action->trigger();
    }
    void undo() { window.findChild<QAction *>(u"editUndo"_s)->trigger(); }
};

} // namespace

class ModelTreeRenameTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void renameByDoubleClick();
    void refusedNames();
    void arrowEnterF2AndMenu();
    void sketchOpensWithEnterNotDoubleClick();
};

VIEWPORT_INIT_TEST_CASE(ModelTreeRenameTest)

// R-APP-028 TC-1: a double-click renames a sketch and a part everywhere; one undo takes back one; Esc keeps the old name.
void ModelTreeRenameTest::renameByDoubleClick() {
    Named on;
    QVERIFY(on.doubleClick(on.parts(), u"sketch-1"_s));
    QCOMPARE(on.field()->text(), u"Sketch 1"_s);
    QCOMPARE(on.field()->selectedText(), u"Sketch 1"_s);
    QCOMPARE(on.field()->accessibleName(), u"New name of Sketch 1"_s);
    QTest::qWait(50);
    QVERIFY(!on.mode().sketch());
    QVERIFY(!on.timeline().isRolledBack());
    on.type(u"Hinge holes"_s, Qt::Key_Return);
    QTRY_VERIFY(!on.field());
    QVERIFY(!on.mode().sketch());
    QCOMPARE(on.name(u"sketch-1"_s), u"Hinge holes"_s);
    QCOMPARE(on.text(on.parts(), u"sketch-1"_s), u"Hinge holes"_s);
    QCOMPARE(on.text(on.cards(), u"sketch-1"_s), u"Hinge holes"_s);
    QCOMPARE(on.stepName(u"sketch-1"_s), u"Hinge holes"_s);
    QTRY_COMPARE(on.label(u"sketch-1"_s), u"Hinge holes · on Top plane"_s);

    QVERIFY(on.doubleClick(on.parts(), u"part-1"_s));
    QCOMPARE(on.field()->text(), u"Part 1"_s);
    on.type(u"Lid"_s, Qt::Key_Return);
    QTRY_VERIFY(!on.field());
    QCOMPARE(on.text(on.parts(), u"part-1"_s), u"Lid"_s);
    QVERIFY(on.row(on.parts(), u"part-1"_s)->isExpanded()); // the double-click on the name did not close it

    on.undo();
    QTRY_COMPARE(on.text(on.parts(), u"part-1"_s), u"Part 1"_s);
    QCOMPARE(on.name(u"sketch-1"_s), u"Hinge holes"_s);
    QCOMPARE(on.text(on.cards(), u"sketch-1"_s), u"Hinge holes"_s);

    QVERIFY(on.doubleClick(on.parts(), u"extrude-1"_s));
    on.type(u"Plate"_s, Qt::Key_Escape);
    QTRY_VERIFY(!on.field());
    QCOMPARE(on.name(u"extrude-1"_s), u"Extrude 1"_s);
    QCOMPARE(on.text(on.parts(), u"extrude-1"_s), u"Extrude 1"_s);
    QCOMPARE(on.stepName(u"extrude-1"_s), u"Extrude 1"_s);

    // The focus leaving the field keeps the old name too (C4).
    QVERIFY(on.doubleClick(on.parts(), u"extrude-1"_s));
    QTest::keyClicks(on.field(), u"Plate"_s);
    on.parts().setFocus(Qt::MouseFocusReason);
    QTRY_VERIFY(!on.field());
    QCOMPARE(on.name(u"extrude-1"_s), u"Extrude 1"_s);
}

// R-APP-028 TC-2: an empty name and a taken one are refused under the open field, and heard.
void ModelTreeRenameTest::refusedNames() {
    Named on;
    runCommand(on.project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":{"plane":"front"},"entities":[]})");
    runCommand(on.project, "create_part", R"({"name":"Part 2"})");
    QTRY_VERIFY(on.row(on.parts(), u"part-2"_s));
    QAccessible::setActive(true);
    const auto before = QAccessible::installUpdateHandler(hear);
    said.clear();
    QVERIFY(on.doubleClick(on.parts(), u"sketch-2"_s));
    QCOMPARE(on.field()->accessibleName(), u"New name of Sketch 2"_s);
    const auto refused = [&](const QString &name, const QString &reason) {
        on.type(name, Qt::Key_Return);
        QVERIFY(on.field());
        QCOMPARE(on.reason(), reason);
        QCOMPARE(on.field()->accessibleDescription(), reason);
        QCOMPARE(said.isEmpty() ? QString() : said.back(), reason);
        QTest::keyClick(on.field(), Qt::Key_Return); // Enter again keeps it open
        QVERIFY(on.field());
        QCOMPARE(on.name(u"sketch-2"_s), u"Sketch 2"_s);
    };
    refused({}, u"A name can't be empty"_s);
    refused(u"   "_s, u"A name can't be empty"_s);
    refused(u"sketch 1 "_s, u"Another sketch is called Sketch 1"_s);
    QCOMPARE(said.size(), 3);
    on.type(u"Hinge"_s, Qt::Key_Return);
    QTRY_VERIFY(!on.field());
    QCOMPARE(on.name(u"sketch-2"_s), u"Hinge"_s);

    QVERIFY(on.doubleClick(on.parts(), u"part-2"_s));
    on.type(u"PART 1"_s, Qt::Key_Return);
    QVERIFY(on.field());
    QCOMPARE(on.reason(), u"Another part is called Part 1"_s);
    QCOMPARE(said.back(), u"Another part is called Part 1"_s);
    QCOMPARE(on.name(u"part-2"_s), u"Part 2"_s);
    QTest::keyClick(on.field(), Qt::Key_Escape);
    QTRY_VERIFY(!on.field());
    QAccessible::installUpdateHandler(before);
    // Only "Hinge" changed the project: one undo brings back Sketch 2 and leaves Part 2 as it was.
    on.undo();
    QTRY_COMPARE(on.name(u"sketch-2"_s), u"Sketch 2"_s);
    QCOMPARE(on.name(u"part-2"_s), u"Part 2"_s);
}

// R-APP-028 TC-3: the arrow only opens and closes; Enter opens a sketch; F2 renames; the menus of a sketch, a part and a step.
void ModelTreeRenameTest::arrowEnterF2AndMenu() {
    Named on;
    on.showList(on.parts());
    QVERIFY(on.row(on.parts(), u"part-1"_s)->isExpanded());
    const auto rect = on.parts().visualItemRect(on.row(on.parts(), u"part-1"_s));
    const QPoint arrow(rect.left() - on.parts().indentation() / 2, rect.center().y());
    QTest::mouseClick(on.parts().viewport(), Qt::LeftButton, {}, arrow);
    QTRY_VERIFY(!on.row(on.parts(), u"part-1"_s)->isExpanded());
    QTest::qWait(QApplication::doubleClickInterval() + 50);
    QTest::mouseClick(on.parts().viewport(), Qt::LeftButton, {}, arrow);
    QTRY_VERIFY(on.row(on.parts(), u"part-1"_s)->isExpanded());
    QTest::qWait(50);
    QVERIFY(!on.field());

    on.press(on.parts(), u"sketch-1"_s, Qt::Key_Return);
    QTRY_VERIFY(on.mode().sketch());
    QCOMPARE(on.mode().sketch()->id, u"sketch-1"_s);
    QVERIFY(!on.field());
    on.mode().finish();
    QTRY_VERIFY(!on.mode().sketch());

    on.press(on.parts(), u"sketch-1"_s, Qt::Key_F2);
    QTRY_VERIFY(on.field());
    QCOMPARE(on.field()->text(), u"Sketch 1"_s);
    QTest::keyClick(on.field(), Qt::Key_Escape);
    QTRY_VERIFY(!on.field());
    QVERIFY(!on.mode().sketch());

    QCOMPARE(on.entries(u"sketch-1"_s), (QStringList{u"Edit sketch"_s, u"Rename"_s, u"Delete"_s}));
    QCOMPARE(on.entries(u"part-1"_s), (QStringList{u"Rename"_s, u"Delete"_s}));
    QCOMPARE(on.entries(u"extrude-1"_s), (QStringList{u"Edit"_s, u"Rename"_s, u"Delete"_s}));
    on.choose(u"sketch-1"_s, u"Edit sketch"_s);
    QTRY_VERIFY(on.mode().sketch());
    on.mode().finish();
    QTRY_VERIFY(!on.mode().sketch());
    on.choose(u"extrude-1"_s, u"Rename"_s);
    QTRY_VERIFY(on.field());
    QCOMPARE(on.field()->text(), u"Extrude 1"_s);
    QTest::keyClick(on.field(), Qt::Key_Escape);
    QTRY_VERIFY(!on.field());

    on.press(on.cards(), u"sketch-1"_s, Qt::Key_Return);
    QTRY_VERIFY(on.mode().sketch());
    QCOMPARE(on.mode().sketch()->id, u"sketch-1"_s);
    on.mode().finish();
    QTRY_VERIFY(!on.mode().sketch());

    // Delete takes a part away as one step of undo.
    on.choose(u"part-1"_s, u"Delete"_s);
    QTRY_VERIFY(on.project.parts().isEmpty());
    on.undo();
    QTRY_COMPARE(on.project.parts().size(), 1);
}

// R-SKT-038 TC-5: in the Sketches tab a double-click renames and Esc keeps the name; Enter and Edit sketch in the menu open a sketch.
void ModelTreeRenameTest::sketchOpensWithEnterNotDoubleClick() {
    Named on;
    runCommand(on.project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":{"plane":"front"},"entities":[]})");
    QTRY_VERIFY(on.row(on.cards(), u"sketch-2"_s));
    QVERIFY(on.doubleClick(on.cards(), u"sketch-1"_s));
    QCOMPARE(on.field()->text(), u"Sketch 1"_s);
    QTest::qWait(50);
    QVERIFY(!on.mode().sketch());
    QTest::keyClick(on.field(), Qt::Key_Escape);
    QTRY_VERIFY(!on.field());
    QCOMPARE(on.name(u"sketch-1"_s), u"Sketch 1"_s);
    QVERIFY(!on.mode().sketch());

    on.press(on.cards(), u"sketch-1"_s, Qt::Key_Enter);
    QTRY_VERIFY(on.mode().sketch());
    QCOMPARE(on.mode().sketch()->id, u"sketch-1"_s);
    QCOMPARE(on.text(on.cards(), u"sketch-1"_s), u"Sketch 1 (open)"_s);
    on.mode().finish();
    QTRY_VERIFY(!on.mode().sketch());

    on.showList(on.cards());
    on.choose(u"sketch-2"_s, u"Edit sketch"_s);
    QTRY_VERIFY(on.mode().sketch());
    QCOMPARE(on.mode().sketch()->id, u"sketch-2"_s);
    on.mode().finish();
    QTRY_VERIFY(!on.mode().sketch());
}

QTEST_MAIN(ModelTreeRenameTest)
#include "model_tree_rename_test.moc"
