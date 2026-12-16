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
#include "view_layer.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPointer>
#include <QtTest>

#include <cstddef>
#include <memory>
#include <new>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

// Whether the address sanitizer watches the memory.
#if defined(__SANITIZE_ADDRESS__)
constexpr bool IS_WATCHED = true;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
constexpr bool IS_WATCHED = true;
#else
constexpr bool IS_WATCHED = false;
#endif
#else
constexpr bool IS_WATCHED = false;
#endif

// A view whose memory is filled with nonsense and kept when it is deleted, so that whoever still uses it fails on every
// system, and not only where the memory happens to have been given to somebody else. The address sanitizer sees more when the
// memory is given back: every read of it, also one that nonsense does not harm.
class GoneView : public Viewport {
public:
    GoneView(Project &project, Selection &selection) : Viewport(project, selection, nullptr, Without::Graphics) {}
    static void *operator new(std::size_t size) { return ::operator new(size); }
    static void operator delete(void *place, std::size_t size) {
        if constexpr (IS_WATCHED)
            return ::operator delete(place);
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
        runCommand(project, "add_sketch", R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[40,0]}],"constraints":[]})");
    }
};

// Opens the sketch and begins something in it, where the test is about that.
void work(SketchMode &mode, Viewport &view, const QString &doing) {
    if (doing != u"a sketch is open" && doing != u"an edit has begun" && doing != u"T is held" && doing != u"T cuts" &&
        doing != u"the card is open" && doing != u"edges are projected")
        return;
    mode.open(u"sketch-1"_s);
    if (doing == u"an edit has begun") {
        mode.useTool(u"fillet"_s);
        QCOMPARE(mode.tool(), u"fillet"_s);
    }
    if (doing == u"edges are projected") {
        mode.useTool(u"project"_s);
        QCOMPARE(mode.tool(), u"project"_s);
        QTest::mousePress(&view, Qt::LeftButton, {}, {100, 100});
    }
    if (doing == u"T is held" || doing == u"T cuts") {
        QTest::keyPress(&view, Qt::Key_T);
        QCOMPARE(mode.tool(), u"trim"_s);
    }
    if (doing == u"the card is open") { // a line cannot be level and upright
        QVERIFY(mode.rules().add(u"horizontal"_s, {{u"line-1"_s, {}}}));
        QVERIFY(!mode.rules().add(u"vertical"_s, {{u"line-1"_s, {}}}));
        QVERIFY(mode.rules().question());
    }
    if (doing == u"T cuts")
        QTest::mousePress(&view, Qt::LeftButton, {}, {100, 100});
}

// One of the helpers of a sketch mode that work in the view.
struct Helper {
    QPointer<QObject> object;
    ViewLayer *layer;
    QByteArray name;
};

// All of them, found by what they are, so that a new one is tested without a change here.
std::vector<Helper> helpersOf(const SketchMode &mode) {
    std::vector<Helper> helpers;
    for (auto *child : mode.findChildren<QObject *>())
        if (auto *layer = dynamic_cast<ViewLayer *>(child))
            helpers.push_back({child, layer, child->metaObject()->className()});
    return helpers;
}

// What a view tells its layers, told to one of them.
void tell(ViewLayer &layer) {
    const QPointF at(100, 100);
    layer.hover(at);
    for (const auto button : {Qt::LeftButton, Qt::RightButton}) {
        layer.press(QMouseEvent(QEvent::MouseButtonPress, at, at, button, button, Qt::NoModifier), false);
        layer.move(QMouseEvent(QEvent::MouseMove, at + QPointF(20, 0), at + QPointF(20, 0), Qt::NoButton, button, Qt::NoModifier));
        layer.release(QMouseEvent(QEvent::MouseButtonRelease, at, at, button, Qt::NoButton, Qt::NoModifier));
    }
    layer.click(at);
    for (const auto key : {Qt::Key_T, Qt::Key_Space, Qt::Key_Delete, Qt::Key_Control})
        for (const auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
            QKeyEvent event(type, key, Qt::NoModifier);
            layer.key(event);
        }
    layer.keysLost();
}

} // namespace

class ClosingTest : public QObject {
    Q_OBJECT
private slots:
    void theViewGoesFirst_data();
    void theViewGoesFirst();
    void theSketchModeGoesFirst_data() { theViewGoesFirst_data(); }
    void theSketchModeGoesFirst();
    void noHelperOutlivesTheView_data() { theViewGoesFirst_data(); }
    void noHelperOutlivesTheView();
    void noHelperOutlivesTheMode_data() { theViewGoesFirst_data(); }
    void noHelperOutlivesTheMode();
    void nothingOpensWithoutTheView();
    void aCallThatWaits_data();
    void aCallThatWaits();
    void theParametersAndTheView();
    void theWindowCloses_data();
    void theWindowCloses();
};

