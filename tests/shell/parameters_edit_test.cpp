// Typing in the panel with the parameters: new ones, other values and names, groups, the switch of a yes or no, the search, and what
// becomes of what is typed (R-PRM-005 TC-1 to TC-4, SCR-PARAM-01).
#include "interface_scale.h"
#include "parameters_panel.h"
#include "parameters_tree.h"
#include "selection.h"
#include "value_form.h"

#include <QApplication>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QScrollBar>
#include <QTabBar>
#include <QTreeWidgetItemIterator>

#include <memory>
#include <utility>

namespace {

// A project with its panel, and a button beside it that can have the focus.
struct Edited {
    Project project;
    Selection selection;
    QWidget view;
    ParametersPanel panel{project, selection, view, false};
    ParametersTree *tree = panel.findChild<ParametersTree *>();
    QLineEdit *search = panel.findChild<QLineEdit *>(u"SCR-PARAM-01.E7"_s);
    QPushButton *addButton = panel.findChild<QPushButton *>(u"SCR-PARAM-01.E1"_s);
    QPushButton *done = panel.findChild<QPushButton *>(u"SCR-PARAM-01.E9"_s);

    Edited() {
        project.create(u"print3d"_s);
        view.resize(1100, 800);
    }
    bool open() {
        view.show();
        view.activateWindow();
        if (!QTest::qWaitForWindowActive(&view))
            return false;
        panel.open();
        QCoreApplication::processEvents();
        return panel.isVisible();
    }
    QWidget *box() const {
        for (auto *one : tree->viewport()->findChildren<QWidget *>(u"rowFields"_s, Qt::FindDirectChildrenOnly))
            if (one->isVisible())
                return one;
        return nullptr;
    }
    // The fields of the row that is being typed.
    QLineEdit *name() const { return box() ? box()->findChild<QLineEdit *>(u"SCR-PARAM-01.E2"_s) : nullptr; }
    ValueField *value() const { return box() ? box()->findChild<ValueField *>() : nullptr; }
    static void type(const QString &text) { QTest::keyClicks(QApplication::focusWidget(), text); }
    static void press(Qt::Key key, Qt::KeyboardModifiers with = Qt::NoModifier) {
        QTest::keyClick(QApplication::focusWidget(), key, with);
        QCoreApplication::processEvents();
    }
    QTreeWidgetItem *row(const QString &name) const { return tree->rowOf(named(project, name).id); }
    // The names, in their order, under the heading of a group; those in no group for an empty one.
    QStringList names(const QString &group = {}) const {
        QStringList all;
        for (const auto &one : tree->parameters())
            if (one.group == group)
                all << one.name;
        return all;
    }
    // The names of all rows that are in the list.
    QStringList shown() const {
        QStringList all;
        for (const auto &one : tree->parameters())
            if (const auto *row = tree->rowOf(one.id); row && !row->isHidden())
                all << one.name;
        return all;
    }
    void click(const QString &name, int column) const {
        auto *item = row(name);
        QVERIFY(item);
        tree->scrollToItem(item);
        const auto cell = tree->visualRect(tree->indexFromItem(item, column));
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, cell.center());
        QCoreApplication::processEvents();
    }
    void edit(const QString &name, const QString &text) const {
        click(name, ParametersTree::VALUE);
        QVERIFY(value());
        QVERIFY(value()->line()->hasFocus());
        type(text);
    }
    QAction *action(const char *name) const {
        auto *menu = panel.findChild<QMenu *>(u"parametersMenu"_s);
        emit menu->aboutToShow();
        for (auto *one : menu->actions())
            if (one->objectName() == QLatin1StringView(name))
                return one;
        return nullptr;
    }
    QString message() const {
        const auto *label = panel.findChild<QLabel *>(u"parametersMessage"_s);
        return label->isVisible() ? label->text() : QString();
    }
    QString empty() const {
        const auto *label = panel.findChild<QLabel *>(u"noParameters"_s);
        return label->isVisible() ? label->text() : QString();
    }
};

bool addTo(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &group) {
    return runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","group":")" + group + "\"}");
}

const QList<std::pair<QString, QString>> SYSTEM{{u"grid"_s, u"42 mm"_s}, {u"unit_h"_s, u"7 mm"_s}};
const QList<std::pair<QString, QString>> BIN{{u"units_x"_s, u"2"_s},      {u"units_y"_s, u"3"_s},   {u"height_u"_s, u"6"_s},
                                             {u"wall"_s, u"1.2 mm"_s},    {u"floor_t"_s, u"=wall * 2"_s}, {u"radius"_s, u"4 mm"_s},
                                             {u"lip"_s, u"unit_h / 2"_s}, {u"magnets"_s, u"yes"_s}};

} // namespace

