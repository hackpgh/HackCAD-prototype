// What the hint bar, the properties panel and the bars say in each state of the window, and which of them wins when several
// things are going on at once (the tool, the selection, a sketch, a view mode, the guided setting). Written for #172, on the
// code as it was before the modes described themselves; it must read the same after.
#include "mark_toggle.h"
#include "model.h"
#include "rule_list.h"
#include "sketch_bar.h"
#include "sketch_mode.h"
#include "tool_bar.h"
#include "viewport_fixture.h"
#include "workspace_frame.h"

#include <QAction>
#include <QLabel>

using namespace Qt::StringLiterals;

namespace {

// What the hint bar says with nothing selected and no tool on (SCR-SHELL-06.I16).
#ifdef Q_OS_MACOS
const QString HINT = u"Click to select · Drag turns the view · Option + drag moves it · Shift + drag for a box"_s;
#else
const QString HINT = u"Click to select · Drag turns the view · Alt + drag moves it · Shift + drag for a box"_s;
#endif

struct Texts : Opened {
    Texts() {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        window.tools().build(u"extrude"_s, [] {}, [] {});
    }
    SketchMode &mode() { return window.frame().sketchMode(); }
    template <typename Part> bool shown() const {
        const auto *widget = window.findChild<Part *>();
        return widget && widget->isVisibleTo(&window);
    }
    // Everything the three places say, in one line: hint | name | properties | bars, marks and rules.
    QString state() const {
        const auto text = [this](const char *name) { return window.findChild<QLabel *>(QLatin1StringView(name))->text(); };
        const auto *what = window.findChild<QLabel *>(u"propertiesOf"_s);
        const auto *toolBar = window.findChild<ToolBar *>();
        const auto *sketchBar = window.findChild<SketchBar *>();
        return u"%1|%2%3|%4|tools %5, sketch %6, marks %7, rules %8"_s
            .arg(text("hint"), what->isVisibleTo(&window) ? u"+"_s : u"-"_s, what->text(), text("propertiesText"))
            .arg(toolBar->isVisibleTo(&window)).arg(sketchBar->isVisibleTo(&window))
            .arg(shown<MarkToggle>()).arg(shown<RuleList>());
    }
    void guided(bool on) { settings.setGuided(on); }
    // what the frame said, in the order it was asked, as the code before #172 said it
    QStringList want;
    int asked = 0;
    QString next() { return want.value(asked++); }
};

} // namespace

class FrameTextsTest : public QObject {
    Q_OBJECT
private slots:
    void idleAndSelected();
    void aToolBeatsTheSelection();
    void aSketchBeatsTheTool();
    void aViewModeBeatsAll();
    void pickingAPlaceIsSaid();
    void escapeIsEnabledWhenSomethingHasIt();
};

// SCR-SHELL-02.E9, E10
void FrameTextsTest::idleAndSelected() {
    Texts on;
    on.want = {
        HINT + u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s,
        u"Shift-click selects more \u00B7 Esc selects nothing|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s,
        u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s,
        u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s};
    for (const bool guided : {true, false}) {
        on.guided(guided);
        QCOMPARE(on.state(), on.next());
        on.window.selection().set({faceOf(on.project, "extrude-1", 1600)});
        QCOMPARE(on.state(), on.next());
        on.window.selection().clear();
    }
}

void FrameTextsTest::aToolBeatsTheSelection() {
    Texts on;
    on.want = {
        u"Extrude is on \u00B7 Esc ends it \u00B7 E|-Extrude|No settings to change here yet|tools 1, sketch 0, marks 0, rules 0"_s,
        u"|-Extrude|No settings to change here yet|tools 1, sketch 0, marks 0, rules 0"_s};
    on.window.selection().set({{.body = "extrude-1", .kind = render::Kind::body, .number = 0}}); // Extrude is offered for a body too (#424)
    for (const bool guided : {true, false}) {
        on.guided(guided);
        on.window.tools().action(u"extrude"_s)->trigger();
        QCOMPARE(on.state(), on.next());
        on.window.tools().endActive();
    }
}

