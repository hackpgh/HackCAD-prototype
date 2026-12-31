// The groups of the toolbar with "Show all tools" on, SCR-SHELL-05.E7: R-TYPE-015 TC-1 and TC-2.
#include "command_search.h"
#include "model.h"
#include "start_window.h"
#include "theme.h"
#include "tool_bar.h"
#include "tool_button.h"
#include "workspace_frame.h"

#include <QAccessible>
#include <QAction>
#include <QJsonArray>
#include <QLabel>
#include <QMenu>
#include <QtTest>

#include <algorithm>

namespace {

using Qt::StringLiterals::operator""_s;

// The app with a project that has Motion and Electronics, and "Show all tools" on.
struct App {
    Project project;
    Settings settings;
    StartWindow window{project, settings};
    ToolRegister &all = window.tools();

    App() {
        window.files().create({u"print3d"_s, u"cam-slider"_s, {}, {u"motion"_s, u"electronics"_s}});
        window.resize(1280, 900);
        window.show();
        settings.setShowsAllTools(true);
        settings.setShowsPictures(false); // the groups in a row of names; cards: picture_toolbar_test (#38)
        QApplication::processEvents();
    }
    ToolStrip *strip() const { return window.findChild<ToolStrip *>(u"SCR-SHELL-05.E2"_s); }
    QToolButton *more() const { return window.findChild<QToolButton *>(u"moreTools"_s); }
    GroupHeader *header(const QString &group) const {
        for (auto *header : strip()->findChildren<GroupHeader *>())
            if (header->group() == group)
                return header;
        qFatal("There is no group %s", qPrintable(group));
    }
    void click(const QString &group, Qt::KeyboardModifiers with = {}) const { QTest::mouseClick(header(group), Qt::LeftButton, with); }
    QStringList groups() const {
        QStringList names;
        for (const auto &[name, tools] : all.groups())
            if (!tools.isEmpty())
                names << name;
        return names;
    }
    // The names of a group's tools.
    QStringList tools(const QString &group) const {
        QStringList names;
        for (const auto &[name, tools] : all.groups())
            for (const auto &tool : tools)
                if (name == group)
                    names << all.action(tool)->iconText();
        return names;
    }
    // Whether a header says that its group is shrunk, with the number; the name may be shorter, but has to be recognizable.
    bool saysShrunk(const QString &group) const {
        const auto text = header(group)->text(), end = u" · %1"_s.arg(tools(group).size());
        if (!text.startsWith(u"▸ ") || !text.endsWith(end))
            return false;
        const auto name = text.mid(2, text.size() - 2 - end.size());
        return name == group || (name.endsWith(u'…') && name.size() > 4 && group.startsWith(name.chopped(1)));
    }
    QStringList shrunk() const {
        QStringList names;
        for (const auto &group : groups())
            if (header(group)->isShrunk())
                names << group;
        return names;
    }
    // Everything that shows beside each other, as "▾ Motion", "Joint", "▸ CNC toolpaths · 4".
    QStringList row() const {
        QList<QToolButton *> buttons;
        for (auto *button : strip()->findChildren<QToolButton *>())
            if (button->isVisible() && button != more())
                buttons << button;
        std::sort(buttons.begin(), buttons.end(), [](const auto *a, const auto *b) { return a->x() < b->x(); });
        QStringList names;
        for (const auto *button : buttons)
            names << (button->defaultAction() ? button->defaultAction()->iconText() : button->text());
        return names;
    }
    // The tools under "More", with the menu of their group.
    QList<std::pair<QString, QStringList>> menus() const {
        QList<std::pair<QString, QStringList>> found;
        for (const auto *entry : more()->menu()->actions()) {
            QStringList names;
            if (entry->menu())
                for (const auto *tool : entry->menu()->actions())
                    names << tool->iconText();
            found << std::pair{entry->text(), names};
        }
        return found;
    }
    // What is wrong with the row: every tool has to be in one place, and everything in it whole, apart and inside.
    QString fault() const {
        QStringList open; // the tools of open groups, as they should be in the row and then under "More"
        const auto inRow = row();
        const auto active = all.action(all.active());
        for (const auto &group : groups()) {
            const bool isShrunk = header(group)->isShrunk();
            for (const auto &tool : tools(group)) {
                const bool shows = inRow.contains(tool), isActive = active && active->iconText() == tool;
                bool listed = false;
                for (const auto &[title, names] : menus())
                    listed |= title == group && names.contains(tool);
                if (shows && listed)
                    return tool + u" is in two places"_s;
                if (isActive ? !shows : isShrunk ? shows || listed : !shows && !listed)
                    return tool + u" is in the wrong place"_s;
                if (!isShrunk && !isActive)
                    open << (shows ? u"row"_s : u"more"_s);
            }
        }
        if (!std::is_sorted(open.rbegin(), open.rend()))
            return u"a tool under More comes before one in the row"_s;
        if (more()->isVisible() == menus().isEmpty())
            return u"More is there for nothing, or missing"_s;
        QList<QRect> taken;
        int headers = 0;
        for (const auto *button : strip()->findChildren<QToolButton *>()) {
            const auto *header = qobject_cast<const GroupHeader *>(button);
            if (!button->isVisible()) {
                if (header)
                    return header->group() + u" has no header"_s;
                continue;
            }
            headers += header ? 1 : 0;
            const auto what = button->text() + u' ';
            if (!strip()->rect().contains(button->geometry()))
                return what + u"is not inside"_s;
            if (button->width() < button->sizeHint().width() || button->height() < button->sizeHint().height())
                return what + u"is cut off"_s;
            if (header && !button->text().contains(header->group()) && !button->text().contains(u'…'))
                return what + u"is cut off without an ellipsis"_s;
            if (button->width() < 24 || button->height() < 24)
                return what + u"is too small to hit"_s;
            for (const auto &other : std::as_const(taken))
                if (other.intersects(button->geometry()))
                    return what + u"covers another one"_s;
            taken << button->geometry();
        }
        return headers == groups().size() ? QString() : u"a header is missing"_s;
    }
};

// The contrast between the letters of a button and what is behind them does not matter here, only their colour.
bool hasColour(const QImage &picture, const QColor &colour) {
    for (int y = 0; y < picture.height(); ++y)
        for (int x = 0; x < picture.width(); ++x)
            if (picture.pixelColor(x, y) == colour)
                return true;
    return false;
}

} // namespace

