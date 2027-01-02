// Guided mode: the steps of each tool (R-TYPE-013), hints that fade with success (R-TYPE-014), and the picture of an eccentric spacer and
// the topic on belt tension (R-APP-023); SCR-HELP-01 S2, S3, S5, SCR-HELP-02.
#include "edges_mode.h"
#include "edges_panel.h"
#include "guided_help.h"
#include "help_topic.h"
#include "hole_mode.h"
#include "hole_panel.h"
#include "library_drag.h"
#include "library_rail.h"
#include "motion_hints.h"
#include "motion_picture.h"
#include "pattern_mode.h"
#include "pattern_panel.h"
#include "split_mode.h"
#include "split_panel.h"
#include "tool_guide.h"
#include "tool_register.h"
#include "tool_steps.h"
#include "value_field.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"
#include "workspace_mode.h"

#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDragEnterEvent>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QTemporaryDir>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

class GuidedModeTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void everyToolHasSteps();
    void stepsTickInAnyOrder();
    void hintsFadeWithSuccess();
    void longToolsKeepOneLine();
    void anEccentricSpacerTurns();
    void aBeltHasATwangTest();
};

VIEWPORT_INIT_TEST_CASE(GuidedModeTest)

namespace {

// The tools that one thing is done in: there is nothing to tick before it is done.
const QHash<QString, QString> ONE_STEP{
    {u"turning"_s, u"one click on a blank"_s},
    {u"board"_s, u"everything is filled in"_s},
    {u"place_part"_s, u"one click for each part"_s},
    {u"place_from_case"_s, u"one list of pairs"_s},
    {u"route"_s, u"each click is a track"_s},
    {u"wiring"_s, u"each drag is a wire"_s},
    {u"pin_map"_s, u"one table"_s},
    {u"exploded_view"_s, u"one slider"_s},
    {u"design_check"_s, u"a list to read"_s},
    {u"gear_pair"_s, u"one question"_s},
    {u"parameters"_s, u"one table"_s},
    {u"job_setup"_s, u"one question"_s},
    {u"cut_list"_s, u"a list to read"_s},
    {u"print_plans"_s, u"one question"_s},
};

// A window of a member who has never used a tool.
struct Member : Opened {
    QTemporaryDir profile;

    explicit Member(const QByteArray &sizes = R"("width":40,"depth":20,"distance":10)", QSize size = {1280, 800}) : Opened(sizes, size) {
        settings.setProfileFolder(profile.path());
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        [this] { QVERIFY(project.waitForRebuild()); }();
        look(StandardView::isometric, {20, 10, 5}, 90, false);
        settleLayout();
    }
    QString hint() const { return window.findChild<QLabel *>(u"hint"_s)->text(); }
    void select(const char *body, Kind kind = Kind::body, std::uint32_t number = 0) {
        window.selection().set({Item{.body = body, .kind = kind, .number = number}});
        settleLayout();
    }
    void start(const QString &tool) {
        window.tools().start(tool);
        settleLayout();
    }
    QWidget &card() const { return *window.findChild<QWidget *>(u"stepCard"_s); }
    // The line of the card, when it shows.
    QString line() const {
        const auto *button = card().findChild<QAbstractButton *>(u"SCR-HELP-02.E2"_s);
        return card().isVisibleTo(&window) && button->isVisibleTo(&card()) ? button->text() : QString();
    }
    // The marks of the steps in the list, such as "✓ 2 3", with a star at the current one; empty while the list does not show.
    QString marks() const {
        const auto *list = card().findChild<QWidget *>(u"SCR-HELP-02.E1"_s);
        if (!card().isVisibleTo(&window) || !list->isVisibleTo(&card()))
            return {};
        QStringList all;
        for (int i = 1; const auto *mark = list->findChild<QLabel *>(u"stepMark%1"_s.arg(i)); ++i)
            if (mark->isVisibleTo(list))
                all << mark->text() + (list->findChild<QLabel *>(u"stepText%1"_s.arg(i))->font().bold() ? u"*"_s : QString());
        return all.join(u' ');
    }
    template <typename Widget> Widget &control(const char *row) const {
        for (auto *found : window.findChildren<QWidget *>(QLatin1StringView(row)))
            if (found->isVisibleTo(&window))
                if (auto *control = found->findChild<Widget *>())
                    return *control;
        qFatal("no control in %s", row);
    }
    // Chooses in a list as the member does.
    void choose(QComboBox &list, const QString &data) const {
        list.setCurrentIndex(list.findData(data));
        Q_EMIT list.activated(list.currentIndex());
        settleLayout();
        QTest::qWait(1);
    }
    void type(ValueField &field, const QString &text) const {
        field.line()->setFocus();
        field.line()->selectAll();
        QTest::keyClicks(field.line(), text);
        QTest::qWait(1);
        settleLayout();
    }
    bool press(const QString &button) {
        auto *found = window.findChild<QPushButton *>(button);
        if (!found || !ghostsAnswered(window) || !found->isEnabled())
            return false;
        found->click();
        const bool done = project.waitForRebuild();
        settleLayout();
        return done;
    }
};

// Blocks what would reach the network from this program: nothing in it may ask for anything (R-APP-023 C4).
int requestsMade(const QObject &window) { return int(window.findChildren<QNetworkAccessManager *>().size()); }

} // namespace