class ParametersEditTest : public QObject {
    Q_OBJECT
private slots:
    void init() { setInterfaceScale(100); }
    void tenValuesByKeyboard();
    void aFormulaRow();
    void anErrorAndTheSearch();
    void emptyAndARemovedGroup();
    void theSwitch();
    void tabGoesOn();
    void escapeLeavesEverything();
    void refusesANewRow();
    void aNewNameIsAskedFor();
    void renames();
    void renamesAGroup();
    void ordersByKeyAndMenu();
    void dropsInAnotherGroup();
    void dragsARow();
    void dropsInAnotherPart();
    void keepsWhatIsTyped();
    void theRowGoesAway();
    void anotherProject();
    void theUsesOfARow();
    void theKindOfAValue();
    void fitsWhenSmall_data();
    void fitsWhenSmall();
    void manyValues();
};

// TC-1: the groups are made in the panel, the values typed with Tab and Enter.
void ParametersEditTest::tenValuesByKeyboard() {
    Edited at;
    QVERIFY(at.open());
    QCOMPARE(QApplication::focusWidget(), at.addButton);
    for (const auto &[group, values] : {std::pair{u"System"_s, SYSTEM}, {u"Bin"_s, BIN}}) {
        at.action("addGroup")->trigger();
        QCOMPARE(QApplication::focusWidget(), at.name());
        Edited::type(group);
        Edited::press(Qt::Key_Return); // which opens the first row of the group
        bool tab = true;
        for (const auto &[name, value] : values) {
            QVERIFY2(at.name() && at.name()->hasFocus() && at.name()->text().isEmpty(), qPrintable(name));
            Edited::type(name);
            Edited::press(tab ? Qt::Key_Tab : Qt::Key_Return);
            QVERIFY2(at.value()->line()->hasFocus(), qPrintable(name));
            Edited::type(value);
            Edited::press(tab ? Qt::Key_Tab : Qt::Key_Return);
            QCOMPARE(at.message(), QString());
            tab = !tab;
        }
        Edited::press(Qt::Key_Escape); // the empty row goes, the others stay
        QVERIFY(!at.box());
        QVERIFY(at.panel.isVisible());
    }
    QCOMPARE(at.names(u"System"_s), (QStringList{u"grid"_s, u"unit_h"_s}));
    QCOMPARE(at.names(u"Bin"_s).size(), 8);
    QCOMPARE(at.row(u"lip"_s)->text(ParametersTree::RESULT), u"3.5 mm"_s);
    const auto *magnets = at.tree->itemWidget(at.row(u"magnets"_s), ParametersTree::VALUE);
    QVERIFY(magnets);
    QVERIFY(magnets->findChild<QAbstractButton *>(u"yes"_s)->isChecked());
    QVERIFY(!magnets->findChild<QAbstractButton *>(u"no"_s)->isChecked());
    const auto *group = at.row(u"grid"_s)->parent();
    QCOMPARE(group->childCount(), 2);
    at.project.undo();
    QCOMPARE(at.names(u"Bin"_s).size(), 7); // each row was one step
}

// TC-2
void ParametersEditTest::aFormulaRow() {
    Edited at;
    QVERIFY(add(at.project, "travel", "500"));
    QVERIFY(add(at.project, "rail_len", "travel + 100"));
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Rail"})"));
    QVERIFY(runCommand(at.project, "add_extrude", R"({"part":"part-1","width":"20","depth":"20","distance":"rail_len"})"));
    QVERIFY(at.open());
    const auto texts = [&at](const QString &name) {
        const auto *row = at.row(name);
        return QStringList{row->text(0), row->text(1), row->text(2), row->text(3)};
    };
    QCOMPARE(texts(u"rail_len"_s), (QStringList{u"rail_len"_s, u"travel + 100"_s, u"600 mm"_s, u"1"_s}));
    at.edit(u"travel"_s, u"1000"_s);
    QCOMPARE(named(at.project, u"rail_len"_s).result.shown, u"600 mm"_s); // not while it is typed
    at.search->setFocus();
    QCoreApplication::processEvents();
    QVERIFY(!at.box());
    QCOMPARE(texts(u"rail_len"_s), (QStringList{u"rail_len"_s, u"travel + 100"_s, u"1100 mm"_s, u"1"_s}));
    const auto size = at.project.query("expression", R"({"formula":"rail_len"})");
    QVERIFY(size && size->contains("1100"));
    at.project.undo();
    QCOMPARE(at.row(u"rail_len"_s)->text(2), u"600 mm"_s);
}

