// The panel with the parameters: its headings, what its rows say, and what can be done with them
// (R-PRM-009 TC-4, R-PRM-010 TC-5, SCR-PARAM-01).
#include "delete_parameter_dialog.h"
#include "interface_scale.h"
#include "left_behind.h"
#include "parameters.h"
#include "parameters_panel.h"
#include "paste_parameters_dialog.h"
#include "selection.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QClipboard>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

bool add(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &more = {}, const QByteArray &kind = "length") {
    return runCommand(project, "add_parameter",
                      R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":")" + kind + "\"" + more + "}");
}

// A project with a panel over an empty widget in place of the 3D view.
struct Shown {
    Project project;
    Selection selection;
    QWidget view;
    ParametersPanel panel{project, selection, view, false};
    QTreeWidget *tree = panel.findChild<QTreeWidget *>();
    QMenu *menu = panel.findChild<QMenu *>(u"parametersMenu"_s);

    Shown() {
        project.create(u"print3d"_s);
        view.resize(1000, 700);
    }
    bool parts(std::initializer_list<const char *> names) {
        bool all = true;
        for (const auto *name : names)
            all = runCommand(project, "create_part", QByteArray(R"({"name":")") + name + "\"}") && all;
        return all;
    }
    void open() {
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        panel.open();
        QCoreApplication::processEvents();
    }
    QStringList headings() const {
        QStringList all;
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            all << tree->topLevelItem(i)->text(0);
        return all;
    }
    // Every text of the list, one line for each row.
    QStringList lines() const {
        QStringList all;
        for (QTreeWidgetItemIterator it(tree); *it; ++it)
            all << (*it)->text(0);
        return all;
    }
    // The row with a name below a heading at the top.
    QTreeWidgetItem *row(const QString &heading, const QString &name) const {
        for (QTreeWidgetItemIterator it(tree); *it; ++it) {
            const auto *top = *it;
            while (top->parent())
                top = top->parent();
            if ((*it)->text(0) == name && top->text(0) == heading && *it != top)
                return *it;
        }
        return nullptr;
    }
    void choose(QTreeWidgetItem *item) {
        QVERIFY(item);
        tree->setCurrentItem(item);
    }
    QString message() const {
        const auto *label = panel.findChild<QLabel *>(u"parametersMessage"_s);
        return label->isVisible() ? label->text() : QString();
    }
    // An action of the menu as it is for the chosen row.
    QAction *action(const char *name) const {
        emit menu->aboutToShow();
        for (auto *one : menu->actions())
            if (one->objectName() == QLatin1StringView(name))
                return one;
        return nullptr;
    }
    QAction *moveTo(const QString &place) const {
        const auto *places = action("moveParameter");
        for (auto *one : places->menu()->actions())
            if (one->text() == place)
                return one;
        return nullptr;
    }
};

constexpr const char *P1 = R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2,"press":0.05}}})";
constexpr const char *PLYWOOD = R"({"part":"part-1","stock":{"id":"ply","name":"plywood","values":{"thickness":18.0}}})";

} // namespace

class ParametersPanelTest : public QObject {
    Q_OBJECT
private slots:
    void init() { setInterfaceScale(100); }
    void cleanupTestCase() { setInterfaceScale(100); }
    void headingsAndHiddenValues();
    void valuesFromOutsideAreLocked();
    void everySourceHasItsHeading();
    void emptyAndThenNot();
    void aFormulaThatFails();
    void movesAValue();
    void refusesToMove();
    void copiesAndPastes();
    void copiesAGroup();
    void refusesOtherText();
    void deletes();
    void theMenuSaysWhyNot();
    void theMenuComesWithAKey();
    void closedHeadingsStayClosed();
    void keepsWhatHappensOverIt();
    void hasItsPlace_data();
    void hasItsPlace();
    void theTool();
};

