// The order of Tab through the regions (R-APP-025.C2: toolbar, tree, viewport, properties, timeline), with a sketch open and with
// none, with the parameters panel open, and after a rule or a group of tools is added. What a mode puts into the window takes the
// place of its region, wherever it was built (#172).
#include "mark_toggle.h"
#include "model.h"
#include "model_tree.h"
#include "timeline.h"
#include "parameters_panel.h"
#include "rule_list.h"
#include "sketch_bar.h"
#include "sketch_mode.h"
#include "tool_bar.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "workspace_frame.h"

#include <QAction>
#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

struct Order : Opened {
    Order() : Opened(R"("width":40,"depth":20,"distance":10)", {1700, 1000}) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[10,10]}],
            "constraints":[{"id":"constraint-1","type":"lock","refs":[{"entity":"point-1"}],"locked":[10,10]}]})");
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[10,10]},
            {"id":"point-2","kind":"point","position":[20,10]}],
            "constraints":[{"id":"constraint-1","type":"lock","refs":[{"entity":"point-1"}],"locked":[10,10]},
            {"id":"constraint-2","type":"lock","refs":[{"entity":"point-2"}],"locked":[20,10]}]})");
    }
    SketchMode &mode() { return window.frame().sketchMode(); }

    static bool in(const QWidget *widget, const QObject *ancestor) {
        for (const QObject *at = widget; at; at = at->parent())
            if (at == ancestor)
                return true;
        return false;
    }
    template <typename Part> QString region(const QWidget *widget, const QString &name) const {
        for (const auto *part : window.findChildren<Part *>())
            if (in(widget, part))
                return name;
        return {};
    }
    QString regionOf(const QWidget *widget) const {
        for (const auto &found : {region<RuleList>(widget, u"rules"_s), region<MarkToggle>(widget, u"marks"_s),
                                  region<ParametersPanel>(widget, u"parameters"_s), region<LostFaceBanner>(widget, u"banner"_s),
                                  region<SketchBar>(widget, u"sketchbar"_s), region<ToolBar>(widget, u"toolbar"_s),
                                  region<ModelTree>(widget, u"tree"_s), region<Timeline>(widget, u"timeline"_s),
                                  region<Viewport>(widget, u"view"_s)})
            if (!found.isEmpty())
                return found;
        if (const auto *properties = window.findChild<QWidget *>(u"SCR-SHELL-02.E9"_s); properties && in(widget, properties))
            return u"properties"_s;
        return u"other"_s;
    }
    // The regions that Tab goes through, from the toolbar's first stop round to the same one, each once where a run begins.
    QString walk() const {
        QStringList runs;
        const auto *first = window.focusWidget() ? window.focusWidget() : static_cast<QWidget *>(const_cast<StartWindow *>(&window));
        const auto *at = first;
        do {
            if (at->isVisible() && at->isEnabled() && (at->focusPolicy() & Qt::TabFocus) && in(at, &window)) {
                const auto name = regionOf(at);
                if (name != u"other"_s && (runs.isEmpty() || runs.last() != name))
                    runs << name;
            }
            at = at->nextInFocusChain();
        } while (at != first);
        if (runs.size() > 1 && runs.first() == runs.last()) // the focus is in the middle of a region, so the walk began and ended in it
            runs.removeLast();
        // the chain is a ring: begin it at the first stop of the toolbar or of the bar that takes its place
        for (qsizetype i = 0; i < runs.size(); ++i)
            if (runs[i] == u"toolbar"_s || runs[i] == u"sketchbar"_s) {
                std::rotate(runs.begin(), runs.begin() + i, runs.end());
                break;
            }
        return runs.join(u' ');
    }
};

} // namespace

class FocusOrderTest : public QObject {
    Q_OBJECT
private slots:
    void withNoSketch();
    void withASketchOpen();
    void withTheParametersPanelOpen();
    void aRuleAddedStaysInItsRegion();
    void theSameAfterTheSketchIsClosed();
    void groupsAddedToTheToolbarStayInIt();
};

void FocusOrderTest::withNoSketch() {
    Order on;
    QCOMPARE(on.walk(), u"toolbar tree view properties timeline"_s);
}

void FocusOrderTest::withASketchOpen() {
    Order on;
    on.mode().open(u"sketch-1"_s);
    QCOMPARE(on.walk(), u"sketchbar tree view marks properties rules timeline"_s);
}

void FocusOrderTest::withTheParametersPanelOpen() {
    Order on;
    on.window.tools().action(u"parameters"_s)->trigger();
    QCOMPARE(on.walk(), u"toolbar tree view properties parameters timeline"_s);
}

void FocusOrderTest::aRuleAddedStaysInItsRegion() {
    Order on;
    on.mode().open(u"sketch-1"_s);
    const auto one = on.walk();
    on.mode().finish();
    on.mode().open(u"sketch-2"_s); // two rules instead of one
    QCOMPARE(on.walk(), one);
}

void FocusOrderTest::theSameAfterTheSketchIsClosed() {
    Order on;
    const auto before = on.walk();
    on.mode().open(u"sketch-1"_s);
    on.mode().finish();
    QCOMPARE(on.walk(), before);
}

void FocusOrderTest::groupsAddedToTheToolbarStayInIt() {
    Order on;
    const auto before = on.walk();
    on.settings.setShowsAllTools(true); // a header and buttons for every craft
    QCOMPARE(on.walk(), before);
    on.settings.setShrunkGroups({u"Motion"_s, u"Print"_s});
    QCOMPARE(on.walk(), before);
    on.mode().open(u"sketch-1"_s);
    on.settings.setShowsAllTools(false);
    QCOMPARE(on.walk(), u"sketchbar tree view marks properties rules timeline"_s);
}

QTEST_MAIN(FocusOrderTest)
#include "focus_order_test.moc"