class ToolGroupsTest : public QObject {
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
    void clicksShrinkAndOpen();
    void onlyOneGroup();
    void keysShrinkAndOpen();
    void theActiveToolStays();
    void headersAreAnnounced();
    void openToolsComeFirst();
    void everyWidthAndFont();
    void headersAreText();
    void keptForTheMember();
    void otherNamesInTheProfile();
    void aClickOpensTheGroup();
};

// TC-1
void ToolGroupsTest::clicksShrinkAndOpen() {
    App app;
    QVERIFY(app.groups().size() > 4);
    for (const auto &group : app.groups())
        QCOMPARE(app.header(group)->text(), u"▾ "_s + group);
    QCOMPARE(app.row().first(), u"▾ All crafts"_s);
    QCOMPARE(app.fault(), QString());

    for (const auto &group : {u"Woodworking"_s, u"Motion"_s, u"All crafts"_s}) {
        app.click(group);
        QVERIFY2(app.saysShrunk(group), qPrintable(app.header(group)->text()));
        QCOMPARE(app.fault(), QString());
    }
    QCOMPARE(app.shrunk(), QStringList({u"All crafts"_s, u"Woodworking"_s, u"Motion"_s}));
    for (const auto &[title, tools] : app.menus()) {
        QVERIFY(!app.shrunk().contains(title));
        QVERIFY(!tools.isEmpty());
    }
    app.click(u"Motion"_s);
    QCOMPARE(app.header(u"Motion"_s)->text(), u"▾ Motion"_s);
}