// R-PRM-009 TC-4
void ParametersPanelTest::headingsAndHiddenValues() {
    Shown shown;
    QVERIFY(shown.parts({"Back", "Front", "Lid"}));
    QVERIFY(add(shown.project, "boss_h", "10"));
    QVERIFY(add(shown.project, "boss_h", "8", R"(,"part":"part-1")"));
    QVERIFY(add(shown.project, "boss_h", "12", R"(,"part":"part-2")"));
    QVERIFY(runCommand(shown.project, "set_printer", P1));
    shown.open();
    QCOMPARE(shown.headings(), (QStringList{u"Project"_s, u"Back"_s, u"Front"_s, u"Printer"_s}));
    QVERIFY(shown.lines().contains(u"Used in Back instead of the project's 10 mm"_s));
    QVERIFY(shown.lines().contains(u"Used in Front instead of the project's 10 mm"_s));
    QCOMPARE(shown.row(u"Back"_s, u"boss_h"_s)->data(0, Qt::AccessibleTextRole).toString(),
             u"boss_h, 8 mm, not used. Used in Back instead of the project's 10 mm"_s);
}

// R-PRM-010 TC-5. The way to the profile waits for the window that shows one, and says so.
void ParametersPanelTest::valuesFromOutsideAreLocked() {
    Shown shown;
    QVERIFY(runCommand(shown.project, "set_printer", P1));
    shown.open();
    auto *slip = shown.row(u"Printer"_s, u"printer.slip"_s);
    QVERIFY(slip);
    QVERIFY(!slip->icon(0).isNull());
    QVERIFY(!(slip->flags() & Qt::ItemIsEditable) || shown.tree->editTriggers() == QAbstractItemView::NoEditTriggers);
    QTest::mouseClick(shown.tree->viewport(), Qt::LeftButton, {}, shown.tree->visualItemRect(slip).center());
    QTest::mouseDClick(shown.tree->viewport(), Qt::LeftButton, {}, shown.tree->visualItemRect(slip).center());
    QVERIFY(!shown.tree->findChild<QLineEdit *>());
    auto *from = shown.tree->findChild<QToolButton *>(u"SCR-PARAM-01.E6"_s);
    QCOMPARE(from->text(), u"From P1"_s);
    QCOMPARE(from->accessibleName(), u"From P1"_s);
    QVERIFY(!from->isEnabled());
    QVERIFY(from->toolTip().contains(u"later version"));
    const auto before = readOutsideValues(shown.project).size();
    shown.choose(slip);
    QTest::keyClick(shown.tree, Qt::Key_Delete);
    QCOMPARE(shown.message(), u"Set in the printer profile P1"_s);
    QCOMPARE(readOutsideValues(shown.project).size(), before);
    QVERIFY(!shown.action("deleteParameter")->isEnabled());
    QCOMPARE(shown.action("moveParameter")->toolTip(), u"Set in the printer profile P1"_s);
}

// R-PRM-009 C7
void ParametersPanelTest::everySourceHasItsHeading() {
    Shown shown;
    QVERIFY(shown.parts({"rail", "Shelf"}));
    QVERIFY(add(shown.project, "w", "10"));
    QVERIFY(add(shown.project, "length", "w * 2", R"(,"part":"part-1","exposed":true)"));
    QVERIFY(runCommand(shown.project, "set_printer", P1));
    QVERIFY(runCommand(shown.project, "set_stock", PLYWOOD));
    shown.open();
    QCOMPARE(shown.headings(), (QStringList{u"Project"_s, u"Printer"_s, u"Material"_s, u"Library parts"_s}));
    QVERIFY(shown.row(u"Material"_s, u"rail"_s));
    QVERIFY(shown.row(u"Material"_s, u"stock.thickness"_s));
    QVERIFY(shown.row(u"Library parts"_s, u"length"_s)->toolTip(0).contains(u"rail.length"));
}

// SCR-PARAM-01 S1, and the panel follows the project while it is open
void ParametersPanelTest::emptyAndThenNot() {
    Shown shown;
    shown.open();
    const auto *empty = shown.panel.findChild<QLabel *>(u"noParameters"_s);
    QVERIFY(empty->isVisible());
    QVERIFY(add(shown.project, "wall", "2"));
    QVERIFY(!empty->isVisible());
    QVERIFY(shown.row(u"Project"_s, u"wall"_s));
    shown.project.undo();
    QVERIFY(empty->isVisible());
    QVERIFY(shown.headings().isEmpty());
}

