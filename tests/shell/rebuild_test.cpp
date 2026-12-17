// The window while the core rebuilds, and after a step that could not be built: R-HIST-003 TC-4, R-TYPE-004 TC-3 and
// SCR-MODEL-01.S2 to S4. viewport_rebuild_test has what the view shows meanwhile. A gate holds the rebuild for as long as a test
// needs it, so nothing here depends on how fast the computer is.
#include "../core/eval_fixtures.h"

#include "left_behind.h"
#include "model_tree.h"
#include "timeline.h"
#include "rebuild_mode.h"
#include "rebuild_state.h"
#include "start_window.h"
#include "theme.h"
#include "tool_bar.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "workspace_frame.h"

#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <cmath>

namespace {

using Qt::StringLiterals::operator""_s;

// The app with two parts, of which each has a block: the second is 25 high by the parameter `lid`.
struct App {
    QTemporaryDir folder;
    Project project;
    Settings settings{};
    std::unique_ptr<StartWindow> window = std::make_unique<StartWindow>(project, settings);

    explicit App(double width) {
        project.create(u"print3d"_s);
        const auto size = "\"width\":" + QByteArray::number(width) + ",\"depth\":30,";
        bool made = runCommand(project, "create_part", R"({"name":"Box"})");
        made = made && runCommand(project, "add_extrude", "{\"part\":\"part-1\"," + size + "\"distance\":10}");
        made = made && runCommand(project, "create_part", R"({"name":"Lid"})");
        made = made && runCommand(project, "add_parameter", R"({"name":"lid","formula":"25 mm"})");
        made = made && runCommand(project, "add_extrude", "{\"part\":\"part-2\"," + size + "\"distance\":\"lid\"}");
        if (!made)
            qFatal("The project was not made: %s", qPrintable(project.problem()));
        window->resize(1280, 800);
        window->show();
        QApplication::processEvents();
    }
    template <typename Widget = QWidget> Widget *find(const QString &name) const { return window->findChild<Widget *>(name); }
    // Sends the change of the first block that a Hold waits for.
    bool change(double distance) {
        return sendCommand(project, "edit_extrude", "{\"feature\":\"extrude-1\",\"distance\":" + QByteArray::number(distance) + "}");
    }
    bool setLid(const QByteArray &formula) {
        return runCommand(project, "edit_parameter", "{\"parameter\":\"parameter-1\",\"formula\":\"" + formula + "\"}");
    }
    QTreeWidgetItem *row(int part, int step = -1) const {
        auto *item = find<QTreeWidget>(u"parts"_s)->topLevelItem(part);
        return step < 0 ? item : item->child(step);
    }
    // The button of a step, with its part brought to the timeline, which shows one part at a time.
    QToolButton *step(const char *id) const {
        const auto name = u"step-"_s + QLatin1StringView(id);
        auto *timeline = find<Timeline>(u"SCR-SHELL-02.E11"_s);
        for (int part = 1; part <= 3 && !find<QToolButton>(name); ++part)
            timeline->showPart(u"part-"_s + QString::number(part));
        return find<QToolButton>(name);
    }
};

// Holds every step that is computed until release(), which also happens at the end of the test.
class Hold {
public:
    ~Hold() { release(); }
    void release() { m_gate.open(); }
    bool came(double distance) { return m_gate.came(distance); }
    int computed() const { return m_computed; }

private:
    std::atomic<int> m_computed = 0;
    evals::Gate m_gate;
    evals::Probed m_probe{[this](const eval::Step &step) -> std::optional<kernel::Failure> {
        ++m_computed;
        m_gate.pass(step.values.at("distance"));
        return {};
    }};
};

QString path(const QTemporaryDir &folder) { return folder.filePath(u"while it runs.hackcad"_s); }

} // namespace

class RebuildTest : public QObject {
    Q_OBJECT
private slots:
    void readsHowTheStepsStand();
    void theBannerComesAndGoes();
    void stepsToCheck();
    void marksFollowTheTheme();
    void theLineComesAfterAWhile();
    void nothingWaits();
    void savesTheProjectAsItIsNow();
    void aNewerChangeWins();
    void anotherProjectOpens();
    void closesWhileItRuns_data();
    void closesWhileItRuns();
    void howLongTheWindowStandsStill();
};

