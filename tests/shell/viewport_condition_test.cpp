// The Condition row and the greyed step in the window: R-PRM-013 TC-1 to TC-3 through SCR-PARAM-04 E1, E3, E4, S1, S2, I1 and A1.
#include "viewport_fixture.h"

#include "condition_row.h"
#include "model_tree.h"
#include "pattern_mode.h"
#include "pattern_panel.h"
#include "rebuild_state.h"
#include "selection.h"
#include "timeline.h"
#include "tool_register.h"
#include "value_field.h"

#include <QAction>
#include <QBoxLayout>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTreeWidget>

#include <memory>

using namespace Qt::StringLiterals;

class ViewportConditionTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void onEveryPanel();
    void onlyWhenOnThePattern();
    void editWhileOff();
};

VIEWPORT_INIT_TEST_CASE(ViewportConditionTest)

namespace {

// The block, a magnet of 6 x 6 x 2 beside it, repeated 4 times, and the yes/no parameters magnets and lid.
struct Bin : Opened {
    Bin() {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        QVERIFY(runCommand(project, "add_parameter", R"({"name":"magnets","formula":"yes"})"));
        QVERIFY(runCommand(project, "add_parameter", R"({"name":"lid","formula":"yes"})"));
        QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":6,"depth":6,"distance":2})"));
        QVERIFY(runCommand(project, "add_pattern", R"({"part":"part-1","body":"extrude-2","items":"body","kind":"linear",)"
                                                   R"("direction1":[0,1,0],"count1":4,"spacing1":10})"));
        QVERIFY(project.waitForRebuild());
        QApplication::processEvents();
    }
    Timeline &timeline() { return *window.findChild<Timeline *>(); }
    /** The Condition row that is on the screen; null when none or more than one is. */
    ConditionRow *shownRow() {
        ConditionRow *shown = nullptr;
        for (auto *row : window.findChildren<ConditionRow *>())
            if (row->isVisible()) {
                if (shown)
                    return nullptr;
                shown = row;
            }
        return shown;
    }
    /** The choices of a list, without its separator. */
    static QStringList choices(const QComboBox &list) {
        QStringList texts;
        for (int i = 0; i < list.count(); ++i)
            if (!list.itemText(i).isEmpty())
                texts << list.itemText(i);
        return texts;
    }
    /** Picks a choice as a click in the list does. */
    static void pick(QComboBox &list, const QString &text) {
        const int at = list.findText(text);
        QVERIFY2(at >= 0, qPrintable(text));
        list.setCurrentIndex(at);
        emit list.activated(at);
        QApplication::processEvents();
    }
    /** The state of a step in the view `rebuild`: built, suppressed, not_built or failed. */
    QString state(const QString &step) {
        const auto view = QJsonDocument::fromJson(project.query(u"rebuild"_s).value_or(QByteArray())).object();
        for (const auto &body : view["bodies"_L1].toArray())
            for (const auto &one : body.toObject()["steps"_L1].toArray())
                if (one.toObject()["id"_L1].toString() == step)
                    return one.toObject()["state"_L1].toString();
        return {};
    }
    QString parameter(const QString &name) {
        const auto view = QJsonDocument::fromJson(project.query(u"parameters"_s).value_or(QByteArray())).object();
        for (const auto &one : view["parameters"_L1].toArray())
            if (one.toObject()["name"_L1].toString() == name)
                return one.toObject()["id"_L1].toString();
        return {};
    }
    bool settled() {
        const bool built = project.waitForRebuild();
        QApplication::processEvents();
        return built;
    }
};

} // namespace