// TC-3
void ParametersEditTest::anErrorAndTheSearch() {
    Edited at;
    QVERIFY(add(at.project, "wall", "2"));
    for (int i = 0; i < 26; ++i)
        QVERIFY(add(at.project, "size_" + QByteArray::number(i), "3"));
    for (const char *name : {"rail_len", "top_Rail", "rail"})
        QVERIFY(add(at.project, name, "4"));
    QVERIFY(at.open());
    at.edit(u"size_3"_s, u"wall +"_s);
    Edited::press(Qt::Key_Return);
    QVERIFY(at.value()); // it stays, with the reason
    QCOMPARE(at.value()->line()->text(), u"wall +"_s);
    QVERIFY2(at.value()->problem().contains(u"I don't understand this after 'wall +'"), qPrintable(at.value()->problem()));
    QCOMPARE(named(at.project, u"size_3"_s).result.shown, u"3 mm"_s);
    QVERIFY(at.tree->viewport()->rect().contains(at.box()->geometry().center()));
    // Its row cannot be left for another one, and nothing of it is lost.
    at.click(u"wall"_s, ParametersTree::VALUE);
    QCOMPARE(at.value()->line()->text(), u"wall +"_s);
    QVERIFY(!at.message().isEmpty());
    Edited::press(Qt::Key_Escape);
    QVERIFY(!at.box());

    at.search->setFocus();
    Edited::type(u"rail"_s);
    QCOMPARE(at.shown(), (QStringList{u"rail_len"_s, u"top_Rail"_s, u"rail"_s}));
    Edited::type(u"xyz"_s);
    QCOMPARE(at.shown(), QStringList());
    QCOMPARE(at.empty(), u"No name has \"railxyz\" in it"_s);
    Edited::press(Qt::Key_Escape); // the first empties the search, and leaves the panel open
    QVERIFY(at.search->text().isEmpty());
    QCOMPARE(at.shown().size(), 30);
    QVERIFY(at.empty().isEmpty());
    Edited::type(u"top"_s);
    Edited::press(Qt::Key_Return);
    QVERIFY(at.tree->hasFocus());
    QVERIFY(at.row(u"top_Rail"_s)->isSelected());
}

// TC-4
void ParametersEditTest::emptyAndARemovedGroup() {
    {
        Edited at;
        QVERIFY(at.open());
        QCOMPARE(at.empty(), u"No named values yet · Add your main sizes first, like width or wall"_s);
        QCOMPARE(QApplication::focusWidget(), at.addButton);
        QCOMPARE(at.addButton->toolTip(), u"Type a name, Enter, a value, Enter"_s);
    }
    Edited at;
    for (const auto &[group, values] : {std::pair{"System", SYSTEM}, {"Bin", BIN}})
        for (const auto &[name, value] : values)
            QVERIFY(addTo(at.project, name.toUtf8(), QString(value).remove(u'=').toUtf8(), group));
    QVERIFY(at.open());
    QVERIFY(!at.action("removeGroup")->isEnabled());
    QVERIFY(at.tree->choose(ParameterPlace{PROJECT_SCOPE, u"System"_s}));
    at.action("removeGroup")->trigger();
    QCOMPARE(at.names(), (QStringList{u"grid"_s, u"unit_h"_s}));
    QCOMPARE(at.names(u"Bin"_s).size(), 8);
    QCOMPARE(at.row(u"grid"_s)->text(2), u"42 mm"_s);
    at.project.undo();
    QCOMPARE(at.names(u"System"_s).size(), 2);
}

// C4
void ParametersEditTest::theSwitch() {
    Edited at;
    QVERIFY(add(at.project, "magnets", "yes", "yes_no"));
    QVERIFY(at.open());
    const auto button = [&at](const QString &name) {
        return at.tree->itemWidget(at.row(u"magnets"_s), ParametersTree::VALUE)->findChild<QAbstractButton *>(name);
    };
    QTest::mouseClick(button(u"no"_s), Qt::LeftButton);
    QCoreApplication::processEvents();
    QCOMPARE(named(at.project, u"magnets"_s).text, u"no"_s);
    QVERIFY(button(u"no"_s)->isChecked() && !button(u"yes"_s)->isChecked());
    QTest::mouseClick(button(u"no"_s), Qt::LeftButton); // what it is already
    QCoreApplication::processEvents();
    QVERIFY(button(u"no"_s)->isChecked());
    QVERIFY(at.tree->choose(named(at.project, u"magnets"_s).id));
    at.tree->setFocus();
    Edited::press(Qt::Key_Space);
    QCOMPARE(named(at.project, u"magnets"_s).text, u"yes"_s);
    at.project.undo();
    QCOMPARE(named(at.project, u"magnets"_s).text, u"no"_s);
    QVERIFY(button(u"no"_s)->isChecked());
}

