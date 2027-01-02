// The toolbar, SCR-SHELL-05: R-TYPE-006 TC-1 to TC-3, and its text, R-TYPE-016 TC-1 and TC-2.
#include "app_window.h"
#include "model.h"
#include "start_window.h"
#include "theme.h"
#include "tool_bar.h"
#include "waiting.h"
#include "workspace_frame.h"
#include "workspace_mode.h"

#include <QAction>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>
#include <QtTest>

#include <algorithm>
#include <cmath>

namespace {

using Qt::StringLiterals::operator""_s;

// The app with a project, and its toolbar.
struct App : AppWindow {
    using AppWindow::AppWindow;
    ToolStrip *strip() const { return find<ToolStrip>(u"SCR-SHELL-05.E2"_s); }
    // The tools that show beside each other.
    QStringList shown() const {
        QList<QToolButton *> buttons;
        for (auto *button : strip()->findChildren<QToolButton *>())
            if (button->isVisible() && button->defaultAction()) // neither "More" nor the header of a group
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
    // Turns "Show all tools" on, or off again.
    void showAll() const { find<QAction>(u"showAllTools"_s)->trigger(); }
    // Every text on the toolbar: tools, segments, titles of groups and "More".
    QList<QWidget *> texts() const {
        QList<QWidget *> found;
        auto *bar = find(u"SCR-SHELL-02.E4"_s);
        for (auto *button : bar->findChildren<QAbstractButton *>())
            found << button;
        for (auto *label : bar->findChildren<QLabel *>())
            found << label;
        return found;
    }
    QToolButton *button(const QAction *action) const {
        for (auto *button : strip()->findChildren<QToolButton *>())
            if (button->isVisible() && button->defaultAction() == action)
                return button;
        return nullptr;
    }
    // The place of a button as it is on the screen, with what is below it.
    QImage picture(const QWidget *part) {
        return window.grab(QRect(part->mapTo(&window, QPoint()), part->size())).toImage().convertToFormat(QImage::Format_RGB32);
    }
};

// The contrast of two colours as WCAG defines it, from 1 to 21.
double contrast(const QColor &a, const QColor &b) {
    const auto luminance = [](const QColor &colour) {
        const auto linear = [](double part) { return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(colour.redF()) + 0.7152 * linear(colour.greenF()) + 0.0722 * linear(colour.blueF());
    };
    const auto [dark, light] = std::minmax({luminance(a), luminance(b)});
    return (light + 0.05) / (dark + 0.05);
}

// The colour of the letters in a picture: the one that stands out most from the ground in its corner.
QColor letters(const QImage &picture) {
    const auto ground = picture.pixelColor(0, 0);
    auto found = ground;
    for (int y = 0; y < picture.height(); ++y)
        for (int x = 0; x < picture.width(); ++x)
            if (const auto colour = picture.pixelColor(x, y); contrast(colour, ground) > contrast(found, ground))
                found = colour;
    return found;
}

} // namespace

class ToolBarTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        useTheme(Theme::Light); // as the app does
        // Letters as wide as those of another system, in percent: Linux's are wider than the Mac's (#38).
        if (const int percent = qEnvironmentVariableIntValue("HACKCAD_TEST_LETTERS"); percent > 0) {
            auto letters = QApplication::font();
            letters.setLetterSpacing(QFont::PercentageSpacing, percent);
            QApplication::setFont(letters);
        }
    }
    void theSwitcher();
    void toolsFollowTheSelection();
    void theActiveToolStays();
    void unbuiltToolsSaySo();
    void textIsAsLargeAsTheSystems();
    void theBarGrowsWithItsFont();
    void theSmallestWidthIsNeverAnOldOne();
    void smallTextHasALimit();
    void unusableToolsAreReadable_data();
    void unusableToolsAreReadable();
    void unusableToolsAreReadableUnderMore();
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
    QCOMPARE((app.shown() + app.more()).size(), 11); // Board, Place part, Mounting plate, Route traces, Place from case, Enclosure, Cutout, Design check, Wiring list, Pin map and Reference board
    QVERIFY(app.shown().contains(u"Board"_s));
    QCOMPARE(app.shelves().size(), 5); // Boards, Components, Controls, Power and All shelves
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
    QCOMPARE(face, QStringList({u"Sketch"_s, u"Push-pull"_s, u"Fillet and chamfer"_s, u"Hole"_s})); // in the order of the common tools (R-TYPE-017 C1)
    QCOMPARE(tools.whyNot(u"test"_s), u"Select an edge first"_s);
    QVERIFY(!tools.action(u"test"_s)->isEnabled());
    QCOMPARE(tools.action(u"test"_s)->toolTip(), u"Select an edge first"_s);