// SCR-PARAM-01 S2, R-PRM-010 C6
void ParametersPanelTest::aFormulaThatFails() {
    Shown shown;
    QVERIFY(runCommand(shown.project, "set_printer", P1));
    QVERIFY(add(shown.project, "gap", "printer.slip * 2"));
    QVERIFY(runCommand(shown.project, "set_printer", "{}"));
    shown.open();
    auto *gap = shown.row(u"Project"_s, u"gap"_s);
    QCOMPARE(gap->text(2), u"0.4 mm"_s); // the last good value stays
    QVERIFY2(shown.lines().contains(u"No printer is chosen"_s), qPrintable(shown.lines().join(u'\n')));
    QVERIFY(gap->data(0, Qt::AccessibleTextRole).toString().contains(u"No printer is chosen"));
}

// R-PRM-009 C6
void ParametersPanelTest::movesAValue() {
    Shown shown;
    QVERIFY(shown.parts({"Back", "Front"}));
    QVERIFY(add(shown.project, "rib_t", "2", R"(,"part":"part-1")"));
    shown.open();
    shown.choose(shown.row(u"Back"_s, u"rib_t"_s));
    QVERIFY(shown.moveTo(u"Back"_s)->isChecked());
    QVERIFY(!shown.moveTo(u"Back"_s)->isEnabled());
    shown.moveTo(u"Project"_s)->trigger();
    QCOMPARE(shown.headings(), QStringList{u"Project"_s});
    QCOMPARE(shown.message(), QString());
    QVERIFY(shown.row(u"Project"_s, u"rib_t"_s)->isSelected()); // the next thing can be done with it at once
    shown.moveTo(u"Front"_s)->trigger();
    QCOMPARE(shown.headings(), QStringList{u"Front"_s});
    shown.project.undo();
    QCOMPARE(shown.headings(), QStringList{u"Project"_s});
}

void ParametersPanelTest::refusesToMove() {
    Shown shown;
    QVERIFY(shown.parts({"Back", "Front"}));
    QVERIFY(add(shown.project, "wall", "2"));
    QVERIFY(runCommand(shown.project, "add_extrude", R"({"part":"part-2","width":10,"depth":10,"distance":"wall"})"));
    shown.open();
    shown.choose(shown.row(u"Project"_s, u"wall"_s));
    shown.moveTo(u"Back"_s)->trigger();
    QVERIFY2(shown.message().contains(u"Front"), qPrintable(shown.message()));
    QCOMPARE(shown.headings(), QStringList{u"Project"_s});
    QVERIFY(shown.moveTo(u"Front"_s));
    shown.moveTo(u"Front"_s)->trigger(); // its only use is there
    QCOMPARE(shown.headings(), QStringList{u"Front"_s});
    QCOMPARE(shown.message(), QString());
}

// R-PRM-011 C1, C2, C6
void ParametersPanelTest::copiesAndPastes() {
    Shown from, to;
    QVERIFY(add(from.project, "grid", "42"));
    from.open();
    from.choose(from.row(u"Project"_s, u"grid"_s));
    QTest::keySequence(from.tree, QKeySequence::Copy);
    QVERIFY2(from.message().startsWith(u"Copied 1 value"), qPrintable(from.message()));
    to.open();
    QTimer::singleShot(0, qApp, [] {
        if (auto *dialog = qobject_cast<PasteParametersDialog *>(QApplication::activeModalWidget()))
            dialog->findChild<QPushButton *>(u"addSet"_s)->click();
    });
    QTest::keySequence(to.tree, QKeySequence::Paste);
    QVERIFY(to.lines().contains(u"grid"_s));
    to.project.undo();
    QVERIFY(!to.project.undoStep());
    QVERIFY(to.lines().isEmpty());
}

void ParametersPanelTest::copiesAGroup() {
    Shown shown;
    QVERIFY(add(shown.project, "grid", "42", R"(,"group":"Gridfinity")"));
    QVERIFY(add(shown.project, "unit_h", "7", R"(,"group":"Gridfinity")"));
    QVERIFY(add(shown.project, "other", "1"));
    shown.open();
    shown.choose(shown.row(u"Project"_s, u"Gridfinity"_s)); // the heading stands for what is under it
    shown.action("copySet")->trigger();
    QCOMPARE(shown.message(), u"Copied 2 values as the set Gridfinity"_s);
    const auto set = QGuiApplication::clipboard()->text();
    QVERIFY(set.contains(u"unit_h") && !set.contains(u"other"));
}