// E2: Tab uses a value and goes on to the next row, over the switches; Shift+Tab goes back.
void ParametersEditTest::tabGoesOn() {
    Edited at;
    for (const char *name : {"a", "b", "c"})
        QVERIFY(add(at.project, name, "1"));
    QVERIFY(at.open());
    at.edit(u"a"_s, u"5"_s);
    Edited::press(Qt::Key_Tab);
    QCOMPARE(named(at.project, u"a"_s).result.shown, u"5 mm"_s);
    QVERIFY(at.value()->line()->hasFocus());
    Edited::type(u"6"_s);
    Edited::press(Qt::Key_Tab);
    QCOMPARE(named(at.project, u"b"_s).result.shown, u"6 mm"_s);
    Edited::press(Qt::Key_Backtab);
    Edited::type(u"7"_s);
    Edited::press(Qt::Key_Return);
    QCOMPARE(named(at.project, u"b"_s).result.shown, u"7 mm"_s);
    QCOMPARE(named(at.project, u"c"_s).result.shown, u"1 mm"_s);
    QVERIFY(!at.box());
    QVERIFY(at.tree->hasFocus());
    QVERIFY(at.row(u"b"_s)->isSelected());
}

void ParametersEditTest::escapeLeavesEverything() {
    Edited at;
    QVERIFY(add(at.project, "a", "1"));
    QVERIFY(at.open());
    at.edit(u"a"_s, u"9"_s);
    Edited::press(Qt::Key_Escape);
    QVERIFY(!at.box() && at.panel.isVisible());
    QCOMPARE(named(at.project, u"a"_s).result.shown, u"1 mm"_s);
    QTest::mouseClick(at.addButton, Qt::LeftButton);
    Edited::type(u"b"_s);
    Edited::press(Qt::Key_Return);
    Edited::type(u"2"_s);
    Edited::press(Qt::Key_Escape);
    QCOMPARE(at.names(), QStringList{u"a"_s});
    QVERIFY(!at.tree->emptyRow());
}

// A name that is taken or none is refused before its value is typed, and what is there stays.
void ParametersEditTest::refusesANewRow() {
    Edited at;
    QVERIFY(add(at.project, "wall", "1"));
    QVERIFY(at.open());
    QTest::mouseClick(at.addButton, Qt::LeftButton);
    for (const auto &wrong : {u"wall"_s, u"2 sides"_s}) {
        at.name()->selectAll();
        Edited::type(wrong);
        Edited::press(Qt::Key_Return);
        QVERIFY(!at.message().isEmpty());
        QVERIFY(at.name()->hasFocus());
        QCOMPARE(at.name()->text(), wrong);
    }
    Edited::type(u"side"_s);
    Edited::press(Qt::Key_Return);
    QCOMPARE(at.message(), QString());
    Edited::press(Qt::Key_Return); // no value yet
    QVERIFY(at.box());
    QCOMPARE(at.names(), QStringList{u"wall"_s});
    Edited::type(u"=wall * "_s);
    Edited::press(Qt::Key_Return);
    QCOMPARE(at.value()->line()->text(), u"=wall * "_s);
    Edited::type(u"3"_s);
    Edited::press(Qt::Key_Return);
    QCOMPARE(named(at.project, u"side"_s).result.shown, u"3 mm"_s);
}

// R-PRM-006 C4 to C7 in the panel.
void ParametersEditTest::aNewNameIsAskedFor() {
    Edited at;
    QVERIFY(add(at.project, "wall", "2"));
    QVERIFY(at.open());
    at.edit(u"wall"_s, u"gap * 2"_s);
    inTheDialog([](QDialog &dialog) {
        auto *value = fieldsIn(dialog).first()->line();
        value->setFocus();
        value->selectAll();
        QTest::keyClicks(value, u"4"_s);
        QTest::keyClick(value, Qt::Key_Return);
    });
    QTest::keyClick(at.value()->line(), Qt::Key_Return);
    QCOMPARE(named(at.project, u"gap"_s).result.shown, u"4 mm"_s);
    QCOMPARE(named(at.project, u"wall"_s).result.shown, u"8 mm"_s);
    at.project.undo();
    QCOMPARE(at.names(), QStringList{u"wall"_s});
    QCOMPARE(named(at.project, u"wall"_s).result.shown, u"2 mm"_s);
    // Leaving the field asks nothing and makes nothing.
    at.view.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&at.view));
    at.edit(u"wall"_s, u"waal"_s);
    at.search->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(at.names(), QStringList{u"wall"_s});
    QCOMPARE(at.value()->line()->text(), u"waal"_s);
    QVERIFY(!at.value()->problem().isEmpty());
}

