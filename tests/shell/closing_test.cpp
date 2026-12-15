// What happens to the 3D view, the sketch mode and the window around them when they are closed: none of them may use another
// one that is gone already, in whatever order Qt deletes them (SCR-SKETCH-01, found on Windows after issue 14).
#include "left_behind.h"
#include "parameters_panel.h"
#include "project.h"
#include "project_types.h"
#include "selection.h"
#include "settings.h"
#include "sketch_mode.h"
#include "sketch_offer.h"
#include "start_window.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QtTest>

#include <cstddef>
#include <memory>
#include <new>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

// A view whose memory is filled with nonsense and kept when it is deleted, so that whoever still uses it fails on every
// system, and not only where the memory happens to have been given to somebody else.
class GoneView : public Viewport {
public:
    GoneView(Project &project, Selection &selection) : Viewport(project, selection, nullptr, Without::Graphics) {}
    static void *operator new(std::size_t size) { return ::operator new(size); }
    static void operator delete(void *place, std::size_t size) {
        auto *bytes = static_cast<volatile unsigned char *>(place);
        for (std::size_t i = 0; i < size; ++i)
            bytes[i] = 0xdd;
        static std::vector<std::unique_ptr<void, void (*)(void *)>> kept; // until the test ends
        kept.emplace_back(place, [](void *old) { ::operator delete(old); });
    }
};

// What a sketch mode works with.
struct Parts {
    Project project;
    Settings settings{};
    ProjectTypes types{settings};
    Selection selection;
    ToolRegister tools{project, types, selection};

    Parts() {
        tools.add(u"sketch"_s, u"Sketch"_s, ToolRegister::Nothing);
        project.create(u"print3d"_s);
        runCommand(project, "create_part", R"({"name":"Block"})");
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})");
    }
};

// Opens the sketch and begins something in it, where the test is about that.
void work(SketchMode &mode, Viewport &view, const QString &doing) {
    if (doing != u"a sketch is open" && doing != u"an edit has begun" && doing != u"T is held" && doing != u"T cuts")
        return;
    mode.open(u"sketch-1"_s);
    if (doing == u"an edit has begun") {
        mode.useTool(u"fillet"_s);
        QCOMPARE(mode.tool(), u"fillet"_s);
    }
    if (doing == u"T is held" || doing == u"T cuts") {
        QTest::keyPress(&view, Qt::Key_T);
        QCOMPARE(mode.tool(), u"trim"_s);
    }
    if (doing == u"T cuts")
        QTest::mousePress(&view, Qt::LeftButton, {}, {100, 100});
}

} // namespace

class ClosingTest : public QObject {
    Q_OBJECT
private slots:
    void theViewGoesFirst_data();
    void theViewGoesFirst();
    void theSketchModeGoesFirst_data() { theViewGoesFirst_data(); }
    void theSketchModeGoesFirst();
    void theParametersAndTheView();
    void theWindowCloses_data();
    void theWindowCloses();
};

void ClosingTest::theViewGoesFirst_data() {
    QTest::addColumn<QString>("doing");
    for (const char *doing : {"nothing", "a sketch is open", "an edit has begun", "T is held", "T cuts", "the tool Sketch is on"})
        QTest::newRow(doing) << QString::fromLatin1(doing);
}

// The view is deleted while the sketch mode works in it; the sketch mode must neither touch it nor fail afterwards.
void ClosingTest::theViewGoesFirst() {
    QFETCH(const QString, doing);
    Parts parts;
    auto *view = new GoneView(parts.project, parts.selection);
    auto mode = std::make_unique<SketchMode>(parts.project, parts.selection, parts.tools, *view);
    work(*mode, *view, doing);
    if (doing == u"the tool Sketch is on")
        parts.tools.start(u"sketch"_s);
    delete view;
    // What can still reach it: the project, the register of tools and the frame.
    QVERIFY(runCommand(parts.project, "create_part", R"({"name":"Another"})"));
    mode->hint();
    mode->escape();
    mode->finish();
    mode.reset();
    parts.tools.endActive();
}

