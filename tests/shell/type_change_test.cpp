// Changing the type and the tool sets of an open project, DLG-SHELL-01: R-TYPE-007 TC-2 and TC-3.
#include "cards.h"
#include "model.h"
#include "short_label.h"
#include "start_window.h"
#include "tool_bar.h"
#include "type_dialog.h"
#include "workspace_frame.h"

#include <QAction>
#include <QCheckBox>
#include <QDir>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QTabBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include <functional>

namespace {

using Qt::StringLiterals::operator""_s;

// The app with a project.
struct App {
    Project project;
    Settings settings;
    StartWindow window{project, settings};

    explicit App(const QStringList &toolSets = {}, const QString &type = u"print3d"_s) {
        window.files().create({type, u"cam-slider"_s, {}, toolSets});
        window.resize(1600, 1000);
        window.show();
        QApplication::processEvents();
    }
    template <typename Widget = QWidget> Widget *find(const QString &name) const { return window.findChild<Widget *>(name); }
    QToolButton *chip() const { return find<QToolButton>(u"SCR-SHELL-02.E2"_s); }
    // Clicks an entry of the menu of the type.
    void chooseType(const QString &name) const {
        for (auto *action : chip()->menu()->actions())
            if (action->text() == name)
                return action->trigger();
        QFAIL("No such type");
    }
    // Does something in DLG-SHELL-01, opened from the menu.
    void inDialog(const std::function<void(TypeDialog &)> &act) const {
        bool done = false;
        QTimer::singleShot(0, &window, [&] {
            auto *dialog = qobject_cast<TypeDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            act(*dialog);
            done = true;
            dialog->reject(); // if it is still open
        });
        find<QAction>(u"projectToolSets"_s)->trigger();
        QVERIFY(done);
    }
    QStringList shelves() const {
        QStringList names;
        const auto *list = find<QListWidget>(u"SCR-SHELL-02.E6"_s);
        for (int i = 0; i < list->count(); ++i)
            names << list->item(i)->text();
        return names;
    }
    // Everything on the toolbar, also what is under "More".
    QList<QAction *> tools() const {
        QList<QAction *> found;
        for (const auto *button : find<ToolStrip>(u"SCR-SHELL-05.E2"_s)->findChildren<QToolButton *>())
            if (button->isVisible() && button->defaultAction()) // neither "More" nor the header of a group
                found << button->defaultAction();
        for (auto *action : find<QToolButton>(u"moreTools"_s)->menu()->actions()) {
            if (action->menu())
                found << action->menu()->actions();
            else
                found << action;
        }
        return found;
    }
};

QCheckBox *toolSet(const TypeDialog &dialog, const QString &id) {
    return dialog.findChild<QCheckBox *>(u"toolSet-"_s + id);
}

QString rowText(const TypeDialog &dialog, const QString &id) {
    return toolSet(dialog, id)->parentWidget()->findChild<ShortLabel *>()->text();
}

void press(const TypeDialog &dialog, const QString &button) { dialog.findChild<QPushButton *>(button)->click(); }

} // namespace

class TypeChangeTest : public QObject {
    Q_OBJECT
private slots:
    void changingChangesEverythingAtOnce();
    void onlyTheTypeAndTheSetsChange();
    void itIsSavedAndUndone();
    void allToolsByCraft();
    void theDialogShowsTheProject();
    void cancelAndNoChange();
    void setsOfAnotherTypeAreLeftOut();
    void aMissingTypeStays();
    void theDialogFitsEverywhere();
};

