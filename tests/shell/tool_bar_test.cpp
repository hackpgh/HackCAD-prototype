// The toolbar, SCR-SHELL-05: R-TYPE-006 TC-1 to TC-3.
#include "model.h"
#include "start_window.h"
#include "tool_bar.h"
#include "workspace_frame.h"

#include <QAction>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>
#include <QtTest>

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
    ToolStrip *strip() const { return find<ToolStrip>(u"SCR-SHELL-05.E2"_s); }
    // The tools that show beside each other.
    QStringList shown() const {
        QList<QToolButton *> buttons;
        for (auto *button : strip()->findChildren<QToolButton *>())
            if (button->isVisible() && button->objectName() != u"moreTools"_s)
                buttons << button;
        std::sort(buttons.begin(), buttons.end(), [](const auto *a, const auto *b) { return a->x() < b->x(); });
        QStringList names;
        for (const auto *button : buttons)
            names << button->defaultAction()->iconText();
        return names;
    }
    // Those under "More".
    QStringList more() const {
        QStringList names;
        for (const auto *action : find<QToolButton>(u"moreTools"_s)->menu()->actions())
            names << action->iconText();
        return names;
    }
    QStringList shelves() const {
        QStringList names;
        const auto *list = find<QListWidget>(u"SCR-SHELL-02.E6"_s);
        for (int i = 0; i < list->count(); ++i)
            names << list->item(i)->text();
        return names;
    }
};

} // namespace

class ToolBarTest : public QObject {
    Q_OBJECT
private slots:
    void theSwitcher();
    void toolsFollowTheSelection();
    void theActiveToolStays();
    void unbuiltToolsSaySo();
};

// TC-1
void ToolBarTest::theSwitcher() {
    App app({u"motion"_s, u"electronics"_s});
    const auto *switcher = app.find(u"SCR-SHELL-05.E1"_s);
    QVERIFY(switcher->isVisible());
    QStringList names;
    for (const auto *segment : switcher->findChildren<QPushButton *>())
        names << segment->text();
    QCOMPARE(names, QStringList({u"Model"_s, u"Motion"_s, u"Electronics"_s}));
    const auto tools = app.shown() + app.more();
    const auto shelves = app.shelves();
    app.find<QPushButton>(u"set-electronics"_s)->click();
    QCOMPARE(app.window.frame().toolSet(), u"electronics"_s);
    QCOMPARE((app.shown() + app.more()).size(), 5);
    QVERIFY(app.shown().contains(u"Board"_s));
    QCOMPARE(app.shelves().size(), 3);
    QVERIFY(app.shelves() != shelves);
    QCOMPARE(app.window.frame().workspace(), WorkspaceFrame::Model);
    QStringList inserted;
    for (const auto *action : app.find<QMenu>(u"insertMenu"_s)->actions())
        inserted << action->iconText();
    QCOMPARE(inserted, app.shown() + app.more());
    app.find<QPushButton>(u"set-model"_s)->click();
    QCOMPARE(app.shown() + app.more(), tools);
    QCOMPARE(app.shelves(), shelves);

    QVERIFY(app.project.create(u"print3d"_s));
    QVERIFY(!switcher->isVisible());
}

// TC-2
void ToolBarTest::toolsFollowTheSelection() {
    App app;
    QVERIFY(addBlock(app.project, 1));
    auto &tools = app.window.tools();
    tools.add(u"test"_s, u"Test tool"_s, ToolRegister::Edge);
    tools.build(u"test"_s, [] {}, [] {});
    const auto all = [&] { return app.shown() + app.more(); };
    const auto starting = all();
    QVERIFY(starting.contains(u"Sketch"_s));
    QVERIFY(!starting.contains(u"Test tool"_s));
    QVERIFY(!starting.contains(u"Hole"_s) || tools.whyNot(u"hole"_s).isEmpty());

    app.window.selection().set({faceOf(app.project, "extrude-1", 1600)});
    QStringList face;
    for (const auto &tool : all())
        if (QStringList{u"Sketch"_s, u"Push-pull"_s, u"Hole"_s, u"Fillet and chamfer"_s, u"Test tool"_s}.contains(tool))
            face << tool;
    QCOMPARE(face, QStringList({u"Sketch"_s, u"Push-pull"_s, u"Hole"_s, u"Fillet and chamfer"_s}));
    QCOMPARE(tools.whyNot(u"test"_s), u"Select an edge first"_s);
    QVERIFY(!tools.action(u"test"_s)->isEnabled());
    QCOMPARE(tools.action(u"test"_s)->toolTip(), u"Select an edge first"_s);

    app.window.selection().set({edgeOf(app.project, "extrude-1", 40)});
    QVERIFY(all().contains(u"Fillet and chamfer"_s));
    QVERIFY(all().contains(u"Test tool"_s));
    QVERIFY(!all().contains(u"Sketch"_s));
    QVERIFY(tools.action(u"test"_s)->isEnabled());
    app.window.selection().clear();
    QCOMPARE(all(), starting);
}