// R-TYPE-013 TC-1: every tool of the register that needs more than one input has steps, in words that fit, of which none is done at the
// start; a tool that is added later and has none is found here.
void GuidedModeTest::everyToolHasSteps() {
    Member on;
    auto &tools = on.window.tools();
    auto &tracker = *on.window.findChild<StepTracker *>();
    const auto &modes = on.window.frame().modes();
    const auto known = toolsWithGuide();
    QStringList wrong, seen;
    for (const auto &group : tools.groups())
        for (const auto &id : group.tools) {
            if (!tools.isBuilt(id))
                continue;
            seen << id;
            const auto guide = guideOf(id);
            if (!known.contains(id)) {
                wrong << id + u": no entry in tool_guide.cpp"_s;
                continue;
            }
            if (ONE_STEP.contains(id) != guide.steps.isEmpty())
                wrong << id + u": has steps and is a tool of one step, or neither"_s;
            if (guide.steps.isEmpty() ? guide.brief.isEmpty() : guide.steps.size() < 2 || guide.end.isEmpty())
                wrong << id + u": needs two steps, or a short hint"_s;
            on.window.selection().clear();
            tools.start(id);
            settleLayout();
            if (tools.active() != id && !guide.steps.isEmpty()) {
                wrong << id + u": did not start"_s;
                continue;
            }
            for (const auto &text : {guide.brief, guide.end})
                if (text.size() > 60)
                    wrong << id + u": too long: "_s + text;
            for (const auto &step : guide.steps) {
                if (step.text.isEmpty() || step.text.size() > 60 || step.text.endsWith(u'.'))
                    wrong << id + u": not a short step: "_s + step.text;
                if (step.pick.isEmpty() && step.rows.isEmpty())
                    wrong << id + u": nothing says when this is done: "_s + step.text;
                const auto answers = [&](const WorkspaceMode *mode) { return mode->hasPicked(step.pick).has_value(); };
                if (!step.pick.isEmpty() && step.rows.isEmpty() && std::ranges::none_of(modes.all(), answers))
                    wrong << id + u": no mode knows the pick "_s + step.pick;
                for (const auto &row : step.rows)
                    if (!on.window.findChild<QWidget *>(row))
                        wrong << id + u": no row "_s + row;
            }
            for (const auto &step : tracker.steps())
                if (step.isDone)
                    wrong << id + u": done before it began: "_s + step.text;
            tools.endActive();
            settleLayout();
        }
    for (const auto &id : known)
        if (!seen.contains(id))
            wrong << id + u": has an entry and is no tool"_s;
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(u'\n')));
    QVERIFY(seen.size() > 30);
}

