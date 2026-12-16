// How the window asks its modes (A-UI-1): who wins when several have something to say, what a mode adds to the menus, the Esc
// that is its own, and what is left of a mode when it is deleted, or of the list when the window is (#172). The modes here are
// fakes that the window does not know by name, which is what a mode of a later issue is.
#include "viewport_fixture.h"
#include "workspace_frame.h"
#include "workspace_mode.h"

#include <QAction>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>

#include <memory>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

// QObject first, as the interface asks of a mode that is one.
class FakeMode : public QObject, public WorkspaceMode {
public:
    explicit FakeMode(WorkspaceModes &list, QObject *parent = nullptr) : QObject(parent) {
        m_item.setObjectName(u"fakeItem"_s);
        m_item.setText(u"Fake item"_s);
        join(list);
    }
    void say(std::optional<QString> hint, std::optional<QString> name = {}, std::optional<QString> properties = {}) {
        m_hint = std::move(hint);
        m_name = std::move(name);
        m_properties = std::move(properties);
        announce();
    }
    void wantEscape(bool wanted) {
        m_escape = wanted;
        announce();
    }
    int escapes = 0;
    QAction &item() { return m_item; }

    std::optional<QString> hint() const override { return m_hint; }
    std::optional<QString> name() const override { return m_name; }
    std::optional<QString> properties() const override { return m_properties; }
    bool wantsEscape() const override { return m_escape; }
    void escape() override {
        ++escapes;
        wantEscape(false);
    }
    QList<ModeMenuItem> menuItems() const override { return {{u"editMenu"_s, const_cast<QAction *>(&m_item)}}; }

private:
    std::optional<QString> m_hint, m_name, m_properties;
    bool m_escape = false;
    QAction m_item;
};

struct Modes : Opened {
    QString text(const char *name) const { return window.findChild<QLabel *>(QLatin1StringView(name))->text(); }
    bool inEditMenu() {
        const auto *menu = window.menuBar()->findChild<QMenu *>(u"editMenu"_s);
        return menu && menu->actions().contains(&fake().item());
    }
    FakeMode &fake() { return *window.frame().modes().find<FakeMode>(); }
    FakeMode &add() { return *new FakeMode(window.frame().modes(), &window); }
    QAction *escapeKey() {
        for (auto *key : window.frame().keys())
            if (key->objectName() == u"endTool"_s)
                return key;
        return nullptr;
    }
};

} // namespace

class WorkspaceModesTest : public QObject {
    Q_OBJECT
private slots:
    void aModeSpeaksForTheHintTheNameAndTheSettings();
    void theFirstModeToJoinWins();
    void aModeTakesItselfOffWhenDeleted();
    void aModeAddsItsItemsToTheMenusAndTakesThemBack();
    void aModeHasItsOwnEscape();
    void aListDeletedFirstLeavesTheModesStanding();
    void aWindowDeletedFirstLeavesTheModeStanding();
};

void WorkspaceModesTest::aModeSpeaksForTheHintTheNameAndTheSettings() {
    Modes on;
    const auto before = on.text("hint");
    auto &mode = on.add();
    mode.say(u"Say it"_s, u"Fake"_s, u"Its settings"_s);
    QCOMPARE(on.text("hint"), u"Say it"_s);
    QCOMPARE(on.window.findChild<QLabel *>(u"propertiesOf"_s)->text(), u"Fake"_s);
    QCOMPARE(on.text("propertiesText"), u"Its settings"_s);
    mode.say({});
    QCOMPARE(on.text("hint"), before);
    QVERIFY(on.window.findChild<QLabel *>(u"propertiesOf"_s)->text() != u"Fake"_s);
}

void WorkspaceModesTest::theFirstModeToJoinWins() {
    Modes on;
    auto &first = on.add();
    auto &second = on.add();
    second.say(u"Second"_s);
    QCOMPARE(on.text("hint"), u"Second"_s);
    first.say(u"First"_s);
    QCOMPARE(on.text("hint"), u"First"_s);
    on.view.modes().set(ViewMode::Pan); // a view mode beats every mode
    QVERIFY(on.text("hint") != u"First"_s);
    on.view.modes().set(ViewMode::Select);
    QCOMPARE(on.text("hint"), u"First"_s);
}

void WorkspaceModesTest::aModeTakesItselfOffWhenDeleted() {
    Modes on;
    const auto before = on.text("hint");
    const auto count = on.window.frame().modes().all().size();
    auto &mode = on.add();
    mode.say(u"Say it"_s);
    QCOMPARE(on.window.frame().modes().all().size(), count + 1);
    delete &mode;
    QCOMPARE(on.window.frame().modes().all().size(), count);
    QCOMPARE(on.text("hint"), before);
}

void WorkspaceModesTest::aModeAddsItsItemsToTheMenusAndTakesThemBack() {
    Modes on;
    auto &mode = on.add();
    QVERIFY(on.inEditMenu());
    auto *menu = on.window.menuBar()->findChild<QMenu *>(u"editMenu"_s);
    QVERIFY(menu->isEnabled());
    auto *item = &mode.item();
    delete &mode;
    QVERIFY(!menu->actions().contains(item));
}

void WorkspaceModesTest::aModeHasItsOwnEscape() {
    Modes on;
    auto *escape = on.escapeKey();
    QVERIFY(escape);
    QVERIFY(!escape->isEnabled());
    auto &mode = on.add();
    mode.wantEscape(true);
    QVERIFY(escape->isEnabled());
    escape->trigger();
    QCOMPARE(mode.escapes, 1);
    QVERIFY(!escape->isEnabled());
}

void WorkspaceModesTest::aListDeletedFirstLeavesTheModesStanding() {
    auto list = std::make_unique<WorkspaceModes>();
    int changes = 0;
    list->onChange([&] { ++changes; });
    FakeMode mode(*list);
    QCOMPARE(list->all().size(), size_t(1));
    QVERIFY(changes > 0);
    list.reset();
    mode.say(u"Nobody listens"_s); // announces to no list
    QVERIFY(mode.hint().has_value());
}

void WorkspaceModesTest::aWindowDeletedFirstLeavesTheModeStanding() {
    std::unique_ptr<FakeMode> mode;
    {
        Modes on;
        mode = std::make_unique<FakeMode>(on.window.frame().modes()); // not the window's child
        mode->say(u"Still here"_s);
    }
    mode->say(u"Still here, alone"_s);
    mode.reset();
}

QTEST_MAIN(WorkspaceModesTest)
#include "workspace_modes_test.moc"