// TC-1
void ToolGroupsTest::onlyOneGroup() {
    App app;
    app.window.resize(1580, 900); // Electronics alone, with its seven tools, needs about 1450 px of the row on the Mac, more on Linux; the toggle of the pictures is then its small picture (#38)
    QApplication::processEvents();
    app.click(u"Motion"_s);
    app.click(u"Electronics"_s, Qt::AltModifier);
    auto others = app.groups();
    others.removeAll(u"Electronics"_s);
    QCOMPARE(app.shrunk(), others);
    QCOMPARE(app.fault(), QString());
    QVERIFY(!app.more()->isVisible());
    const auto row = app.row();
    for (const auto &tool : app.tools(u"Electronics"_s))
        QVERIFY2(row.contains(tool), qPrintable(tool + u" is not in "_s + row.join(u", ")));
    for (const auto &group : std::as_const(others))
        QVERIFY2(app.saysShrunk(group), qPrintable(app.header(group)->text()));
    app.click(u"Electronics"_s, Qt::AltModifier);
    QCOMPARE(app.shrunk(), QStringList());
    // On a shrunk group it opens that one, also when another one was the only one.
    app.click(u"Electronics"_s, Qt::AltModifier);
    app.click(u"Motion"_s, Qt::AltModifier);
    QVERIFY(!app.shrunk().contains(u"Motion"_s));
    QCOMPARE(app.shrunk().size(), app.groups().size() - 1);
    // A press that is let go elsewhere does nothing, and the next click is a plain one.
    auto *header = app.header(u"Motion"_s);
    QTest::mousePress(header, Qt::LeftButton, Qt::AltModifier);
    QTest::mouseRelease(header, Qt::LeftButton, Qt::AltModifier, QPoint(-40, 5));
    QCOMPARE(app.shrunk().size(), app.groups().size() - 1);
    app.click(u"Motion"_s);
    QCOMPARE(app.shrunk(), app.groups());
    QCOMPARE(app.fault(), QString());
}

// TC-1
void ToolGroupsTest::keysShrinkAndOpen() {
    App app;
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    QPointer<GroupHeader> header = app.header(u"Motion"_s);
    header->setFocus(Qt::TabFocusReason);
    for (const auto key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter}) {
        for (const bool shrunk : {true, false}) {
            QTest::keyClick(header, key);
            QVERIFY(header);
            QCOMPARE(header->isShrunk(), shrunk);
            QVERIFY(header->hasFocus());
        }
    }
    QTest::keyClick(header, Qt::Key_Return, Qt::AltModifier);
    QCOMPARE(app.shrunk().size(), app.groups().size() - 1);
    QVERIFY(!header->isShrunk());
    QTest::keyClick(header, Qt::Key_Return, Qt::AltModifier);
    QCOMPARE(app.shrunk(), QStringList());

    // F6 begins at the first header, and Tab goes on from left to right.
    app.window.viewport().setFocus();
    QTest::keyClick(&app.window, Qt::Key_F6, Qt::ShiftModifier);
    QTest::keyClick(&app.window, Qt::Key_F6, Qt::ShiftModifier);
    QCOMPARE(QApplication::focusWidget(), app.header(app.groups().first()));
    app.click(u"Motion"_s, Qt::AltModifier);
    int x = -1, stops = 0;
    for (auto *at = static_cast<QWidget *>(app.header(app.groups().first())); app.strip()->isAncestorOf(at); at = at->nextInFocusChain()) {
        if (!at->isVisible() || !at->isEnabled())
            continue;
        QVERIFY(at->x() > x);
        x = at->x();
        ++stops;
    }
    QVERIFY(stops >= app.groups().size());
}