    app.window.selection().set({edgeOf(app.project, "extrude-1", 40)});
    QVERIFY(all().contains(u"Fillet and chamfer"_s));
    QVERIFY(all().contains(u"Test tool"_s));
    QVERIFY(all().contains(u"Sketch"_s)); // it starts whatever is selected and drops the edge (R-SKT-051 C1)
    QVERIFY(tools.action(u"test"_s)->isEnabled());
    app.window.selection().clear();
    QCOMPARE(all(), starting);

    // A body, as the step that was just made leaves it chosen: what drills, raises and rounds it is offered, and starts (#424).
    app.window.selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}});
    for (const auto &[id, name] : {std::pair{u"extrude"_s, u"Extrude"_s}, {u"hole"_s, u"Hole"_s}, {u"edges"_s, u"Fillet and chamfer"_s},
                                   {u"turning"_s, QString()}, {u"edge_profile"_s, QString()}, {u"inlay"_s, QString()}, {u"carved_relief"_s, QString()}}) {
        QVERIFY2(name.isEmpty() || all().contains(name), qPrintable(id));
        QVERIFY2(tools.whyNot(id).isEmpty(), qPrintable(id + u": "_s + tools.whyNot(id)));
        QVERIFY2(tools.action(id)->isEnabled(), qPrintable(id));
    }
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
            QCOMPARE(app.window.tools().isBuilt(tool), QStringList({u"sketch"_s, u"parameters"_s, u"extrude"_s, u"revolve"_s, u"sweep"_s, u"loft"_s, u"measure"_s, u"hole"_s, u"edges"_s, u"chamfer"_s,
                                                                  u"pattern"_s, u"mirror"_s, u"combine"_s, u"shell"_s, u"draft"_s, u"split"_s, u"fits"_s, u"print_features"_s, u"edge_profile"_s, u"text"_s,
                                                                  u"board"_s, u"place_part"_s, u"mounting_plate"_s, u"reference_board"_s, u"enclosure"_s, u"cutout"_s, u"route"_s, u"place_from_case"_s, u"design_check"_s, u"wiring"_s, u"pin_map"_s, u"job_setup"_s, u"gear_pair"_s, u"carved_relief"_s}).contains(tool));
            if (app.window.tools().isBuilt(tool))
                continue;
            QVERIFY(!action->isEnabled());
            QVERIFY2(action->toolTip().endsWith(u" comes in a later version"), qPrintable(action->toolTip()));
        }
    }
}

// R-TYPE-016 TC-1
void ToolBarTest::textIsAsLargeAsTheSystems() {
    // macOS gives tool buttons a smaller font than other controls; here the test does it, on every system.
    const AppFont font;
    auto little = font.usual;
    little.setPointSizeF(font.usual.pointSizeF() - 3);
    QApplication::setFont(little, "QToolButton");
    App app({u"motion"_s, u"electronics"_s});
    for (const bool all : {false, true}) {
        if (all)
            app.showAll();
        QApplication::processEvents();
        const auto texts = app.texts();
        QVERIFY(texts.size() > 8);
        for (const auto *text : texts) {
            QVERIFY2(text->font().pointSizeF() >= QApplication::font().pointSizeF(), qPrintable(text->objectName()));
            QCOMPARE(text->font().pixelSize(), -1);
        }
    }
    QVERIFY(app.find(u"moreTools"_s)->isVisible());
}