// R-TYPE-013 TC-2: the pins are chosen first, then the plane, then the plane is taken away; nothing is blocked, and with guided mode off
// the card goes and the reason of the clearance stays.
void GuidedModeTest::stepsTickInAnyOrder() {
    Member on;
    QVERIFY(on.settings.isGuided());
    on.select("extrude-1");
    on.start(u"split"_s);
    QCOMPARE(on.marks(), u"✓ 2* 3"_s);
    auto &plane = on.control<QComboBox>("SCR-MODEL-10.E2");
    auto &join = on.control<QComboBox>("SCR-MODEL-10.E3");
    const auto usable = [&] {
        auto &panel = on.window.findChild<SplitMode *>()->panel();
        return plane.isEnabled() && join.isEnabled() && panel.offsetField().isEnabled() && on.control<QWidget>("SCR-MODEL-10.E4").isEnabled();
    };
    QVERIFY(usable());

    on.choose(join, u"pins"_s);
    QCOMPARE(on.marks(), u"✓ 2* ✓"_s);
    QVERIFY(usable());
    on.choose(plane, u"front"_s);
    QCOMPARE(on.marks(), u"✓ ✓ ✓"_s);
    QCOMPARE(on.card().findChild<QAbstractButton *>(u"SCR-HELP-02.E2"_s)->text(), u"All steps done · Press Enter to finish"_s);
    QVERIFY(usable());
    on.choose(plane, u"face"_s); // no plane until a face is clicked
    QCOMPARE(on.marks(), u"✓ 2* ✓"_s);
    QVERIFY(usable());

    auto *why = on.window.findChild<QLabel *>(u"splitClearanceWhy"_s);
    QVERIFY(why && why->isVisibleTo(&on.window) && !why->text().isEmpty());
    const auto reason = why->text();
    on.settings.setGuided(false);
    settleLayout();
    QVERIFY(!on.card().isVisibleTo(&on.window));
    QVERIFY(why->isVisibleTo(&on.window));
    QCOMPARE(why->text(), reason);
    on.settings.setGuided(true);
}

// R-TYPE-014 TC-1: full for three uses, short for three more, then none; a use undone at once does not count; "Reset hints" starts again.
void GuidedModeTest::hintsFadeWithSuccess() {
    Member on(R"("width":60,"depth":60,"distance":30)");
    for (int i = 2; i <= 9; ++i)
        QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":60,"depth":60,"distance":30})"));
    settleLayout();
    int body = 0;
    // Starts Fillet with an edge of the next block; the hint at the start.
    const auto begin = [&] {
        on.select(("extrude-" + std::to_string(++body)).c_str(), Kind::edge, 1);
        on.start(u"edges"_s);
        return on.hint();
    };
    QStringList hints;
    for (int use = 1; use <= 7; ++use) {
        hints << begin();
        if (use == 7)
            break;
        QVERIFY2(on.press(u"edgesOk"_s), qPrintable(QString::number(use)));
        if (use == 2) { // undone at once, and done again
            QCOMPARE(on.settings.learnedUses(u"edges"_s), 2);
            on.project.undo();
            QVERIFY(on.project.waitForRebuild());
            settleLayout();
            QCOMPARE(on.settings.learnedUses(u"edges"_s), 1);
            --body;
            QCOMPARE(begin(), hints.last());
            QVERIFY(on.press(u"edgesOk"_s));
        }
        QCOMPARE(on.settings.learnedUses(u"edges"_s), use);
    }
    const auto full = hints[0], brief = hints[3];
    QVERIFY2(full.endsWith(u" · F"_s), qPrintable(full));
    QCOMPARE(hints, (QStringList{full, full, full, brief, brief, brief, QString()}));
    QVERIFY2(!brief.isEmpty() && brief.size() <= 60 && !brief.contains(u" · "_s) && brief != full, qPrintable(brief));
    on.window.tools().endActive();

    on.window.selection().clear();
    QTest::qWait(1); // a tool that follows at once keeps the picks of the last one
    on.start(u"edges"_s); // a tool that cannot go on without a pick still says so
    QCOMPARE(on.hint(), u"Click the edges to round"_s);
    on.window.tools().endActive();
    on.start(u"extrude"_s); // another tool has its full hint
    QVERIFY2(on.hint().endsWith(u" · E"_s), qPrintable(on.hint()));
    on.window.tools().endActive();

    auto *reset = on.window.findChild<QAction *>(u"helpResetHints"_s);
    QVERIFY(reset && reset->isEnabled());
    reset->trigger();
    QCOMPARE(on.settings.learnedUses(u"edges"_s), 0);
    QCOMPARE(begin(), full);
}

