// The common tools ahead of each type's own on the Model toolbar, SCR-SHELL-05.E2: R-TYPE-017 TC-2 and TC-3.
#include "app_window.h"
#include "model.h"
#include "start_window.h"
#include "theme.h"
#include "tool_bar.h"

#include <QAction>
#include <QMenu>
#include <QToolButton>
#include <QtTest>

#include <algorithm>

namespace {

using Qt::StringLiterals::operator""_s;

// The tools of every type, in the order of the data (R-TYPE-017 C1; Mirror beside Pattern, SCR-MODEL-11 I1).
const QStringList common = {u"sketch"_s, u"extrude"_s, u"revolve"_s, u"sweep"_s,   u"loft"_s,   u"edges"_s,
                            u"hole"_s,   u"pattern"_s, u"mirror"_s,  u"combine"_s, u"measure"_s};

// The app with a new project of one type, and its toolbar.
struct App : AppWindow {
    explicit App(const QString &type) : AppWindow({}, type) {}
    ToolRegister &tools = window.tools();
    ToolStrip *strip() const { return find<ToolStrip>(u"SCR-SHELL-05.E2"_s); }
    QString name(const QString &tool) const { return tools.action(tool)->iconText(); }
    QStringList names(const QStringList &ids) const {
        QStringList found;
        for (const auto &id : ids)
            found << name(id);
        return found;
    }
    // The tools that show beside each other, from the left.
    QStringList shown() const {
        QList<QToolButton *> buttons;
        for (auto *button : strip()->findChildren<QToolButton *>())
            if (button->isVisible() && button->defaultAction())
                buttons << button;
        std::sort(buttons.begin(), buttons.end(), [](const auto *a, const auto *b) { return a->x() < b->x(); });
        QStringList found;
        for (const auto *button : buttons)
            found << button->defaultAction()->iconText();
        return found;
    }
    // Those under "More", in its order.
    QStringList more() const {
        QStringList found;
        for (const auto *action : find<QToolButton>(u"moreTools"_s)->menu()->actions())
            found << action->iconText();
        return found;
    }
};

} // namespace

class CommonToolsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { useTheme(Theme::Light); }
    void commonToolsFirst();
    void aNarrowWindowKeepsThem();
};

// TC-2
void CommonToolsTest::commonToolsFirst() {
    for (const auto &type : {u"woodworking"_s, u"print3d"_s, u"electronics"_s, u"machining"_s}) {
        App app(type);
        app.settings.setShowsPictures(false); // 17 cards need more than 1600 px; aNarrowWindowKeepsThem has them
        if (type == u"woodworking"_s || type == u"electronics"_s)
            app.window.resize(1900, 1000); // they have the most tools; at 1600 px the last ones are under More
        QApplication::processEvents();
        const auto all = app.tools.tools({});
        const auto own = all.mid(common.size());
        QCOMPARE(all.first(common.size()), common);
        QVERIFY2(!own.isEmpty(), qPrintable(type));
        for (const auto &tool : own)
            QVERIFY2(!common.contains(tool) && own.count(tool) == 1, qPrintable(type + u' ' + tool));
        QVERIFY2(app.more().isEmpty(), qPrintable(type + u": "_s + app.more().join(u", "_s)));
        QCOMPARE(app.shown(), app.names(all));
        // Every common tool is built and can be used from its button, Revolve, Sweep and Loft too (#30).
        for (const auto &tool : common) {
            const auto *action = app.tools.action(tool);
            const auto buttons = app.strip()->findChildren<QToolButton *>();
            const auto button = std::ranges::find_if(buttons, [action](const QToolButton *one) { return one->defaultAction() == action; });
            QVERIFY2(app.tools.isBuilt(tool) && action->isEnabled(), qPrintable(type + u' ' + tool + u' ' + app.tools.whyNot(tool)));
            QVERIFY2(button != buttons.cend() && (*button)->isEnabled(), qPrintable(type + u' ' + tool));
        }

        // With a face selected only the tools that can use it, the common ones still first.
        QVERIFY(addBlock(app.project, 1));
        app.window.selection().set({faceOf(app.project, "extrude-1", 1600)});
        QApplication::processEvents();
        const auto onFace = app.shown() + app.more();
        QCOMPARE(onFace, app.names(app.tools.usableTools({})));
        QVERIFY2(onFace.size() < all.size(), qPrintable(type));
        QVERIFY(onFace.contains(app.name(u"sketch"_s)) && onFace.contains(app.name(u"extrude"_s)));
        const auto commonNames = app.names(common);
        const auto firstOwn = std::ranges::find_if(onFace, [&](const QString &tool) { return !commonNames.contains(tool); });
        QVERIFY2(std::all_of(firstOwn, onFace.cend(), [&](const QString &tool) { return !commonNames.contains(tool); }),
                 qPrintable(type + u": "_s + onFace.join(u", "_s)));
        app.window.selection().clear();

        app.settings.setShowsAllTools(true);
        QApplication::processEvents();
        const auto groups = app.tools.groups();
        QCOMPARE(groups.first().name, u"All crafts"_s);
        QCOMPARE(groups.first().tools.first(common.size()), common);
    }
}

// TC-3
void CommonToolsTest::aNarrowWindowKeepsThem() {
    App app(u"woodworking"_s);
    QVERIFY(app.settings.showsPictures());
    const auto own = app.tools.tools({}).mid(common.size());
    // The type's own, then those the app adds to the Model set, as Parameters.
    QCOMPARE(own.first(13), QStringList({u"cut_from_stock"_s, u"glue_up"_s, u"joinery"_s, u"cabinet"_s, u"drawers"_s, u"turning"_s, u"engrave"_s, u"inlay"_s, u"cut_list"_s, u"print_plans"_s, u"arrange"_s, u"exploded_view"_s, u"text"_s}));
    app.window.resize(2600, 1000);
    QApplication::processEvents();
    QVERIFY2(app.more().isEmpty(), qPrintable(app.more().join(u", "_s)));
    // Into "More", in this order: the type's own tools from the last, then the common ones from the last.
    QStringList expected;
    for (auto tool = own.crbegin(); tool != own.crend(); ++tool)
        expected << app.name(*tool);
    for (auto tool = common.crbegin(); tool != common.crend(); ++tool)
        expected << app.name(*tool);
    QStringList moved; // the tools in the order they went into "More"
    for (int width = app.strip()->width(); width > 300; width -= 10) {
        app.strip()->setFixedWidth(width);
        QApplication::processEvents();
        const auto now = app.more();
        for (const auto &tool : now)
            if (!moved.contains(tool))
                moved << tool;
        QVERIFY2(std::ranges::all_of(moved, [&](const QString &tool) { return now.contains(tool); }), qPrintable(QString::number(width)));
    }
    QVERIFY2(moved.size() > own.size() + 1, qPrintable(moved.join(u", "_s)));
    QCOMPARE(moved, expected.first(moved.size()));
}

QTEST_MAIN(CommonToolsTest)
#include "common_tools_test.moc"