void ParametersEditTest::renames() {
    Edited at;
    QVERIFY(add(at.project, "wall", "2"));
    QVERIFY(add(at.project, "rib", "wall * 2"));
    QVERIFY(at.open());
    QVERIFY(at.tree->choose(named(at.project, u"wall"_s).id));
    at.tree->setFocus();
    Edited::press(Qt::Key_F2);
    QCOMPARE(QApplication::focusWidget(), at.name());
    Edited::type(u"rib"_s); // the core says that it is taken
    Edited::press(Qt::Key_Return);
    QVERIFY(!at.message().isEmpty());
    QCOMPARE(at.name()->text(), u"rib"_s);
    at.name()->selectAll();
    Edited::type(u"side"_s);
    Edited::press(Qt::Key_Return);
    QVERIFY(!at.box());
    QCOMPARE(at.row(u"rib"_s)->text(1), u"side * 2"_s);
    QVERIFY(at.row(u"side"_s)->isSelected());
    QVERIFY(at.tree->hasFocus());
    at.project.undo();
    QCOMPARE(at.row(u"rib"_s)->text(1), u"wall * 2"_s);
}

void ParametersEditTest::renamesAGroup() {
    Edited at;
    QVERIFY(addTo(at.project, "grid", "42", "System"));
    QVERIFY(addTo(at.project, "unit_h", "7", "System"));
    QVERIFY(addTo(at.project, "wall", "1", "Bin"));
    QVERIFY(at.open());
    QVERIFY(at.tree->choose(ParameterPlace{PROJECT_SCOPE, u"System"_s}));
    at.action("renameParameter")->trigger();
    Edited::type(u"Bin"_s);
    Edited::press(Qt::Key_Return);
    QVERIFY(at.message().contains(u"Bin"));
    at.name()->selectAll();
    Edited::type(u"Base"_s);
    Edited::press(Qt::Key_Return);
    QCOMPARE(at.names(u"Base"_s), (QStringList{u"grid"_s, u"unit_h"_s}));
    QCOMPARE(at.tree->groupsIn(PROJECT_SCOPE), (QStringList{u"Base"_s, u"Bin"_s}));
    at.project.undo();
    QCOMPARE(at.names(u"System"_s).size(), 2);
}