void ParametersPanelTest::refusesOtherText() {
    Shown shown;
    shown.open();
    QGuiApplication::clipboard()->setText(u"a letter"_s);
    shown.panel.findChild<QPushButton *>(u"SCR-PARAM-01.E12"_s)->click();
    QCOMPARE(shown.message(), u"This isn't a set of parameters"_s);
    QVERIFY(add(shown.project, "wall", "2"));
    shown.choose(shown.row(u"Project"_s, u"wall"_s));
    shown.panel.close();
    shown.panel.open();
    QCOMPARE(shown.message(), QString()); // an old message does not come back
}

void ParametersPanelTest::deletes() {
    Shown shown;
    QVERIFY(add(shown.project, "wall", "2"));
    QVERIFY(add(shown.project, "inner", "wall * 2"));
    shown.open();
    bool asked = false;
    QTimer::singleShot(0, qApp, [&] {
        if (auto *dialog = qobject_cast<DeleteParameterDialog *>(QApplication::activeModalWidget())) {
            asked = true;
            dialog->reject();
        }
    });
    shown.choose(shown.row(u"Project"_s, u"wall"_s));
    QTest::keyClick(shown.tree, Qt::Key_Delete);
    QVERIFY(asked); // it is in use
    QVERIFY(shown.row(u"Project"_s, u"wall"_s));
    shown.choose(shown.row(u"Project"_s, u"inner"_s));
    QTest::keyClick(shown.tree, Qt::Key_Backspace);
    QVERIFY(!shown.row(u"Project"_s, u"inner"_s));
    shown.project.undo();
    QVERIFY(shown.row(u"Project"_s, u"inner"_s));
}

void ParametersPanelTest::theMenuSaysWhyNot() {
    Shown shown;
    shown.open();
    for (const char *name : {"renameParameter", "moveParameter", "copySet", "deleteParameter"}) {
        const auto *action = shown.action(name);
        QVERIFY2(action && !action->isEnabled() && !action->toolTip().isEmpty() && action->toolTip() != action->text(), name);
    }
    QVERIFY(shown.action("pasteSetHere")->isEnabled());
    QVERIFY(add(shown.project, "a", "1"));
    QVERIFY(add(shown.project, "b", "1"));
    shown.choose(shown.row(u"Project"_s, u"a"_s));
    QCOMPARE(shown.action("moveParameter")->toolTip(), u"This project has no parts yet"_s);
    QVERIFY(shown.action("deleteParameter")->isEnabled());
    shown.row(u"Project"_s, u"b"_s)->setSelected(true);
    QCOMPARE(shown.action("deleteParameter")->toolTip(), u"Choose one value first"_s);
    QVERIFY(shown.action("copySet")->isEnabled());
    const auto *add = shown.panel.findChild<QPushButton *>(u"SCR-PARAM-01.E1"_s);
    QVERIFY(!add->isEnabled() && !add->toolTip().isEmpty());
}

void ParametersPanelTest::theMenuComesWithAKey() {
    Shown shown;
    QVERIFY(add(shown.project, "a", "1"));
    shown.open();
    for (const auto &[key, with] : {std::pair{Qt::Key_Menu, Qt::NoModifier}, {Qt::Key_F10, Qt::ShiftModifier}}) {
        QTest::keyClick(shown.tree, key, with);
        QVERIFY(shown.menu->isVisible());
        shown.menu->hide();
    }
}

void ParametersPanelTest::closedHeadingsStayClosed() {
    Shown shown;
    QVERIFY(shown.parts({"Back"}));
    QVERIFY(add(shown.project, "a", "1"));
    QVERIFY(add(shown.project, "b", "1", R"(,"part":"part-1")"));
    shown.open();
    shown.tree->topLevelItem(0)->setExpanded(false);
    QCoreApplication::processEvents();
    const int lower = shown.panel.height();
    QVERIFY(add(shown.project, "c", "1", R"(,"part":"part-1")"));
    QCoreApplication::processEvents();
    QVERIFY(!shown.tree->topLevelItem(0)->isExpanded());
    QVERIFY(shown.tree->topLevelItem(1)->isExpanded());
    QVERIFY(shown.panel.height() > lower);
}