// R-TYPE-014 TC-2: after six uses the tool of six steps has one line and the one of three has no card; what is wrong and why a value is
// recommended show in full.
void GuidedModeTest::longToolsKeepOneLine() {
    Member on(R"("width":40,"depth":20,"distance":10)", {1600, 1000}); // a narrow window opens the properties once something is picked
    for (const auto &tool : {u"hole_wizard"_s, u"split"_s})
        on.settings.addLearnedUse(tool, 6);
    on.window.selection().clear();
    on.start(u"hole_wizard"_s);
    QVERIFY2(on.line().startsWith(u"Step 1 of 6 · "_s), qPrintable(on.line()));
    QVERIFY(on.marks().isEmpty());
    const auto isWrong = [&](ValueField &field) {
        on.type(field, u"12 apples"_s);
        QTest::keyClick(field.line(), Qt::Key_Return);
        const auto *below = field.findChild<QLabel *>(u"valueProblem"_s);
        return !field.problem().isEmpty() && below && below->isVisibleTo(&on.window) && below->text() == field.problem();
    };
    auto &hole = on.window.findChild<HoleMode *>()->panel();
    on.choose(on.control<QComboBox>("SCR-MACH-03.E4"), u"depth"_s);
    QVERIFY(isWrong(hole.depthField()));
    // A click on the line opens the list, and a second one closes it (SCR-HELP-02.I1).
    auto *line = on.card().findChild<QAbstractButton *>(u"SCR-HELP-02.E2"_s);
    line->click();
    settleLayout();
    QVERIFY2(on.marks().startsWith(u"1*"_s), qPrintable(on.marks()));
    line->click();
    settleLayout();
    QVERIFY(on.marks().isEmpty());
    on.window.tools().endActive();

    on.select("extrude-1");
    on.start(u"split"_s);
    QVERIFY(!on.card().isVisibleTo(&on.window));
    QVERIFY(isWrong(on.window.findChild<SplitMode *>()->panel().offsetField()));
    const auto *why = on.window.findChild<QLabel *>(u"splitClearanceWhy"_s);
    QVERIFY(why->isVisibleTo(&on.window) && !why->text().isEmpty());
}

// R-APP-023 TC-1: a V-wheel kit dropped on a rail shows how its spacer is turned, in a picture that moves, or in two that do not where
// less motion is wanted; nothing is fetched.
void GuidedModeTest::anEccentricSpacerTurns() {
    for (const bool wantsNoMotion : {false, true}) {
        Member on("");
        on.view.setWantsNoMotion([wantsNoMotion] { return wantsNoMotion; });
        auto &rail = *on.window.findChild<LibraryRail *>();
        rail.readLibrary();
        QVERIFY(QTest::qWaitFor([&] { return !rail.isReading(); }, 30000));
        const auto insert = [&](const LibraryInsertion &part) {
            const std::unique_ptr<QMimeData> data(LibraryDrag::dragData(part));
            const QPointF at(on.view.rect().center());
            const auto send = [&]<typename Event>(Event &&event) { QApplication::sendEvent(&on.view, &event); };
            send(QDragEnterEvent(at, Qt::CopyAction, data.get(), Qt::LeftButton, {}));
            send(QDragMoveEvent(at, Qt::CopyAction, data.get(), Qt::LeftButton, {}));
            send(QDropEvent(at, Qt::CopyAction, data.get(), Qt::LeftButton, {}));
            [&] { QVERIFY(ghostsAnswered(on.window)); }();
            on.view.setFocus();
            QTest::keyClick(&on.view, Qt::Key_Return);
            [&] { QVERIFY(on.project.waitForRebuild()); }();
            settleLayout();
        };
        insert({.part = u"v-slot-2040"_s, .size = u"2040"_s, .mode = u"part"_s, .settings = {}});
        auto *picture = on.window.findChild<MotionPicture *>();
        QVERIFY(picture && !picture->isVisible());
        on.look(StandardView::isometric, {0, 0, 250}, 300, false);
        insert({.part = QLatin1StringView(MotionHints::KIT), .size = u"Solid V-wheel, 6 mm spacer"_s, .mode = u"reference"_s, .settings = {}});
        QVERIFY2(on.hint().contains(u"eccentric spacer"_s), qPrintable(on.hint()));
        QVERIFY(picture->isVisible());
        QCOMPARE(picture->isStill(), wantsNoMotion);
        const auto first = picture->grab().toImage();
        QTest::qWait(700);
        QCOMPARE(picture->grab().toImage() == first, wantsNoMotion);
        if (wantsNoMotion) // two different pictures beside each other
            QVERIFY(first.copy(0, 0, first.width() / 2, first.height()) != first.copy(first.width() - first.width() / 2, 0, first.width() / 2, first.height()));
        QCOMPARE(requestsMade(on.window), 0);
        on.settings.setGuided(false);
        settleLayout();
        QVERIFY(!picture->isVisible());
        on.settings.setGuided(true);
    }
}