// The states of the steps as the core gives them, with those that no step has yet.
void RebuildTest::readsHowTheStepsStand() {
    const auto state = readRebuildState(R"({"running":false,"bodies":[
        {"id":"b1","part":"part-1","upToDate":false,"shown":true,"failed":"Fillet 2","steps":[
            {"id":"s1","name":"Extrude 1","state":"built"},
            {"id":"s2","name":"Fillet 2","state":"failed","reason":"The radius does not fit.","advice":"Make it smaller."},
            {"id":"s3","name":"Shell 1","state":"not_built","waitsFor":"Fillet 2"},
            {"id":"s4","name":"Hole 1","state":"suppressed"}]},
        {"id":"b2","part":"part-1","upToDate":true,"shown":true,"steps":[{"id":"s5","name":"Hole 2","state":"check","reason":"Its face was matched by likeness."}]},
        {"id":"b3","part":"part-3","upToDate":false,"shown":true,"steps":[{"id":"s6","name":"Extrude 6","state":"failed","reason":"No.","advice":"Undo."}]}]})");
    QCOMPARE(state.failed, (QStringList{u"Fillet 2"_s, u"Extrude 6"_s}));
    QCOMPARE(state.reason, u"The radius does not fit."_s);
    QCOMPARE(state.advice, u"Make it smaller."_s);
    QVERIFY(state.showsLastGood);
    QCOMPARE(state.toCheck, 1);
    QStringList toFix; // first what failed
    for (const auto &step : state.toFix)
        toFix << step.name;
    QCOMPARE(toFix, (QStringList{u"Fillet 2"_s, u"Extrude 6"_s, u"Hole 2"_s}));
    QVERIFY(!state.marks.contains(u"s1"_s));
    QCOMPARE(state.marks[u"s2"_s], (StepMark{StepMark::Kind::Failed, u"Not built: The radius does not fit. Make it smaller."_s}));
    QCOMPARE(state.marks[u"s3"_s], (StepMark{StepMark::Kind::NotBuilt, u"Not built: waiting for Fillet 2"_s}));
    QCOMPARE(state.marks[u"s4"_s].kind, StepMark::Kind::Suppressed);
    QCOMPARE(state.marks[u"s5"_s], (StepMark{StepMark::Kind::Check, u"To check: Its face was matched by likeness."_s}));
    QCOMPARE(state.marks[u"part-1"_s], (StepMark{StepMark::Kind::Failed, u"Fillet 2 needs attention"_s})); // the worst of its steps
    QCOMPARE(readRebuildState({}), RebuildState());

    LastGoodBanner banner;
    banner.showState(state);
    QCOMPARE(banner.findChild<QLabel *>(u"lastGoodTitle"_s)->text(), u"Showing the last good model · Fillet 2 and 1 more need attention"_s);
    auto never = state;
    never.failed = {u"Extrude 1"_s};
    never.showsLastGood = false;
    banner.showState(never);
    QCOMPARE(banner.findChild<QLabel *>(u"lastGoodTitle"_s)->text(), u"Extrude 1 needs attention"_s);
}