// R-TYPE-016 TC-1
void ToolBarTest::theBarGrowsWithItsFont() {
    const AppFont font;
    App app({u"motion"_s, u"electronics"_s});
    const auto *bar = app.find(u"SCR-SHELL-02.E4"_s);
    const int usual = bar->height();
    for (const bool all : {false, true}) {
        if (all)
            app.showAll();
        for (const double points : {20.0, 13.0, 32.0, font.usual.pointSizeF()}) {
            font.set(points);
            for (const int width : {0, 1920, 1280, 960}) {
                if (width > 0) // first only the font is different
                    app.window.resize(width, 720);
                QApplication::processEvents();
                const auto place = u"%1 pt, %2 px wide, all tools %3"_s.arg(points).arg(width).arg(all);
                QVERIFY2(bar->height() >= QFontMetrics(QApplication::font()).height() + 8, qPrintable(place));
                int seen = 0;
                for (const auto *text : app.texts()) {
                    if (!text->isVisible())
                        continue;
                    ++seen;
                    const auto what = place + u", " + text->objectName() + u' ' + text->property("text").toString();
                    QVERIFY2(qFuzzyCompare(text->font().pointSizeF(), points), qPrintable(what));
                    QVERIFY2(text->height() >= text->sizeHint().height(), qPrintable(what));
                    QVERIFY2(text->width() >= text->sizeHint().width(), qPrintable(what));
                    QVERIFY2(bar->rect().contains(QRect(text->mapTo(bar, QPoint()), text->size())), qPrintable(what));
                }
                QVERIFY2(seen > 0, qPrintable(place));
                // Nothing is lost: what does not fit is under "More".
                QVERIFY2(app.find(u"moreTools"_s)->isVisible() == !app.more().isEmpty(), qPrintable(place));
            }
        }
        QCOMPARE(bar->height(), usual);
    }
    // Larger text does not make the window wider than a small laptop screen.
    font.set(20);
    for (int i = 0; i < 2; ++i) { // all tools, and those of the project with the tool sets
        QVERIFY2(app.window.minimumSizeHint().width() <= 1280, qPrintable(QString::number(app.window.minimumSizeHint().width())));
        app.showAll();
        QApplication::processEvents();
    }
}

// The smallest width of the window follows the letters in the first round of events, with any tools, and the bars of the modes
// that are not open have no part in it (#172).
void ToolBarTest::theSmallestWidthIsNeverAnOldOne() {
    const AppFont font;
    App app({u"motion"_s, u"electronics"_s});
    const auto width = [&app] { return app.window.minimumSizeHint().width(); };
    const auto settled = [&width] {
        settleLayout();
        return width();
    };
    for (const bool all : {true, false}) {
        app.showAll(); // on, then off
        settled();
        for (const double points : {20.0, 13.0, 32.0, font.usual.pointSizeF(), 20.0, 32.0}) {
            font.set(points);
            const int soon = width(), later = settled();
            QVERIFY2(soon == later, qPrintable(u"%1 pt, all tools %2: %3, then %4"_s.arg(points).arg(all).arg(soon).arg(later)));
        }
    }
    const int before = settled();
    int closed = 0;
    for (const auto *mode : app.window.frame().modes().all())
        if (auto *bar = mode->bar()) {
            QVERIFY(!mode->isOpen());
            bar->setMinimumWidth(5000);
            ++closed;
        }
    QVERIFY(closed > 0);
    QCOMPARE(settled(), before);
}

// R-TYPE-016 C3, the size that a hover card will use: 1.5 pt smaller, down to the small text of the system.
void ToolBarTest::smallTextHasALimit() {
    QFont font = QApplication::font();
    for (const auto &[size, smallest, expected] : {std::tuple{13.0, 11.0, 11.5}, {12.0, 11.0, 11.0}, {9.0, 8.0, 8.0}, {20.0, 8.0, 18.5}}) {
        font.setPointSizeF(size);
        QCOMPARE(smallFont(font, smallest).pointSizeF(), expected);
    }
}

void ToolBarTest::unusableToolsAreReadable_data() {
    QTest::addColumn<bool>("dark");
    QTest::addColumn<bool>("all");
    QTest::newRow("light, tools of the project") << false << false;
    QTest::newRow("light, all tools") << false << true;
    QTest::newRow("dark, tools of the project") << true << false;
    QTest::newRow("dark, all tools") << true << true;
}