void ClosingTest::theViewGoesFirst_data() {
    QTest::addColumn<QString>("doing");
    for (const char *doing : {"nothing", "a sketch is open", "an edit has begun", "T is held", "T cuts", "the card is open", "edges are projected", "the tool Sketch is on"})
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

// The helpers of the sketch mode refer to the view and to the fields in it, so none is left when the view is gone.
void ClosingTest::noHelperOutlivesTheView() {
    QFETCH(const QString, doing);
    Parts parts;
    auto *view = new GoneView(parts.project, parts.selection);
    view->resize(400, 300);
    SketchMode mode(parts.project, parts.selection, parts.tools, *view);
    work(mode, *view, doing);
    if (doing == u"the tool Sketch is on")
        parts.tools.start(u"sketch"_s);
    const auto helpers = helpersOf(mode);
    QVERIFY2(helpers.size() >= 6, "the tools, the edits, the picks, the marks, the arrows and the rule picker");
    delete view;
    for (const auto &helper : helpers)
        if (helper.object)
            tell(*helper.layer); // which a helper without a view must bear
    for (const auto &helper : helpers)
        QVERIFY2(!helper.object, helper.name);
    mode.rules().light(u"rule-1"_s); // the rules stay with the mode, for the rule list
    mode.rules().choose(u"rule-1"_s);
    mode.rules().read({});
}

// The other order: no helper, field or key of the mode is left in the view, which goes on and hears the pointer and the keys.
void ClosingTest::noHelperOutlivesTheMode() {
    QFETCH(const QString, doing);
    Parts parts;
    GoneView view(parts.project, parts.selection);
    view.resize(400, 300);
    const auto before = view.findChildren<QObject *>();
    auto mode = std::make_unique<SketchMode>(parts.project, parts.selection, parts.tools, view);
    work(*mode, view, doing);
    if (doing == u"the tool Sketch is on")
        parts.tools.start(u"sketch"_s);
    const auto helpers = helpersOf(*mode);
    QVERIFY(helpers.size() >= 6);
    mode.reset();
    for (const auto &helper : helpers)
        QVERIFY2(!helper.object, helper.name);
    for (const auto button : {Qt::LeftButton, Qt::RightButton}) {
        QTest::mousePress(&view, button, {}, {100, 100});
        QTest::mouseMove(&view, {140, 120});
        QTest::mouseRelease(&view, button, {}, {140, 120});
    }
    for (const auto key : {Qt::Key_T, Qt::Key_Space, Qt::Key_Delete, Qt::Key_Return})
        QTest::keyClick(&view, key);
    view.resize(500, 400); // which the fields at the pointer follow
    QCoreApplication::processEvents();
    for (const auto *object : view.findChildren<QObject *>())
        QVERIFY2(before.contains(object), qPrintable(object->metaObject()->className() + u" "_s + object->objectName()));
}

// The mode without its view: the ways into a sketch do nothing.
void ClosingTest::nothingOpensWithoutTheView() {
    Parts parts;
    auto *view = new GoneView(parts.project, parts.selection);
    SketchMode mode(parts.project, parts.selection, parts.tools, *view);
    delete view;
    parts.tools.start(u"sketch"_s);
    QVERIFY(!mode.isPicking());
    mode.open(u"sketch-1"_s);
    QVERIFY(!mode.sketch());
    mode.useTool(u"line"_s);
    mode.useRule(u"equal"_s);
    mode.switchConstruction();
    mode.selectFree();
    mode.pickFace();
    mode.leave();
    QVERIFY(mode.tool().isEmpty());
    QVERIFY(mode.hint().isEmpty());
    QVERIFY(!mode.hintIsNeeded());
    QVERIFY(mode.whereItLies().isEmpty());
}

void ClosingTest::aCallThatWaits_data() {
    QTest::addColumn<bool>("viewFirst");
    QTest::addColumn<bool>("isOpen");
    for (const bool viewFirst : {true, false})
        for (const bool isOpen : {true, false})
            QTest::addRow("%s goes first, %s", viewFirst ? "the view" : "the mode", isOpen ? "the fields wait for their place" : "a sketch waits to open")
                << viewFirst << isOpen;
}

// Something is still queued when one of both is deleted, such as a double-click in the tree or the next place of the fields.
void ClosingTest::aCallThatWaits() {
    QFETCH(const bool, viewFirst);
    QFETCH(const bool, isOpen);
    Parts parts;
    auto view = std::make_unique<GoneView>(parts.project, parts.selection);
    view->resize(400, 300);
    auto mode = std::make_unique<SketchMode>(parts.project, parts.selection, parts.tools, *view);
    if (isOpen) {
        mode->open(u"sketch-1"_s);
        mode->useTool(u"line"_s);
        QTest::mouseClick(view.get(), Qt::LeftButton, {}, {100, 100});
        QTest::mouseMove(view.get(), {200, 150});
        QVERIFY(!view->findChildren<QLineEdit *>(u"sketchValue"_s).isEmpty());
        view->resize(500, 400);
    } else {
        QMetaObject::invokeMethod(mode.get(), [&mode] { mode->open(u"sketch-1"_s); }, Qt::QueuedConnection);
    }
    if (viewFirst)
        view.reset();
    else
        mode.reset();
    QCoreApplication::processEvents();
    if (mode)
        QVERIFY(!mode->sketch());
    if (view)
        QTest::keyClick(view.get(), Qt::Key_Return);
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
    for (const char *doing : {"nothing", "a sketch is open", "an edit has begun", "T is held", "T cuts", "the card is open", "edges are projected", "the tool Sketch is on", "planes are offered", "something is selected", "the parameters are open", "a sketch waits to open"})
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
    QVERIFY(runCommand(project, "add_sketch", R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[40,0]}],"constraints":[]})"));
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
    if (doing == u"a sketch waits to open")
        QMetaObject::invokeMethod(&window->frame().sketchMode(), [&mode = window->frame().sketchMode()] { mode.open(u"sketch-1"_s); }, Qt::QueuedConnection);
    window.reset();
    QCoreApplication::processEvents();
    QVERIFY(runCommand(project, "create_part", R"({"name":"Another"})")); // the project goes on without it
}

QTEST_MAIN(ClosingTest)
#include "closing_test.moc"