// TC-3
void ToolBarTest::theActiveToolStays() {
    App app({u"motion"_s, u"electronics"_s});
    QVERIFY(addBlock(app.project, 1));
    auto &tools = app.window.tools();
    int ended = 0;
    tools.build(u"extrude"_s, [] {}, [&] { ++ended; });
    app.window.selection().set({faceOf(app.project, "extrude-1", 1600)});
    tools.action(u"extrude"_s)->trigger();
    const auto active = [&] {
        for (const auto *button : app.strip()->findChildren<QToolButton *>())
            if (button->isVisible() && button->defaultAction() == tools.action(u"extrude"_s))
                return button->isChecked() && button->isEnabled();
        return false;
    };
    QVERIFY(active());
    app.window.selection().set({edgeOf(app.project, "extrude-1", 40)});
    QCOMPARE(tools.active(), u"extrude"_s);
    QVERIFY(active());
    const auto order = tools.usableTools({});
    for (const int width : {1600, 1280, 1000, 700, 420}) {
        app.strip()->setFixedWidth(width - 300);
        QApplication::processEvents();
        QVERIFY2(active(), qPrintable(QString::number(width)));
        QCOMPARE(app.shown().size() + app.more().size(), order.size());
        QStringList inOrder;
        for (const auto &tool : order)
            if (const auto name = tools.action(tool)->iconText(); app.more().contains(name))
                inOrder << name;
        QCOMPARE(app.more(), inOrder);
        QCOMPARE(app.find(u"moreTools"_s)->isVisible(), !app.more().isEmpty());
        for (const auto *button : app.strip()->findChildren<QToolButton *>())
            QVERIFY(!button->isVisible() || button->geometry().right() < app.strip()->width());
    }
    QVERIFY(!app.more().isEmpty());

    // No font and no width puts a button beyond the end.
    const auto usual = app.strip()->font();
    for (const int larger : {0, 4, 12}) {
        auto font = usual;
        font.setPointSizeF(usual.pointSizeF() + larger);
        app.strip()->setFont(font);
        for (auto *button : app.strip()->findChildren<QToolButton *>())
            button->setFont(font);
        QApplication::processEvents();
        const auto smallest = app.strip()->minimumSizeHint().width();
        for (int width = smallest - 20; width < 1300; width += width < smallest + 100 ? 1 : 23) {
            app.strip()->setFixedWidth(width);
            QApplication::processEvents();
            const auto place = u"%1 px, %2 pt larger"_s.arg(width).arg(larger);
            QVERIFY2(active(), qPrintable(place));
            QList<QRect> taken;
            for (const auto *button : app.strip()->findChildren<QToolButton *>()) {
                if (!button->isVisible())
                    continue;
                QVERIFY2(button->geometry().right() < width, qPrintable(place));
                QVERIFY2(width < smallest || button->width() >= button->sizeHint().width(), qPrintable(place));
                for (const auto &other : std::as_const(taken))
                    QVERIFY2(!other.intersects(button->geometry()), qPrintable(place));
                taken << button->geometry();
            }
        }
    }
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    QTest::keyClick(&app.window, Qt::Key_Escape);
    QCOMPARE(ended, 1);
    QVERIFY(tools.active().isEmpty());
    QVERIFY(!tools.action(u"extrude"_s)->isChecked());
    QCOMPARE(app.window.selection().items().size(), 1U); // Esc ended the tool, and only that
}

// A button never does nothing without saying why.
void ToolBarTest::unbuiltToolsSaySo() {
    App app({u"motion"_s, u"electronics"_s, u"cnc"_s, u"casting"_s});
    for (const auto &set : {QString(), u"motion"_s, u"electronics"_s, u"cnc"_s, u"casting"_s}) {
        QVERIFY(!app.window.tools().tools(set).isEmpty());
        for (const auto &tool : app.window.tools().tools(set)) {
            const auto *action = app.window.tools().action(tool);
            QVERIFY2(action, qPrintable(tool));
            QVERIFY(!action->isEnabled());
            QVERIFY2(action->toolTip().endsWith(u" comes in a later version"), qPrintable(action->toolTip()));
        }
    }
}

QTEST_MAIN(ToolBarTest)
#include "tool_bar_test.moc"