// R-TYPE-016 TC-2, measured in what is drawn. The letters are large so that the middle of a stroke has the colour itself.
void ToolBarTest::unusableToolsAreReadable() {
    QFETCH(const bool, dark);
    QFETCH(const bool, all);
    const auto back = qScopeGuard([] { useTheme(Theme::Light); });
    const AppFont font;
    useTheme(dark ? Theme::Light : Theme::Dark); // the colours also have to follow a change of the theme
    App app;
    app.settings.setShowsPictures(false); // the colour of the names alone; cards with pictures: picture_toolbar_test (#38)
    auto &tools = app.window.tools();
    tools.build(u"sketch"_s, [] {}, [] {});
    tools.build(u"edges"_s, [] {}, [] {}); // works, but with nothing selected it asks for an edge
    if (all) {
        app.showAll();
        QStringList others; // only the common tools open, so that Fillet and Hole are on the row
        for (const auto &[name, ids] : tools.groups())
            if (!ids.isEmpty() && !ids.contains(u"hole"_s))
                others << name;
        app.settings.setShrunkGroups(others);
    }
    font.set(24);
    app.window.resize(6000, 1000); // room for the common tools with the wider letters of Linux too (#243)
    useTheme(dark ? Theme::Dark : Theme::Light);
    QApplication::processEvents();
    const auto palette = QApplication::palette();
    const auto point = [](QWidget *button, bool at) { // as Qt does when the pointer comes and goes
        button->setAttribute(Qt::WA_UnderMouse, at);
        button->update();
    };
    int unusable = 0, usable = 0;
    for (const auto &id : tools.tools({})) {
        const auto *action = tools.action(id);
        auto *button = app.button(action);
        if (!button)
            continue;
        point(button, false);
        const auto plain = app.picture(button);
        const auto colour = letters(plain);
        const double stands = contrast(colour, plain.pixelColor(0, 0));
        point(button, true);
        const auto pointed = app.picture(button);
        point(button, false);
        const bool works = action->isEnabled() && !(all && !tools.needs(id).isEmpty());
        const auto what = u"%1: %2 on %3, %4:1"_s.arg(id, colour.name(), plain.pixelColor(0, 0).name()).arg(stands);
        if (works) {
            ++usable;
            QCOMPARE(colour, palette.color(QPalette::Active, QPalette::ButtonText));
            QVERIFY2(pointed != plain, qPrintable(what));
            continue;
        }
        ++unusable;
        QCOMPARE(plain.pixelColor(0, 0), palette.color(QPalette::Window));
        QVERIFY2(stands >= 4.5, qPrintable(what));
        QCOMPARE(colour, palette.color(QPalette::Active, QPalette::PlaceholderText));
        QVERIFY2(pointed == plain, qPrintable(what));
        QVERIFY2(button->toolTip().endsWith(u" comes in a later version") || button->toolTip().startsWith(u"Select "),
                 qPrintable(button->toolTip()));
    }
    QVERIFY(usable > 0);
    QVERIFY(unusable >= 2); // with all tools: Hole and Fillet, which ask for a face or an edge first
}

// The same names under "More".
void ToolBarTest::unusableToolsAreReadableUnderMore() {
    App app;
    app.window.resize(960, 600);
    app.showAll();
    for (const auto theme : {Theme::Dark, Theme::Light}) {
        useTheme(theme);
        QApplication::processEvents();
        const auto *menu = app.find<QToolButton>(u"moreTools"_s)->menu();
        auto menus = menu->findChildren<QMenu *>();
        QVERIFY(!menus.isEmpty());
        menus << const_cast<QMenu *>(menu);
        for (const auto *part : std::as_const(menus))
            for (const auto role : {QPalette::Text, QPalette::ButtonText, QPalette::WindowText})
                QCOMPARE(part->palette().color(QPalette::Disabled, role), themePalette(theme).color(QPalette::PlaceholderText));
    }
}

QTEST_MAIN(ToolBarTest)
#include "tool_bar_test.moc"