void ParametersEditTest::ordersByKeyAndMenu() {
    Edited at;
    for (const char *name : {"a", "b", "c"})
        QVERIFY(add(at.project, name, "1"));
    QVERIFY(at.open());
    QVERIFY(at.tree->choose(named(at.project, u"c"_s).id));
    at.tree->setFocus();
    QVERIFY(!at.action("moveDown")->isEnabled());
    Edited::press(Qt::Key_Up, Qt::AltModifier);
    QCOMPARE(at.names(), (QStringList{u"a"_s, u"c"_s, u"b"_s}));
    at.action("moveUp")->trigger();
    QCOMPARE(at.names(), (QStringList{u"c"_s, u"a"_s, u"b"_s}));
    QVERIFY(!at.action("moveUp")->isEnabled());
    QVERIFY(at.row(u"c"_s)->isSelected());
    Edited::press(Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(at.names(), (QStringList{u"a"_s, u"c"_s, u"b"_s}));
    // Put in a new group, which is named at once.
    for (auto *one : at.action("putInGroup")->menu()->actions())
        if (one->objectName() == u"putInNewGroup")
            one->trigger();
    Edited::type(u"Sizes"_s);
    Edited::press(Qt::Key_Return);
    QCOMPARE(at.names(u"Sizes"_s), QStringList{u"c"_s});
    QCOMPARE(at.names(), (QStringList{u"a"_s, u"b"_s}));
    QVERIFY(!at.box());
}

// C5: what a row that is dropped on another group says, and what the panel does with it.
void ParametersEditTest::dropsInAnotherGroup() {
    Edited at;
    QVERIFY(addTo(at.project, "grid", "42", "System"));
    QVERIFY(addTo(at.project, "unit_h", "7", "System"));
    QVERIFY(addTo(at.project, "wall", "1", "Bin"));
    QVERIFY(addTo(at.project, "lip", "1", "Bin"));
    QVERIFY(at.open());
    emit at.tree->dropped({named(at.project, u"unit_h"_s).id}, PROJECT_SCOPE, u"Bin"_s, named(at.project, u"lip"_s).id);
    QCOMPARE(at.names(u"System"_s), QStringList{u"grid"_s});
    QCOMPARE(at.names(u"Bin"_s), (QStringList{u"wall"_s, u"unit_h"_s, u"lip"_s}));
    QCOMPARE(at.message(), QString());
    at.project.undo();
    QCOMPARE(at.names(u"System"_s).size(), 2);
}

// The same with the events of a drag.
void ParametersEditTest::dragsARow() {
    Edited at;
    for (const auto &[name, group] : {std::pair{"grid", "System"}, {"unit_h", "System"}, {"wall", "Bin"}, {"lip", "Bin"}})
        QVERIFY(addTo(at.project, name, "1", group));
    QVERIFY(at.open());
    enum Where { above, onto, below };
    const auto drag = [&at](const QString &name, QTreeWidgetItem *target, Where where) {
        at.tree->choose(named(at.project, name).id); // as the press of the button does
        const std::unique_ptr<QMimeData> data(at.tree->model()->mimeData({at.tree->indexFromItem(at.row(name))}));
        const auto cell = at.tree->visualRect(at.tree->indexFromItem(target));
        const QPoint to(cell.center().x(), where == above ? cell.top() : where == below ? cell.bottom() : cell.center().y());
        QDragEnterEvent enter(QPointF(to), Qt::CopyAction | Qt::MoveAction, data.get(), Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(at.tree->viewport(), &enter);
        QDragMoveEvent move(QPointF(to), Qt::CopyAction | Qt::MoveAction, data.get(), Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(at.tree->viewport(), &move);
        QDropEvent drop(to, Qt::CopyAction | Qt::MoveAction, data.get(), Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(at.tree->viewport(), &drop);
        QCoreApplication::processEvents();
    };
    drag(u"lip"_s, at.row(u"wall"_s), above);
    QCOMPARE(at.names(u"Bin"_s), (QStringList{u"lip"_s, u"wall"_s}));
    drag(u"unit_h"_s, at.row(u"lip"_s), below);
    QCOMPARE(at.names(u"Bin"_s), (QStringList{u"lip"_s, u"unit_h"_s, u"wall"_s}));
    drag(u"grid"_s, at.row(u"wall"_s)->parent(), onto); // on a heading: at its end
    QCOMPARE(at.names(u"Bin"_s), (QStringList{u"lip"_s, u"unit_h"_s, u"wall"_s, u"grid"_s}));
    QCOMPARE(at.names(u"System"_s), QStringList());
    drag(u"grid"_s, at.row(u"wall"_s)->parent()->parent(), onto); // on "Project": in no group
    QCOMPARE(at.names(), QStringList{u"grid"_s});
    QCOMPARE(at.message(), QString());
}

void ParametersEditTest::dropsInAnotherPart() {
    Edited at;
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Back"})"));
    QVERIFY(add(at.project, "wall", "1"));
    QVERIFY(add(at.project, "rib", "2"));
    QVERIFY(add(at.project, "double", "wall * 2"));
    QVERIFY(at.open());
    emit at.tree->dropped({named(at.project, u"rib"_s).id}, u"part-1"_s, u"Ribs"_s, {});
    QCOMPARE(named(at.project, u"rib"_s).scope, u"part-1"_s);
    QCOMPARE(named(at.project, u"rib"_s).group, u"Ribs"_s);
    at.project.undo(); // the place and the group are one step
    QCOMPARE(named(at.project, u"rib"_s).scope, PROJECT_SCOPE);
    QCOMPARE(named(at.project, u"rib"_s).group, QString());
    // One that cannot go takes the others back.
    emit at.tree->dropped({named(at.project, u"rib"_s).id, named(at.project, u"wall"_s).id}, u"part-1"_s, QString(), {});
    QVERIFY(at.message().contains(u"wall"));
    QCOMPARE(named(at.project, u"rib"_s).scope, PROJECT_SCOPE);
    QCOMPARE(named(at.project, u"wall"_s).scope, PROJECT_SCOPE);
}

// What is typed is there after the panel was closed, after another change of the project, and at another size.
void ParametersEditTest::keepsWhatIsTyped() {
    Edited at;
    QVERIFY(add(at.project, "wall", "2"));
    QVERIFY(at.open());
    at.edit(u"wall"_s, u"3 + "_s);
    QVERIFY(add(at.project, "other", "1"));
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Back"})"));
    QCoreApplication::processEvents();
    QCOMPARE(at.value()->line()->text(), u"3 + "_s);
    QVERIFY(at.value()->line()->hasFocus());
    at.view.resize(700, 420);
    setInterfaceScale(150);
    QCoreApplication::processEvents();
    QCOMPARE(at.value()->line()->text(), u"3 + "_s);
    at.panel.close();
    QVERIFY(!at.panel.isVisible());
    at.panel.open();
    QCoreApplication::processEvents();
    QVERIFY(at.value());
    QCOMPARE(at.value()->line()->text(), u"3 + "_s);
    QVERIFY(at.value()->line()->hasFocus());
    Edited::press(Qt::Key_End);
    Edited::type(u"1"_s);
    Edited::press(Qt::Key_Return);
    QCOMPARE(named(at.project, u"wall"_s).result.shown, u"4 mm"_s);

    QTest::mouseClick(at.addButton, Qt::LeftButton);
    Edited::type(u"half"_s);
    at.done->setFocus(); // a name without a value stays in its row
    QCoreApplication::processEvents();
    QCOMPARE(at.name()->text(), u"half"_s);
    QCOMPARE(at.names().size(), 2);
}