// R-TYPE-007 TC-2, without its last step: no Motion tool is built, so there is no feature made with one to open.
void TypeChangeTest::changingChangesEverythingAtOnce() {
    App app({u"motion"_s});
    QVERIFY(addBlock(app.project, 1));
    const QSignalSpy opened(&app.project, &Project::opened);
    const auto *switcher = app.find(u"SCR-SHELL-05.E1"_s);
    const auto *tabs = app.find<QTabBar>(u"SCR-SHELL-02.E1"_s);
    app.find<QPushButton>(u"set-motion"_s)->click();
    QCOMPARE(app.window.frame().toolSet(), u"motion"_s);
    app.window.frame().setWorkspace(WorkspaceFrame::Print);

    app.chooseType(u"Machining"_s);
    QCOMPARE(app.project.type(), u"machining"_s);
    QCOMPARE(app.project.toolSets(), QStringList{u"motion"_s});
    QCOMPARE(app.chip()->text(), u"Machining ▾"_s);
    QVERIFY(!tabs->isTabVisible(WorkspaceFrame::Print));
    QCOMPARE(app.window.frame().workspace(), WorkspaceFrame::Model);
    QVERIFY(switcher->isVisible());

    app.inDialog([](const TypeDialog &dialog) {
        toolSet(dialog, u"motion"_s)->click();
        QCOMPARE(rowText(dialog, u"motion"_s), u"Its tools will be hidden; what you made with them stays"_s);
        press(dialog, u"applyType"_s);
    });
    QVERIFY(app.project.toolSets().isEmpty());
    QVERIFY(!switcher->isVisible());
    QCOMPARE(app.window.frame().toolSet(), QString());
    QStringList expected, names;
    for (const auto &shelf : app.window.types().type(u"machining"_s)->shelves)
        expected << shelf.name;
    QCOMPARE(app.shelves(), expected);
    for (const auto *action : app.tools())
        names << action->iconText();
    QVERIFY(names.contains(u"Extrude"_s) && names.contains(u"Pocket"_s));
    for (const auto &tool : app.window.tools().tools(u"motion"_s))
        QVERIFY(!names.contains(app.window.tools().name(tool)));
    QCOMPARE(app.project.parts().size(), 1); // and what was made is still there
    QCOMPARE(app.project.features().size(), 1);
    QCOMPARE(opened.size(), 0);
}

// The sum of both changes, undone in one step each.
void TypeChangeTest::onlyTheTypeAndTheSetsChange() {
    App app;
    QVERIFY(addBlock(app.project, 1));
    const auto units = app.project.units();
    changeType(app.project, app.window.types(), u"woodworking"_s, {u"motion"_s, u"electronics"_s});
    QCOMPARE(app.project.type(), u"woodworking"_s);
    QCOMPARE(app.project.toolSets(), QStringList({u"motion"_s, u"electronics"_s}));
    QCOMPARE(app.project.units(), units);
    QCOMPARE(app.project.features().size(), 1);
    QVERIFY(app.project.undoStep());
    app.find<QAction>(u"editUndo"_s)->trigger();
    QCOMPARE(app.project.type(), u"print3d"_s);
    QVERIFY(app.project.toolSets().isEmpty());
    QCOMPARE(app.chip()->text(), u"3D print ▾"_s);
    QVERIFY(!app.find(u"SCR-SHELL-05.E1"_s)->isVisible());
    QCOMPARE(app.project.features().size(), 1);
    app.find<QAction>(u"editRedo"_s)->trigger();
    QCOMPARE(app.project.type(), u"woodworking"_s);
    QVERIFY(app.find(u"SCR-SHELL-05.E1"_s)->isVisible());
}

void TypeChangeTest::itIsSavedAndUndone() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const auto path = folder.filePath(u"Küche.hackcad"_s);
    App app({u"casting"_s});
    QVERIFY(app.project.save(path));
    app.chooseType(u"Electronics"_s);
    QVERIFY(app.project.saveState().unsaved);
    QVERIFY(app.project.save(path));
    Project again;
    QVERIFY(again.open(path));
    QCOMPARE(again.type(), u"electronics"_s);
    QCOMPARE(again.toolSets(), QStringList{u"casting"_s});
    app.project.undo();
    QCOMPARE(app.project.type(), u"print3d"_s);
    QCOMPARE(app.project.toolSets(), QStringList{u"casting"_s});
}