// TC-1
void ToolGroupsTest::theActiveToolStays() {
    App app;
    auto &tools = app.window.tools();
    tools.build(u"joints"_s, [] {}, [] {});
    const auto name = tools.action(u"joints"_s)->iconText();
    auto *search = app.window.findChild<CommandSearch *>();
    QVERIFY(search);
    emit search->toolWanted(u"joints"_s); // what its row in the command search does
    QCOMPARE(tools.active(), u"joints"_s);
    app.click(u"Motion"_s);
    QCOMPARE(tools.active(), u"joints"_s);
    const auto after = [&] { return app.row().value(app.row().indexOf(app.header(u"Motion"_s)->text()) + 1); };
    QCOMPARE(after(), name);
    QCOMPARE(app.fault(), QString());
    app.click(u"Electronics"_s, Qt::AltModifier);
    QCOMPARE(after(), name);
    for (int width = app.strip()->minimumSizeHint().width(); width < 1300; width += 37) {
        app.strip()->setFixedWidth(width);
        QApplication::processEvents();
        QVERIFY2(app.row().contains(name), qPrintable(QString::number(width)));
        QCOMPARE(app.fault(), QString());
    }
    tools.endActive();
    QVERIFY(!app.row().contains(name));
    QCOMPARE(app.fault(), QString());
}

// TC-1, C7
void ToolGroupsTest::headersAreAnnounced() {
    App app;
    auto *header = app.header(u"Motion"_s);
    const auto count = app.tools(u"Motion"_s).size();
    auto *spoken = QAccessible::queryAccessibleInterface(header);
    QVERIFY(spoken);
    QCOMPARE(spoken->role(), QAccessible::Button);
    QCOMPARE(spoken->text(QAccessible::Name), u"Motion tools, open, %1 tools"_s.arg(count));
    QVERIFY(spoken->state().expandable && spoken->state().expanded && !spoken->state().collapsed && spoken->state().focusable);
    QVERIFY(spoken->actionInterface());
    QVERIFY(spoken->actionInterface()->actionNames().contains(QAccessibleActionInterface::pressAction()));
    spoken->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(app.shrunk(), QStringList({u"Motion"_s}));
    QCOMPARE(spoken->text(QAccessible::Name), u"Motion tools, shrunk, %1 tools"_s.arg(count));
    QVERIFY(spoken->state().expandable && !spoken->state().expanded && spoken->state().collapsed);
    QVERIFY(header->toolTip().startsWith(u"Motion, "));
    for (const auto &group : app.groups())
        if (app.tools(group).size() == 1)
            QVERIFY(app.header(group)->accessibleName().endsWith(u", 1 tool"));
}

// The group a member works with gets the room: with the letters a Mac has, its tools show in full in a window of 1280 px,
// because the other names get shorter; when there is room they are whole.
void ToolGroupsTest::openToolsComeFirst() {
    const auto usual = QApplication::font();
    const auto back = qScopeGuard([&] { QApplication::setFont(usual); });
    App app;
    app.click(u"Electronics"_s, Qt::AltModifier);
    auto font = usual;
    font.setPixelSize(QFontInfo(usual).pixelSize() * 14 / 10);
    QApplication::setFont(font);
    app.strip()->setFixedWidth(app.strip()->sizeHint().width() - 20);
    QApplication::processEvents();
    const auto shortened = [&] {
        return std::ranges::count_if(app.groups(), [&](const QString &group) { return app.header(group)->text().contains(u'…'); });
    };
    QVERIFY(shortened() > 0);
    QVERIFY(!app.more()->isVisible());
    int least = app.strip()->width();
    for (; !app.more()->isVisible(); least -= 10) {
        QCOMPARE(app.fault(), QString());
        QCOMPARE(app.header(u"Electronics"_s)->text(), u"▾ Electronics"_s);
        for (const auto &group : app.shrunk())
            QVERIFY2(app.saysShrunk(group), qPrintable(app.header(group)->text()));
        app.strip()->setFixedWidth(least);
        QApplication::processEvents();
    }
    QVERIFY2(least < app.strip()->sizeHint().width() - 40, qPrintable(QString::number(least)));
    app.strip()->setFixedWidth(app.strip()->sizeHint().width());
    QApplication::processEvents();
    QCOMPARE(shortened(), 0);
}