void ParametersEditTest::theRowGoesAway() {
    Edited at;
    QVERIFY(add(at.project, "wall", "2"));
    QVERIFY(add(at.project, "other", "2"));
    QVERIFY(at.open());
    at.edit(u"wall"_s, u"77"_s);
    QVERIFY(runCommand(at.project, "delete_parameter", R"({"parameter":")" + named(at.project, u"wall"_s).id.toUtf8() + "\"}"));
    QCoreApplication::processEvents();
    QCoreApplication::processEvents();
    QVERIFY(!at.box());
    QVERIFY2(at.message().contains(u"77"), qPrintable(at.message() + u"|" + at.panel.findChild<QLabel *>(u"parametersMessage"_s)->text()));
}

void ParametersEditTest::anotherProject() {
    Edited at;
    QVERIFY(add(at.project, "wall", "2"));
    QVERIFY(at.open());
    at.edit(u"wall"_s, u"77"_s);
    at.project.create(u"print3d"_s);
    QCoreApplication::processEvents();
    QVERIFY(!at.box()); // the value belongs to nothing here
    QVERIFY(at.tree->parameters().isEmpty());
}

// E10
void ParametersEditTest::theUsesOfARow() {
    Edited at;
    QVERIFY(add(at.project, "wall", "2"));
    QVERIFY(add(at.project, "rib", "wall * 2"));
    QVERIFY(runCommand(at.project, "create_part", R"({"name":"Back"})"));
    QVERIFY(runCommand(at.project, "add_extrude", R"({"part":"part-1","width":"wall","depth":"20","distance":"20"})"));
    QVERIFY(at.open());
    QStringList wanted;
    connect(&at.project, &Project::placeWanted, this, [&wanted](const QString &id, const QString &field) { wanted << id + u':' + field; });
    at.click(u"wall"_s, ParametersTree::USES);
    auto *popup = at.panel.findChild<UsesPopup *>();
    QVERIFY(popup && popup->isVisible());
    const auto links = popup->findChildren<QLabel *>();
    bool used = false;
    for (auto *link : links)
        if (!used && link->text().contains(u"rib")) {
            used = true;
            QTest::mouseClick(link, Qt::LeftButton);
        }
    QVERIFY(used);
    QCOMPARE(wanted, QStringList{named(at.project, u"rib"_s).id + u':'});
    // The menu lists the same places.
    QVERIFY(at.tree->choose(named(at.project, u"wall"_s).id));
    QCOMPARE(at.action("usesOfParameter")->menu()->actions().size(), 2);
}

// A plain number has no unit until it has one.
void ParametersEditTest::theKindOfAValue() {
    Edited at;
    QVERIFY(at.open());
    QTest::mouseClick(at.addButton, Qt::LeftButton);
    for (const auto &text : {u"count"_s, u"3"_s}) {
        Edited::type(text);
        Edited::press(Qt::Key_Return);
    }
    Edited::press(Qt::Key_Escape);
    QCOMPARE(named(at.project, u"count"_s).result.shown, u"3"_s);
    at.edit(u"count"_s, u"3 mm"_s);
    Edited::press(Qt::Key_Return);
    QCOMPARE(named(at.project, u"count"_s).result.shown, u"3 mm"_s);
    at.edit(u"count"_s, u"8"_s); // it is a length now
    Edited::press(Qt::Key_Return);
    QCOMPARE(named(at.project, u"count"_s).result.shown, u"8 mm"_s);
}