// R-TYPE-007 TC-3
void TypeChangeTest::allToolsByCraft() {
    App app;
    const auto &tools = app.window.tools();
    app.window.tools().add(u"edgeTool"_s, u"Edge tool"_s, ToolRegister::Edge);
    app.window.tools().build(u"edgeTool"_s, [] {}, [] {});
    const auto own = app.tools();
    auto *all = app.chip()->menu()->findChild<QAction *>(u"showAllTools"_s);
    all->trigger();
    QVERIFY(all->isChecked());
    QSet<QString> registered;
    QStringList crafts;
    qsizetype count = 0;
    for (const auto &group : tools.groups()) {
        crafts << group.name;
        count += group.tools.size();
        for (const auto &tool : group.tools)
            registered << tool;
    }
    QCOMPARE(count, registered.size()); // none is there twice
    for (const auto &type : app.window.types().types())
        for (const auto &tool : type.tools)
            QVERIFY2(registered.contains(tool.id), qPrintable(tool.id));
    for (const auto &set : app.window.types().toolSets())
        for (const auto &tool : set.tools)
            QVERIFY2(registered.contains(tool.id), qPrintable(tool.id));
    const auto shown = app.tools();
    QCOMPARE(shown.size(), registered.size());
    QCOMPARE(QSet<QAction *>(shown.begin(), shown.end()).size(), registered.size());
    QVERIFY(shown.size() > own.size());
    QVERIFY(crafts.contains(u"Woodworking"_s) && crafts.contains(u"Motion"_s));

    const auto *needsEdge = tools.action(u"edgeTool"_s);
    QVERIFY(shown.contains(needsEdge));
    QVERIFY(!needsEdge->isEnabled());
    QCOMPARE(needsEdge->toolTip(), u"Select an edge first"_s);

    // It stays on for other projects, until it is turned off.
    QVERIFY(app.settings.showsAllTools());
    app.chooseType(u"Machining"_s);
    QCOMPARE(app.tools().size(), registered.size());
    all->trigger();
    QVERIFY(app.tools().size() < registered.size());
}

void TypeChangeTest::theDialogShowsTheProject() {
    App app({u"motion"_s});
    TypeDialog dialog(app.project, app.window.types(), &app.window);
    dialog.show();
    dialog.activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), &dialog);
    const auto *card = dialog.findChild<TypeCard *>(u"type-print3d"_s);
    QVERIFY(card->isChecked());
    QCOMPARE(QApplication::focusWidget(), static_cast<const QWidget *>(card));
    QCOMPARE(dialog.findChildren<TypeCard *>().size(), 4);
    const auto *own = toolSet(dialog, u"print3d"_s);
    QVERIFY(own->isChecked() && !own->isEnabled());
    QCOMPARE(own->accessibleDescription(), u"Part of 3D print"_s);
    QVERIFY(toolSet(dialog, u"motion"_s)->isChecked() && toolSet(dialog, u"motion"_s)->isEnabled());
    QVERIFY(!toolSet(dialog, u"cnc"_s)->isChecked());

    dialog.findChild<TypeCard *>(u"type-electronics"_s)->click();
    QVERIFY(own->isEnabled() && !own->isChecked());
    QCOMPARE(toolSet(dialog, u"electronics"_s)->accessibleDescription(), u"Part of Electronics"_s);
    QCOMPARE(app.project.type(), u"print3d"_s); // not before "Apply"
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
    QCOMPARE(app.project.type(), u"electronics"_s);
    QCOMPARE(app.project.toolSets(), QStringList{u"motion"_s});
    QVERIFY(dialog.isHidden());
}

void TypeChangeTest::cancelAndNoChange() {
    App app({u"motion"_s, u"casting"_s});
    QVERIFY(!app.project.undoStep());
    app.inDialog([](TypeDialog &dialog) {
        dialog.findChild<TypeCard *>(u"type-machining"_s)->click();
        QTest::keyClick(&dialog, Qt::Key_Escape);
        QVERIFY(dialog.isHidden());
    });
    QCOMPARE(app.project.type(), u"print3d"_s);
    app.inDialog([](const TypeDialog &dialog) {
        toolSet(dialog, u"motion"_s)->click(); // off and on again
        toolSet(dialog, u"motion"_s)->click();
        press(dialog, u"applyType"_s);
    });
    app.chooseType(u"3D print"_s);
    QVERIFY(!app.project.undoStep());
    QCOMPARE(app.project.toolSets(), QStringList({u"motion"_s, u"casting"_s}));
    QVERIFY(app.chip()->menu()->actions().at(1)->isChecked()); // clicking the current type does not uncheck it
}