// C4, C5 and V1 in every width, with usual and large text: all open, all shrunk, and one group open.
void ToolGroupsTest::everyWidthAndFont() {
    const auto usual = QApplication::font();
    const auto back = qScopeGuard([&] { QApplication::setFont(usual); });
    App app;
    for (const double points : {usual.pointSizeF(), 20.0, 32.0}) {
        auto font = usual;
        font.setPointSizeF(points);
        QApplication::setFont(font);
        QList<QStringList> cases{{}, app.groups()};
        for (const auto &open : app.groups()) {
            cases << app.groups();
            cases.last().removeAll(open);
        }
        for (const auto &shrunk : std::as_const(cases)) {
            app.settings.setShrunkGroups(shrunk);
            app.strip()->setMinimumWidth(0);
            app.strip()->setMaximumWidth(QWIDGETSIZE_MAX);
            QApplication::processEvents();
            const auto what = u"%1 pt, shrunk: %2"_s.arg(points).arg(shrunk.join(u", "));
            const int smallest = app.strip()->minimumSizeHint().width();
            if (points <= 20) // with larger text than that the window may need a larger screen
                QVERIFY2(app.window.minimumSizeHint().width() <= 1280,
                         qPrintable(u"%1: %2 px"_s.arg(what).arg(app.window.minimumSizeHint().width())));
            for (int width = smallest; width < app.strip()->sizeHint().width() + 60; width += width < smallest + 40 ? 1 : 41) {
                app.strip()->setFixedWidth(width);
                QApplication::processEvents();
                QVERIFY2(app.fault().isEmpty(), qPrintable(u"%1, %2 px: %3"_s.arg(what).arg(width).arg(app.fault())));
            }
            QVERIFY(!app.more()->isVisible()); // in the widest one
            for (const int width : {0, 30, smallest / 2, smallest - 1}) { // a window is never that small; nothing goes wrong
                app.strip()->setFixedWidth(width);
                QApplication::processEvents();
            }
        }
    }
}

// Headers can be pressed, so they do not have the grey of the tools that cannot be used (R-TYPE-016 C1).
void ToolGroupsTest::headersAreText() {
    App app;
    const auto back = qScopeGuard([] { useTheme(Theme::Light); });
    for (const auto theme : {Theme::Dark, Theme::Light}) {
        useTheme(theme);
        QApplication::processEvents();
        for (const bool shrunk : {false, true}) {
            app.settings.setShrunkGroups(shrunk ? app.groups() : QStringList());
            auto *header = app.header(u"All crafts"_s);
            QCOMPARE(header->font().pointSizeF(), QApplication::font().pointSizeF());
            QCOMPARE(header->foregroundRole(), QPalette::ButtonText);
            const auto picture = app.window.grab(QRect(header->mapTo(&app.window, QPoint()), header->size())).toImage();
            QVERIFY(hasColour(picture, QApplication::palette().color(QPalette::Active, QPalette::ButtonText)));
        }
    }
}