// TC-1: each panel that adds or opens a step ends with Condition on Always, before OK and Cancel, with both yes/no parameters (C1, S1).
void ViewportConditionTest::onEveryPanel() {
    Bin on;
    const QStringList tools{u"extrude"_s, u"edges"_s,   u"chamfer"_s, u"hole"_s,  u"pattern"_s, u"mirror"_s, u"combine"_s, u"shell"_s,
                            u"draft"_s,   u"split"_s,   u"fits"_s,    u"print_features"_s, u"revolve"_s, u"sweep"_s, u"loft"_s, u"edge_profile"_s, u"cut_from_stock"_s, u"joinery"_s,
                            u"text"_s, u"inlay"_s, u"carved_relief"_s, u"metal_bar"_s, u"mounting_plate"_s, u"reference_board"_s, u"enclosure"_s, u"cutout"_s};
    const auto rows = on.window.findChildren<ConditionRow *>();
    QCOMPARE(rows.size(), 25); // one per panel: some panels serve several tools
    const QStringList all{u"Always"_s, u"magnets = yes"_s, u"magnets = no"_s, u"lid = yes"_s, u"lid = no"_s, u"New yes/no parameter…"_s};
    for (auto *row : rows) { // every panel, also those that open only on a selection
        auto *layout = qobject_cast<QBoxLayout *>(row->parentWidget()->layout());
        QVERIFY(layout);
        QCOMPARE(layout->indexOf(row), layout->count() - 2); // the last row; OK and Cancel come after it
        QVERIFY(layout->itemAt(layout->count() - 1)->widget()->findChild<QPushButton *>());
        row->showCondition({}, {});
        QCOMPARE(row->list().currentText(), u"Always"_s);
        QCOMPARE(Bin::choices(row->list()), all);
        QVERIFY(row->findChild<QLabel *>(u"conditionOff"_s)->isHidden());
    }
    int opened = 0;
    for (const auto &tool : tools) { // a tool that opens its panel on the block shows the row on Always
        on.window.selection().set({render::Item{.body = "extrude-1", .kind = render::Kind::body, .number = 0}});
        QApplication::processEvents();
        on.window.tools().start(tool);
        QApplication::processEvents();
        if (auto *row = on.shownRow()) {
            ++opened;
            QCOMPARE(row->list().currentText(), u"Always"_s);
            QCOMPARE(Bin::choices(row->list()), all);
        }
        on.window.tools().endActive();
        QApplication::processEvents();
    }
    QVERIFY(opened > 0);
}

// TC-2: Only when on the pattern opens its panel at the row (E4); magnets = no takes the copies away at once and magnets = yes brings
// them back (C3, I1); after OK and magnets set to no the step is grey in its place, says why when hovered and is announced so (C4, C5, A1).
void ViewportConditionTest::onlyWhenOnThePattern() {
    Bin on;
    std::unique_ptr<QMenu> menu(on.timeline().menu(u"pattern-1"_s));
    auto *when = menu->findChild<QAction *>(u"onlyWhen"_s);
    QVERIFY2(when->isEnabled(), qPrintable(when->toolTip()));
    when->trigger();
    QTRY_VERIFY(on.shownRow());
    auto &list = on.shownRow()->list();
    QTRY_VERIFY(list.hasFocus());
    QCOMPARE(list.currentText(), u"Always"_s);
    QCOMPARE(on.state(u"pattern-1"_s), u"built"_s);
    Bin::pick(list, u"magnets = no"_s);
    QVERIFY(on.settled());
    QCOMPARE(on.state(u"pattern-1"_s), u"suppressed"_s); // the holes are gone from the model
    QVERIFY(on.shownRow()->findChild<QLabel *>(u"conditionOff"_s)->isVisible());
    Bin::pick(list, u"magnets = yes"_s);
    QVERIFY(on.settled());
    QCOMPARE(on.state(u"pattern-1"_s), u"built"_s); // and back
    QVERIFY(!on.shownRow()->findChild<QLabel *>(u"conditionOff"_s)->isVisible());
    on.window.findChild<QPushButton *>(u"patternOk"_s)->click();
    QVERIFY(on.settled());
    QVERIFY(!on.shownRow());
    QVERIFY(runCommand(on.project, "edit_parameter", R"({"parameter":")" + on.parameter(u"magnets"_s).toUtf8() + R"(","formula":"no"})"));
    QVERIFY(on.settled());
    QCOMPARE(on.state(u"pattern-1"_s), u"suppressed"_s);
    auto *button = dynamic_cast<StepButton *>(on.timeline().button(u"pattern-1"_s));
    QVERIFY(button);
    QVERIFY(button->mark());
    QCOMPARE(button->mark()->kind, StepMark::Kind::Off);
    QCOMPARE(button->mark()->text, u"Off: only when magnets = yes"_s);
    QVERIFY(button->toolTip().endsWith(u"\nOff: only when magnets = yes"_s));
    QVERIFY(!button->font().strikeOut());
    QVERIFY(button->accessibleName().endsWith(u", off, only when magnets is yes"_s));
    QVERIFY(button->isVisible()); // in its place, between Extrude 2 and the bar
    auto *tree = on.window.findChild<ModelTree *>()->findChild<QTreeWidget *>(u"parts"_s);
    const auto rows = tree->findItems(u"Pattern 1"_s, Qt::MatchExactly | Qt::MatchRecursive);
    QCOMPARE(rows.size(), 1);
    QCOMPARE(rows.first()->toolTip(0), u"Off: only when magnets = yes"_s);
    QVERIFY(rows.first()->data(0, Qt::ForegroundRole).isValid()); // grey
    QVERIFY(!rows.first()->font(0).strikeOut());
}