// R-HIST-003 TC-4, with an extrude whose parameter makes it impossible, because there are no fillets yet.
void RebuildTest::theBannerComesAndGoes() {
    App app(40.11);
    const auto *banner = app.find(u"SCR-MODEL-01.E5"_s);
    QVERIFY(banner && !banner->isVisible());
    QVERIFY(app.project.mesh(u"extrude-2"_s));

    QVERIFY2(app.setLid("-5 mm"), qPrintable(app.project.problem()));
    QVERIFY(banner->isVisible());
    QCOMPARE(app.find<QLabel>(u"lastGoodTitle"_s)->text(), u"Showing the last good model · Extrude 2 needs attention"_s);
    const auto reason = app.find<QLabel>(u"lastGoodReason"_s)->text();
    QVERIFY2(reason.contains(u"distance"_s) && reason.contains(u"-5 mm from its formula. Change"_s), qPrintable(reason));
    QVERIFY(app.project.bodies().contains(u"extrude-2"_s)); // still drawn
    QVERIFY(app.project.mesh(u"extrude-2"_s));
    const auto *fix = app.find<QPushButton>(u"fixStep"_s);
    QVERIFY(fix->isEnabled() && !fix->toolTip().isEmpty());
    // The step and its part are marked, the other part is not.
    QCOMPARE(app.row(1)->toolTip(0), u"Extrude 2 needs attention"_s);
    QVERIFY(!app.row(1)->icon(0).isNull());
    QVERIFY(app.row(1, 0)->toolTip(0).startsWith(u"Not built: "_s));
    QVERIFY(app.row(0)->icon(0).isNull() && app.row(0)->toolTip(0).isEmpty());
    QVERIFY(app.step("extrude-2")->toolTip().contains(u"Not built: "_s));
    QVERIFY(app.step("extrude-2")->accessibleDescription().startsWith(u"Not built: "_s));
    QVERIFY(!app.step("extrude-2")->icon().isNull());
    QVERIFY(app.step("extrude-1")->icon().isNull());

    // The marks stay when the lists are made again for something else.
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Another"})"));
    QVERIFY(!app.row(1)->icon(0).isNull());
    QVERIFY(banner->isVisible());

    QVERIFY(app.setLid("26 mm"));
    QVERIFY(!banner->isVisible());
    QVERIFY(app.row(1)->icon(0).isNull() && app.row(1, 0)->toolTip(0).isEmpty());
    QCOMPARE(app.step("extrude-2")->toolTip(), u"Extrude 2 in Lid"_s);

    // Undo of the repair brings the failure back, and opening another project takes it away.
    app.project.undo();
    QVERIFY(app.project.waitForRebuild());
    QVERIFY(banner->isVisible());
    QVERIFY(app.project.create(u"print3d"_s));
    QVERIFY(!banner->isVisible());
}

// S4: no step is built with a doubt yet, so the tree and the line get one here.
void RebuildTest::stepsToCheck() {
    App app(40.12);
    const StepMarks marks{{u"part-1"_s, {StepMark::Kind::Check, u"Extrude 1 is to be checked"_s}},
                          {u"extrude-1"_s, {StepMark::Kind::Suppressed, u"Suppressed"_s}}};
    app.find<ModelTree>(u"SCR-SHELL-02.E5"_s)->showMarks(marks);
    QCOMPARE(app.row(0)->toolTip(0), u"Extrude 1 is to be checked"_s);
    QVERIFY(app.row(0, 0)->font(0).strikeOut());
    app.find<Timeline>(u"SCR-SHELL-02.E11"_s)->showMarks(marks);
    QVERIFY(app.step("extrude-1")->font().strikeOut());
    app.find<Timeline>(u"SCR-SHELL-02.E11"_s)->showMarks({});
    QVERIFY(!app.step("extrude-1")->font().strikeOut());
}

// Every mark is seen on the ground of a list in every theme, and none is only another colour of another one.
void RebuildTest::marksFollowTheTheme() {
    using Kind = StepMark::Kind;
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        useTheme(theme);
        const auto ground = QApplication::palette().color(QPalette::Base);
        QList<QByteArray> shapes;
        for (const auto kind : {Kind::Check, Kind::Failed, Kind::NotBuilt, Kind::Suppressed}) {
            const auto picture = markIcon(kind).pixmap(QSize(32, 32), 1.0).toImage();
            double best = 0;
            QByteArray shape;
            for (int y = 0; y < picture.height(); ++y)
                for (int x = 0; x < picture.width(); ++x) {
                    const auto colour = picture.pixelColor(x, y);
                    shape += colour.alpha() > 128 ? '#' : ' ';
                    if (colour.alpha() == 255)
                        best = std::max(best, contrast(colour, ground));
                }
            QVERIFY2(best >= 3, qPrintable(u"theme %1, mark %2: %3"_s.arg(int(theme)).arg(int(kind)).arg(best)));
            QVERIFY(!shapes.contains(shape));
            shapes << shape;
        }
    }
    useTheme(Theme::Light);
}