void TypeChangeTest::setsOfAnotherTypeAreLeftOut() {
    QTemporaryDir space;
    QVERIFY(QDir(space.path()).mkdir(u"profiles"_s));
    QFile file(space.filePath(u"profiles/plain.json"_s));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(R"({"id":"plain","name":"Plain","basedOn":"woodworking","toolSets":["casting"]})");
    file.close();
    App app;
    QSignalSpy read(&app.window.types(), &ProjectTypes::changed);
    app.settings.setSpaceFolder(space.path());
    QVERIFY(read.wait());
    for (const auto &[name, reason] : app.window.types().faulty())
        QFAIL(qPrintable(name + u' ' + reason));
    QVERIFY(app.window.types().type(u"plain"_s));
    QCOMPARE(app.chip()->menu()->actions().at(4)->text(), u"Plain"_s);
    app.inDialog([](const TypeDialog &dialog) {
        toolSet(dialog, u"motion"_s)->click();
        toolSet(dialog, u"casting"_s)->click();
        dialog.findChild<TypeCard *>(u"type-plain"_s)->click();
        QVERIFY(!toolSet(dialog, u"casting"_s)->isEnabled()); // part of this type
        press(dialog, u"applyType"_s);
    });
    QCOMPARE(app.project.type(), u"plain"_s);
    QCOMPARE(app.project.toolSets(), QStringList{u"motion"_s});
}

// A project of a space that this computer does not know is shown as the type it is based on, and keeps its own.
void TypeChangeTest::aMissingTypeStays() {
    App app;
    QVERIFY(runCommand(app.project, "set_type", R"({"type":"jewelry","basedOn":"print3d","toolSets":[]})"));
    QCOMPARE(app.project.type(), u"jewelry"_s);
    QCOMPARE(app.chip()->text(), u"3D print ▾"_s);
    app.inDialog([](const TypeDialog &dialog) {
        toolSet(dialog, u"motion"_s)->click();
        press(dialog, u"applyType"_s);
    });
    QCOMPARE(app.project.type(), u"jewelry"_s);
    QCOMPARE(app.project.toolSets(), QStringList{u"motion"_s});
}

// Linux has wider letters, and a person may choose larger ones.
void TypeChangeTest::theDialogFitsEverywhere() {
    App app({u"motion"_s});
    const auto usual = QApplication::font();
    const auto back = qScopeGuard([&] { QApplication::setFont(usual); });
    for (const int larger : {0, 3, 8}) {
        auto font = usual;
        font.setPointSizeF(usual.pointSizeF() + larger);
        QApplication::setFont(font);
        Project project;
        QVERIFY(project.create(Project::Start{u"print3d"_s, u"x"_s, {}, {u"motion"_s}}));
        TypeDialog dialog(project, app.window.types());
        dialog.show();
        for (const int width : {dialog.width(), 1000, dialog.minimumSizeHint().width()}) {
            dialog.resize(width, dialog.height());
            QApplication::processEvents();
            const auto place = u"%1 pt larger, %2 px"_s.arg(larger).arg(width);
            const auto *area = dialog.findChild<QScrollArea *>();
            QVERIFY2(area->horizontalScrollBar()->maximum() == 0 || width < 700, qPrintable(place));
            for (const auto *box : dialog.findChildren<QCheckBox *>())
                QVERIFY2(!box->isVisible() || box->width() >= box->sizeHint().width(), qPrintable(place));
            for (const auto *label : dialog.findChildren<QLabel *>())
                if (label->isVisible() && !qobject_cast<const ShortLabel *>(label) && !label->wordWrap())
                    QVERIFY2(label->width() >= label->sizeHint().width(), qPrintable(place + label->text()));
        }
    }
}

QTEST_MAIN(TypeChangeTest)
#include "type_change_test.moc"