void FrameTextsTest::aSketchBeatsTheTool() {
    Texts on;
    on.want = {
        u"Press L and click where a line starts, or pick another tool|-Sketch 1|On the Top plane|tools 0, sketch 1, marks 1, rules 0"_s,
        u"Press L and click where a line starts, or pick another tool|-Sketch 1|On the Top plane|tools 0, sketch 1, marks 1, rules 0"_s,
        u"Click where the line starts, or drag from the end of a line for an arc|-Sketch 1|On the Top plane|tools 0, sketch 1, marks 1, rules 0"_s,
        HINT + u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s,
        u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s,
        u"|-Extrude|No settings to change here yet|tools 1, sketch 0, marks 0, rules 0"_s,
        u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s,
        u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s};
    runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
    for (const bool guided : {true, false}) {
        on.guided(guided);
        on.mode().open(u"sketch-1"_s);
        QCOMPARE(on.state(), on.next());
        on.window.tools().action(u"extrude"_s)->trigger(); // the name is the tool's, the hint and the settings are the sketch's
        QCOMPARE(on.state(), on.next());
        on.window.tools().endActive();
        on.mode().useTool(u"line"_s);
        QCOMPARE(on.state(), on.next());
        on.mode().finish();
        QCOMPARE(on.state(), on.next());
    }
}

void FrameTextsTest::aViewModeBeatsAll() {
    Texts on;
    on.want = {
        u"Drag to pan \u00B7 Esc to stop|-Sketch 1|On the Top plane|tools 0, sketch 1, marks 1, rules 0"_s,
        u"Drag to orbit \u00B7 Esc to stop|-Sketch 1|On the Top plane|tools 0, sketch 1, marks 1, rules 0"_s,
        u"Drag to pan \u00B7 Esc to stop|-Sketch 1|On the Top plane|tools 0, sketch 1, marks 1, rules 0"_s,
        u"Drag to orbit \u00B7 Esc to stop|-Sketch 1|On the Top plane|tools 0, sketch 1, marks 1, rules 0"_s};
    runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
    on.mode().open(u"sketch-1"_s);
    for (const bool guided : {true, false})
        for (const auto mode : {ViewMode::Pan, ViewMode::Orbit}) {
            on.guided(guided);
            on.view.modes().set(mode);
            QCOMPARE(on.state(), on.next());
            on.view.modes().set(ViewMode::Select);
        }
}

void FrameTextsTest::pickingAPlaceIsSaid() {
    Texts on;
    on.want = {
        u"Click a flat face or a plane to sketch on \u00B7 Esc ends it \u00B7 S|-Sketch|No settings to change here yet|tools 1, sketch 0, marks 0, rules 0"_s,
        HINT + u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s,
        u"Click a flat face or a plane to sketch on \u00B7 Esc ends it \u00B7 S|-Sketch|No settings to change here yet|tools 1, sketch 0, marks 0, rules 0"_s,
        u"|-|Select something to see its settings|tools 1, sketch 0, marks 0, rules 0"_s};
    for (const bool guided : {true, false}) {
        on.guided(guided);
        on.window.tools().start(u"sketch"_s); // nothing is selected: the next click says where
        QVERIFY(on.mode().isPicking());
        QCOMPARE(on.state(), on.next());
        on.window.tools().endActive();
        QVERIFY(!on.mode().isPicking());
        QCOMPARE(on.state(), on.next());
    }
}

void FrameTextsTest::escapeIsEnabledWhenSomethingHasIt() {
    Texts on;
    const auto *escape = [&] {
        for (const auto *key : on.window.frame().keys())
            if (key->objectName() == u"endTool"_s)
                return key;
        return static_cast<const QAction *>(nullptr);
    }();
    QVERIFY(escape);
    QVERIFY(!escape->isEnabled());
    on.window.tools().action(u"extrude"_s)->trigger();
    QVERIFY(escape->isEnabled());
    on.window.tools().endActive();
    QVERIFY(!escape->isEnabled());
    on.view.modes().set(ViewMode::Pan);
    QVERIFY(escape->isEnabled());
    on.view.modes().set(ViewMode::Select);
    runCommand(on.project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
    on.mode().open(u"sketch-1"_s);
    QVERIFY(escape->isEnabled());
    on.mode().finish();
    QVERIFY(!escape->isEnabled());
    on.window.tools().start(u"sketch"_s);
    QVERIFY(escape->isEnabled());
}

QTEST_MAIN(FrameTextsTest)
#include "frame_texts_test.moc"