// S2. The time is the timer's own: the test lets it end and waits for nothing.
void RebuildTest::theLineComesAfterAWhile() {
    App app(40.13);
    auto *line = app.find(u"rebuildLine"_s);
    auto *delay = line->findChild<QTimer *>(u"rebuildDelay"_s);
    QCOMPARE(delay->interval(), 300);
    const auto view = app.window->viewport().geometry();
    Hold hold;
    QVERIFY(app.change(11.13));
    QVERIFY(hold.came(11.13));
    QVERIFY(app.project.rebuild().isRunning);
    QVERIFY(delay->isActive() && line->isHidden());
    delay->setInterval(0); // the same timer, now
    QTRY_VERIFY(line->isVisible());
    QCOMPARE(line->width(), line->parentWidget()->width());
    QCOMPARE(line->mapTo(app.window.get(), QPoint(0, line->height())).y(),
             app.window->viewport().parentWidget()->mapTo(app.window.get(), QPoint()).y());
    QVERIFY(line->testAttribute(Qt::WA_TransparentForMouseEvents));
    QCOMPARE(app.window->viewport().geometry(), view); // nothing moved
    QVERIFY(line->accessibleName().contains(u"0 of 2"_s)); // every body is a step
    // A newer change keeps it; it does not blink.
    QVERIFY(app.change(12.13));
    QVERIFY(line->isVisible());
    app.window->resize(1100, 760);
    QApplication::processEvents();
    QCOMPARE(line->width(), line->parentWidget()->width());
    hold.release();
    QVERIFY(app.project.waitForRebuild());
    QVERIFY(line->isHidden() && !delay->isActive());
    // A quick one never shows it.
    delay->setInterval(300);
    QVERIFY(runCommand(app.project, "edit_extrude", R"({"feature":"extrude-1","distance":13.13})"));
    QVERIFY(line->isHidden() && !delay->isActive());
}

// R-TYPE-004 TC-3 and R-HIST-002.C6: all of this happens while the gate holds the rebuild, or the test would never end.
void RebuildTest::nothingWaits() {
    App app(40.14);
    Hold hold;
    QVERIFY(app.change(11.14));
    QVERIFY(hold.came(11.14));
    QElapsedTimer time;
    const auto took = [&time](const char *what) { qInfo("%s: %lld ms", what, static_cast<long long>(time.restart())); };
    time.start();

    auto *tabs = app.find<QTabBar>(u"SCR-SHELL-02.E1"_s);
    const int before = tabs->currentIndex();
    QTest::mouseClick(tabs, Qt::LeftButton, {}, tabs->tabRect(before + 1).center());
    QApplication::processEvents();
    QCOMPARE(tabs->currentIndex(), before + 1);
    took("another workspace");
    tabs->setCurrentIndex(before);
    QApplication::processEvents();
    took("back");

    QMenu menu; // one of the window runs a loop of its own on some systems; the window's actions work the same in it
    menu.addActions(app.window->actions());
    menu.popup(app.window->mapToGlobal(QPoint(50, 50)));
    QTRY_VERIFY(menu.isVisible());
    menu.close();
    took("a menu");

    auto *tree = app.find<QTreeWidget>(u"parts"_s);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualItemRect(app.row(1, 0)).center());
    QVERIFY(app.row(1, 0)->isSelected());
    took("a row of the tree");

    QLineEdit field(app.window.get());
    field.show();
    field.setFocus();
    QTest::keyClicks(&field, u"40.25"_s);
    QCOMPARE(field.text(), u"40.25"_s);
    took("typing");

    app.project.undo();
    QCOMPARE(app.project.undoStep()->name, u"Extrude 2"_s);
    took("undo");
    app.project.redo();
    took("redo");
    QVERIFY(app.project.rebuild().isRunning);

    // What needs the new shape is refused in words after a moment, and not waited for.
    QVERIFY(!sendCommand(app.project, "add_sketch", 
                         R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}}})"));
    QVERIFY(!app.project.problem().isEmpty());
    hold.release();
    QVERIFY(app.project.waitForRebuild());
}

// Saving writes the document of now, whatever the rebuild has got to.
void RebuildTest::savesTheProjectAsItIsNow() {
    App app(40.15);
    Hold hold;
    QVERIFY(app.change(11.15));
    QVERIFY(hold.came(11.15));
    QVERIFY2(app.project.save(path(app.folder)), qPrintable(app.project.problem()));
    QVERIFY(app.project.rebuild().isRunning);
    hold.release();
    Project other;
    QVERIFY2(other.open(path(app.folder)), qPrintable(other.problem()));
    QVERIFY(other.waitForRebuild());
    const auto model = other.query(u"rebuild"_s).value_or(QByteArray());
    QVERIFY2(model.contains("11.15"), model);
}