// TC-3: a step that is off opens, takes a new spacing and says "Off at the moment" (C6, S2); one suppressed by hand says Suppressed (C7).
void ViewportConditionTest::editWhileOff() {
    Bin on;
    QVERIFY(runCommand(on.project, "set_condition",
                       R"({"feature":"pattern-1","parameter":")" + on.parameter(u"magnets"_s).toUtf8() + R"(","value":true})"));
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":4,"depth":4,"distance":4})"));
    QVERIFY(runCommand(on.project, "suppress_steps", R"({"features":["extrude-3"],"suppressed":true})"));
    QVERIFY(runCommand(on.project, "edit_parameter", R"({"parameter":")" + on.parameter(u"magnets"_s).toUtf8() + R"(","formula":"no"})"));
    QVERIFY(on.settled());
    on.timeline().edit(u"pattern-1"_s);
    QTRY_VERIFY(on.shownRow());
    auto *row = on.shownRow();
    QCOMPARE(row->list().currentText(), u"magnets = yes"_s);
    QVERIFY(row->findChild<QLabel *>(u"conditionOff"_s)->isVisible());
    QCOMPARE(row->findChild<QLabel *>(u"conditionOff"_s)->text(), u"Off at the moment"_s);
    auto &spacing = *on.window.findChild<PatternMode *>()->panel().spacing(1).line(); // the fields stay editable while off
    QVERIFY(spacing.isEnabled());
    spacing.setFocus();
    spacing.selectAll();
    QTest::keyClicks(&spacing, u"12"_s);
    QApplication::processEvents();
    on.window.findChild<QPushButton *>(u"patternOk"_s)->click();
    QVERIFY(on.settled());
    QVERIFY(!on.shownRow());
    const auto settings = QJsonDocument::fromJson(on.project.query(u"step_settings"_s, R"({"feature":"pattern-1"})").value_or(QByteArray()))
                              .object()["settings"_L1]
                              .toObject();
    QCOMPARE(settings["spacing1"_L1].toDouble(), 12.0); // kept while off
    QCOMPARE(on.state(u"pattern-1"_s), u"suppressed"_s);
    auto *hand = dynamic_cast<StepButton *>(on.timeline().button(u"extrude-3"_s));
    QVERIFY(hand && hand->mark());
    QCOMPARE(hand->mark()->kind, StepMark::Kind::Suppressed);
    QVERIFY(hand->mark()->text.startsWith(u"Suppressed"_s));
    auto *off = dynamic_cast<StepButton *>(on.timeline().button(u"pattern-1"_s));
    QVERIFY(off->mark()->text.startsWith(u"Off: only when"_s));
}

QTEST_MAIN(ViewportConditionTest)
#include "viewport_condition_test.moc"