// The sketch mode is deleted while the view and the register of tools go on.
void ClosingTest::theSketchModeGoesFirst() {
    QFETCH(const QString, doing);
    Parts parts;
    GoneView view(parts.project, parts.selection);
    view.resize(400, 300);
    auto mode = std::make_unique<SketchMode>(parts.project, parts.selection, parts.tools, view);
    work(*mode, view, doing);
    if (doing == u"the tool Sketch is on")
        parts.tools.start(u"sketch"_s);
    mode.reset();
    QTest::mouseMove(&view, {200, 150});
    QTest::mouseClick(&view, Qt::LeftButton, {}, {200, 150});
    QTest::keyClick(&view, Qt::Key_Return);
    QVERIFY(parts.tools.active().isEmpty());
    QVERIFY(parts.tools.held().isEmpty());
    QVERIFY(!parts.tools.isBuilt(u"sketch"_s));
    parts.tools.start(u"sketch"_s);
    QVERIFY(parts.tools.active().isEmpty());
    QVERIFY(runCommand(parts.project, "create_part", R"({"name":"Another"})"));
}

// The panel with the parameters goes with its view, or before it, while its tool is on; the rest goes on without it.
void ClosingTest::theParametersAndTheView() {
    for (const bool panelFirst : {false, true}) {
        Parts parts;
        parts.tools.add(u"parameters"_s, u"Parameters"_s, ToolRegister::Nothing);
        auto view = std::make_unique<GoneView>(parts.project, parts.selection);
        view->resize(800, 600);
        auto *panel = new ParametersPanel(parts.project, parts.selection, *view, false);
        parts.tools.build(u"parameters"_s, [panel] { panel->open(); }, [panel] { panel->close(); }, panel);
        parts.tools.start(u"parameters"_s);
        if (panelFirst) {
            delete panel;
            QTest::keyClick(view.get(), Qt::Key_Return);
            view->resize(700, 500);
        }
        view.reset();
        QVERIFY(runCommand(parts.project, "create_part", R"({"name":"Another"})"));
        parts.tools.endActive();
        QVERIFY(!parts.tools.isBuilt(u"parameters"_s));
        QCoreApplication::processEvents();
    }
}

void ClosingTest::theWindowCloses_data() {
    QTest::addColumn<QString>("doing");
    for (const char *doing : {"nothing", "a sketch is open", "an edit has begun", "T is held", "T cuts", "the tool Sketch is on", "planes are offered", "something is selected", "the parameters are open"})
        QTest::newRow(doing) << QString::fromLatin1(doing);
}

// The whole window is deleted in the middle of something, as when the app quits.
void ClosingTest::theWindowCloses() {
    QFETCH(const QString, doing);
    Project project;
    Settings settings{};
    auto window = std::make_unique<StartWindow>(project, settings);
    project.create(u"print3d"_s);
    QVERIFY(runCommand(project, "create_part", R"({"name":"Block"})"));
    QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"));
    QVERIFY(runCommand(project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    window->resize(1280, 800);
    window->show();
    window->activateWindow(); // so that closing it also takes the focus away, as it does for a member
    QVERIFY(QTest::qWaitForWindowActive(window.get()));
    auto &view = window->viewport();
    view.setFocus();
    QTest::mouseMove(&view, view.rect().center());
    work(window->frame().sketchMode(), view, doing);
    if (doing == u"the tool Sketch is on")
        window->tools().start(u"sketch"_s);
    if (doing == u"the parameters are open")
        window->tools().start(u"parameters"_s);
    if (doing == u"something is selected")
        window->selection().set({{"extrude-1", render::Kind::face, 1}});
    if (doing == u"planes are offered") {
        window->tools().start(u"sketch"_s);
        auto *popup = new SketchOfferPopup(u"curved"_s, {}, &view);
        popup->openAt({10, 10});
    }
    QCoreApplication::processEvents();
    window.reset();
    QVERIFY(runCommand(project, "create_part", R"({"name":"Another"})")); // the project goes on without it
}

QTEST_MAIN(ClosingTest)
#include "closing_test.moc"