// Of many changes during a rebuild only the last is built, and shown once.
void RebuildTest::aNewerChangeWins() {
    App app(40.16);
    QSignalSpy shown(&app.project, &Project::bodiesChanged);
    Hold hold;
    QVERIFY(app.change(11.16));
    QVERIFY(hold.came(11.16));
    for (int i = 0; i < 20; ++i) {
        QVERIFY(app.change(20.16 + i));
        QApplication::processEvents();
    }
    QCOMPARE(shown.count(), 0);
    hold.release();
    QVERIFY(app.project.waitForRebuild());
    QCOMPARE(shown.count(), 1);
    QCOMPARE(hold.computed(), 2); // the first, which was at work already, and the last
}

// The rebuild of a project that is left has no say in the next one.
void RebuildTest::anotherProjectOpens() {
    App app(40.17);
    Hold hold;
    QVERIFY(app.change(11.17));
    QVERIFY(hold.came(11.17));
    QVERIFY(app.project.create(u"print3d"_s));
    QVERIFY(app.project.bodies().isEmpty());
    QVERIFY(!app.project.rebuild().isRunning);
    hold.release();
    QVERIFY(app.project.waitForRebuild());
    QApplication::processEvents();
    QVERIFY(app.project.bodies().isEmpty());
}

void RebuildTest::closesWhileItRuns_data() {
    QTest::addColumn<QString>("first");
    for (const char *first : {"the window", "the project, after it ended", "the window, with a word on its way"})
        QTest::newRow(first) << QString::fromLatin1(first);
}

// The window and the project go in the middle of a rebuild: nothing is told to what is gone, and the core's thread ends.
void RebuildTest::closesWhileItRuns() {
    QFETCH(const QString, first);
    auto app = std::make_unique<App>(40.18);
    Hold hold;
    const double distance = 11.18 + first.size();
    QVERIFY(app->change(distance));
    QVERIFY(hold.came(distance));
    if (first == u"the project, after it ended") {
        hold.release(); // its event may come while all is deleted
    } else {
        app->window.reset();
        if (first == u"the window")
            QApplication::processEvents();
        QVERIFY(app->project.rebuild().isRunning);
        hold.release(); // the project waits for the step that cannot be interrupted, so this must come before
    }
    app.reset();
    QApplication::processEvents();
}

// Not judged but told: the longest time without a turn of the event loop while the kernel works hard on its own thread.
void RebuildTest::howLongTheWindowStandsStill() {
    App app(40.19);
    std::atomic<bool> isEnough = false;
    const evals::Probed probe([&isEnough](const eval::Step &) -> std::optional<kernel::Failure> {
        const auto plate = evals::block(0, 0, 0, 100, 100, 5);
        for (int i = 0; plate && !isEnough; ++i)
            if (!kernel::combine(kernel::Boolean::cut, *plate, *evals::block(5 + i % 80, 5, -1, 3, 80, 10)))
                return kernel::Failure{kernel::Error::kernel_failure, "The plate could not be cut."};
        return {};
    });
    QVERIFY(app.change(11.19));
    QElapsedTimer whole, turn;
    whole.start();
    turn.start();
    qint64 longest = 0;
    int turns = 0;
    auto &view = app.window->viewport();
    while (whole.elapsed() < 1500) {
        app.window->update();
        QTest::mouseMove(&view, {100 + turns % 300, 200});
        QApplication::processEvents();
        longest = std::max(longest, turn.restart());
        ++turns;
    }
    QVERIFY(app.project.rebuild().isRunning);
    isEnough = true;
    QVERIFY(app.project.waitForRebuild());
    qInfo("The window made %d turns during a rebuild of 1.5 s; the longest took %lld ms.", turns, static_cast<long long>(longest));
    QVERIFY(turns > 1);
}

QTEST_MAIN(RebuildTest)
#include "rebuild_test.moc"