void ParametersEditTest::fitsWhenSmall_data() {
    QTest::addColumn<int>("scale");
    QTest::addColumn<QSize>("size");
    for (const int scale : {100, 150, 200})
        for (const QSize size : {QSize(560, 420), QSize(800, 500), QSize(1400, 900)})
            QTest::addRow("%d percent, %dx%d", scale, size.width(), size.height()) << scale << size;
}

// The fields and their reason are in sight and not cut off in a window of any size.
void ParametersEditTest::fitsWhenSmall() {
    QFETCH(int, scale);
    QFETCH(QSize, size);
    Edited at;
    for (int i = 0; i < 20; ++i)
        QVERIFY(add(at.project, "size_" + QByteArray::number(i), "3"));
    setInterfaceScale(scale);
    at.view.resize(size);
    QVERIFY(at.open());
    QVERIFY(at.view.rect().contains(at.panel.geometry()));
    at.click(u"size_19"_s, ParametersTree::VALUE);
    QVERIFY(at.value());
    Edited::type(u"=size_"_s);
    QCoreApplication::processEvents();
    const auto *offered = at.value()->findChild<QListWidget *>(); // the names stand beside the line, also when its row grew
    QVERIFY(offered->isVisible());
    const auto *typed = at.value()->line();
    QVERIFY(!offered->geometry().intersects(QRect(typed->mapToGlobal(QPoint()), typed->size())));
    QVERIFY(at.tree->viewport()->rect().contains(QRect(typed->mapTo(at.tree->viewport(), QPoint()), typed->size())));
    at.tree->scrollToTop(); // they go with their line
    QCoreApplication::processEvents();
    QVERIFY(!offered->isVisible() || !offered->geometry().intersects(QRect(typed->mapToGlobal(QPoint()), typed->size())));
    Edited::press(Qt::Key_Escape);
    Edited::press(Qt::Key_Escape);
    at.edit(u"size_19"_s, u"size_3 +"_s);
    Edited::press(Qt::Key_Return);
    QCoreApplication::processEvents();
    const auto *field = at.value();
    QVERIFY(field);
    QVERIFY(field->height() >= field->heightForWidth(field->width()));
    QVERIFY(field->line()->width() >= field->line()->fontMetrics().horizontalAdvance(u"size_3 +"_s));
    const QRect line(field->line()->mapTo(at.tree->viewport(), QPoint()), field->line()->size());
    QVERIFY2(at.tree->viewport()->rect().contains(line), qPrintable(u"%1 in %2"_s.arg(line.bottom()).arg(at.tree->viewport()->height())));
    QVERIFY(at.view.rect().contains(at.panel.geometry()));
    for (const char *name : {"SCR-PARAM-01.E1", "SCR-PARAM-01.E7", "SCR-PARAM-01.E8", "SCR-PARAM-01.E9", "SCR-PARAM-01.E11"}) {
        const auto *part = at.panel.findChild<QWidget *>(QLatin1StringView(name));
        QVERIFY2(part && part->isVisible(), name);
        QVERIFY2(at.panel.rect().contains(QRect(part->mapTo(&at.panel, QPoint()), part->size())), name);
        QVERIFY2(part->width() >= part->minimumSizeHint().width(), name);
    }
}

// 200 values: a key in a field is at once there. The limit is generous, for it depends on the machine; the numbers are printed.
void ParametersEditTest::manyValues() {
    Edited at;
    for (int i = 0; i < 200; ++i)
        QVERIFY(add(at.project, "size_" + QByteArray::number(i), i ? "size_" + QByteArray::number(i - 1) + " + 1" : QByteArray("3")));
    QElapsedTimer timer;
    timer.start();
    QVERIFY(at.open());
    const auto opening = timer.nsecsElapsed();
    at.edit(u"size_1"_s, {});
    qint64 slowest = 0;
    for (const QChar key : u"=size_0 * 2 + 1"_s) {
        timer.restart();
        Edited::type(key);
        QCoreApplication::processEvents();
        slowest = std::max(slowest, timer.nsecsElapsed());
    }
    timer.restart();
    Edited::press(Qt::Key_Return);
    const auto using_ = timer.nsecsElapsed();
    QCOMPARE(named(at.project, u"size_199"_s).result.shown, u"205 mm"_s);
    qInfo("200 values: open %.1f ms, slowest key %.2f ms, use %.1f ms", double(opening) / 1e6, double(slowest) / 1e6, double(using_) / 1e6);
    QVERIFY(slowest < 500'000'000);
    QVERIFY(using_ < 3'000'000'000);
}

QTEST_MAIN(ParametersEditTest)
#include "parameters_edit_test.moc"