// R-APP-023 TC-2: the slot of an idler end brings the note on belt tension, and its link the topic, without the network.
void GuidedModeTest::aBeltHasATwangTest() {
    Member on;
    QVERIFY(runCommand(on.project, "add_extrude", R"({"part":"part-1","width":42,"depth":42,"distance":5})"));
    const QByteArray face = R"({"feature":"extrude-2","path":"extrude-2/region(line-1,line-2,line-3,line-4)/end"})";
    QVERIFY(runCommand(on.project, "add_hole",
                       R"({"part":"part-1","face":)" + face + R"(,"kind":"simple","size":"custom","diameter":22,"through":true,)" +
                           R"("positions":[{"x":21,"y":21}]})"));
    QVERIFY(runCommand(on.project, "add_hole",
                       R"({"part":"part-1","face":)" + face + R"(,"kind":"simple","size":"custom","diameter":3.4,"through":true,)" +
                           R"("positions":[{"x":5.5,"y":5.5},{"x":36.5,"y":5.5},{"x":5.5,"y":36.5},{"x":36.5,"y":36.5}]})"));
    QVERIFY(runCommand(on.project, "add_mirror", R"({"part":"part-1","body":"extrude-2","plane":{"plane":"right","offset":100}})"));
    settleLayout();
    on.select("mirror-1");
    on.window.findChild<PatternMode *>()->idlerItem().trigger();
    settleLayout();
    QVERIFY(on.press(u"patternOk"_s));
    QVERIFY2(on.hint().contains(u"Belt tension"_s), qPrintable(on.hint())); // just made
    on.select("extrude-1");
    QVERIFY(!on.hint().contains(u"Belt tension"_s));
    on.select("idler_end-1");
    QVERIFY2(on.hint().contains(u"Belt tension"_s), qPrintable(on.hint())); // its step in the timeline
    int ofSlot = 0, others = 0;
    const auto faces = on.window.viewport().scene().find("mirror-1")->faces.size();
    for (std::uint32_t face = 1; face <= faces; ++face) {
        on.select("mirror-1", Kind::face, face);
        ++(on.hint().contains(u"Belt tension"_s) ? ofSlot : others);
    }
    QVERIFY2(ofSlot == 6 && others >= 4, qPrintable(u"%1 and %2"_s.arg(ofSlot).arg(others))); // the slot and the two faces it goes through, not the rim
    on.select("idler_end-1");
    auto *answers = on.window.findChild<QWidget *>(u"hintChoices"_s);
    QPushButton *link = nullptr;
    for (auto *button : answers->findChildren<QPushButton *>())
        if (button->text() == u"Twang test"_s)
            link = button;
    QVERIFY(link && link->isVisible());
    link->click();
    auto *topic = on.window.findChild<QDialog *>(u"helpTopic"_s);
    QVERIFY(topic);
    QTRY_VERIFY(topic->isVisible());
    QCOMPARE(topic->windowTitle(), u"Twang test"_s);
    QVERIFY(!topic->isModal());
    QCOMPARE(requestsMade(on.window), 0);
}

QTEST_MAIN(GuidedModeTest)
#include "guided_mode_test.moc"