// What is clicked, turned or typed over the panel must not reach the model below it.
void ParametersPanelTest::keepsWhatHappensOverIt() {
    Shown shown;
    QVERIFY(add(shown.project, "a", "1"));
    shown.open();
    struct Seen : QObject {
        int count = 0;
        bool eventFilter(QObject *, QEvent *event) override {
            for (const auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease, QEvent::Wheel, QEvent::KeyPress, QEvent::ContextMenu})
                count += event->type() == type;
            return false;
        }
    } seen;
    shown.view.installEventFilter(&seen);
    QTest::mouseClick(&shown.panel, Qt::LeftButton, {}, {3, 3});
    QTest::mouseClick(&shown.panel, Qt::RightButton, {}, {3, 3});
    QTest::keyClick(shown.tree, Qt::Key_X);
    QWheelEvent wheel({3, 3}, shown.panel.mapToGlobal(QPointF(3, 3)), {}, {0, 120}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(&shown.panel, &wheel);
    QVERIFY(wheel.isAccepted());
    QCOMPARE(seen.count, 0);
}

void ParametersPanelTest::hasItsPlace_data() {
    QTest::addColumn<int>("percent");
    QTest::addColumn<QSize>("size");
    for (const int percent : {100, 150, 200})
        for (const auto size : {QSize(500, 300), QSize(800, 500), QSize(1400, 900)})
            QTest::addRow("%d %% in %dx%d", percent, size.width(), size.height()) << percent << size;
}

// It stays inside the view and off the buttons at the right edge; what does not fit can be scrolled to.
void ParametersPanelTest::hasItsPlace() {
    QFETCH(const int, percent);
    QFETCH(const QSize, size);
    Shown shown;
    for (int i = 0; i < 40; ++i)
        QVERIFY(add(shown.project, "value_" + QByteArray::number(i), QByteArray::number(i)));
    QWidget buttons(&shown.view);
    buttons.setGeometry(size.width() - 60, 10, 50, 200);
    setInterfaceScale(percent);
    shown.view.resize(size);
    shown.open();
    const auto place = shown.panel.geometry();
    QVERIFY2(shown.view.rect().contains(place), qPrintable(u"%1x%2 at %3,%4"_s.arg(place.width()).arg(place.height()).arg(place.x()).arg(place.y())));
    QVERIFY(!place.intersects(buttons.geometry()));
    const auto *done = shown.panel.findChild<QPushButton *>(u"SCR-PARAM-01.E9"_s);
    QVERIFY(shown.panel.rect().contains(QRect(done->mapTo(&shown.panel, QPoint()), done->size())));
    auto *last = shown.row(u"Project"_s, u"value_39"_s);
    shown.tree->scrollToItem(last);
    QVERIFY(shown.tree->viewport()->rect().intersects(shown.tree->visualItemRect(last)));
}

// SCR-PARAM-01 E9, I1: it is open for as long as its tool is on.
void ParametersPanelTest::theTool() {
    Project project;
    Settings settings;
    StartWindow window(project, settings);
    project.create(u"print3d"_s);
    QVERIFY(add(project, "wall", "2"));
    window.resize(1280, 800);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *panel = window.findChild<ParametersPanel *>();
    QVERIFY(!panel->isVisible());
    QVERIFY(window.tools().isBuilt(u"parameters"_s));
    window.tools().start(u"parameters"_s);
    QVERIFY(panel->isVisible());
    QVERIFY(panel->isAncestorOf(window.focusWidget()));
    panel->findChild<QPushButton *>(u"SCR-PARAM-01.E9"_s)->click();
    QVERIFY(!panel->isVisible());
    QVERIFY(window.tools().active().isEmpty());
    QCOMPARE(window.focusWidget(), &window.viewport());
    window.tools().start(u"parameters"_s);
    QTest::keyClick(window.focusWidget(), Qt::Key_Escape);
    QVERIFY(!panel->isVisible());
}

QTEST_MAIN(ParametersPanelTest)
#include "parameters_panel_test.moc"