// TC-2
void ToolGroupsTest::keptForTheMember() {
    App app;
    const auto stored = [&] { return app.settings.profile().value(u"shrunkGroups"_s, QJsonArray()).toArray(); };
    app.settings.setShrunkGroups({u"Laser"_s}); // of another version, or a space
    QCOMPARE(app.shrunk(), QStringList());
    app.click(u"Woodworking"_s);
    QCOMPARE(stored(), QJsonArray({u"Laser"_s, u"Woodworking"_s}));
    app.click(u"Motion"_s);
    QCOMPARE(stored(), QJsonArray({u"Laser"_s, u"Woodworking"_s, u"Motion"_s}));
    const QStringList both{u"Woodworking"_s, u"Motion"_s};

    app.settings.setShowsAllTools(false);
    QVERIFY(app.strip()->findChildren<GroupHeader *>().isEmpty());
    app.settings.setShowsAllTools(true);
    QCOMPARE(app.shrunk(), both);
    QVERIFY(app.project.create(u"machining"_s));
    QCOMPARE(app.shrunk(), both);
    QCOMPARE(app.fault(), QString());
    StartWindow second(app.project, app.settings);
    int shrunk = 0;
    for (const auto *header : second.findChildren<GroupHeader *>())
        shrunk += header->isShrunk() ? 1 : 0;
    QCOMPARE(shrunk, 2);

    // The unknown name outlives every click.
    app.click(u"Electronics"_s, Qt::AltModifier);
    QVERIFY(stored().contains(u"Laser"_s));
    app.click(u"Electronics"_s, Qt::AltModifier);
    QCOMPARE(stored(), QJsonArray({u"Laser"_s}));
}

// TC-2: whatever is in the file, the toolbar is there.
void ToolGroupsTest::otherNamesInTheProfile() {
    QTemporaryDir folder;
    const auto file = folder.filePath(u"settings.ini"_s);
    {
        Settings settings(file);
        settings.setShrunkGroups({u"Laser"_s, u"Motion"_s});
    }
    Settings settings(file);
    QCOMPARE(settings.shrunkGroups(), QStringList({u"Laser"_s, u"Motion"_s}));
    auto &profile = const_cast<ProfileStore &>(settings.profile());
    QSignalSpy changed(&settings, &Settings::shrunkGroupsChanged);
    profile.set(u"shrunkGroups"_s, QJsonArray{7, u"Motion"_s, QJsonValue(), u"Motion"_s});
    QCOMPARE(changed.size(), 1);
    QCOMPARE(settings.shrunkGroups(), QStringList({u"Motion"_s}));
    profile.set(u"shrunkGroups"_s, u"all"_s);
    QCOMPARE(settings.shrunkGroups(), QStringList());
}

// #255, SCR-SHELL-05 I6 and S4: a click on a shrunk group shows its tools in the row, whatever else is open: the open groups before it
// that take its room shrink, the nearest first, so that All crafts goes last. Its count goes only when its tools show.
void ToolGroupsTest::aClickOpensTheGroup() {
    App app;
    for (const int width : {1280, 1600, 1920}) {
        app.window.resize(width, 900);
        for (const bool pictures : {false, true}) {
            app.settings.setShowsPictures(pictures);
            QApplication::processEvents();
            for (const auto &group : app.groups()) {
                if (group == app.groups().first())
                    continue;
                auto others = app.groups();
                others.removeFirst(); // All crafts is open, as in a new project
                app.settings.setShrunkGroups(others);
                QApplication::processEvents();
                const auto what = u"%1 px, pictures %2, %3: "_s.arg(width).arg(pictures).arg(group);
                app.click(group);
                QApplication::processEvents();
                QVERIFY2(!app.header(group)->isShrunk(), qPrintable(what + app.header(group)->text()));
                QCOMPARE(app.header(group)->text(), u"▾ "_s + group);
                const auto row = app.row();
                const auto tools = app.tools(group);
                QVERIFY2(row.contains(tools.first()), qPrintable(what + row.join(u", ")));
                bool under = false;
                for (const auto &[title, names] : app.menus())
                    under |= title == group;
                if (under) // only when it does not fit even alone before the others
                    for (const auto &before : app.groups().mid(0, app.groups().indexOf(group)))
                        QVERIFY2(app.header(before)->isShrunk(), qPrintable(what + before + u" takes its room"_s));
                QVERIFY2(app.fault().isEmpty(), qPrintable(what + app.fault()));
            }
        }
    }
    app.settings.setShowsPictures(false);
}

QTEST_MAIN(ToolGroupsTest)
#include "tool_groups_test.moc"
