// The layers of the 3D view: who is asked first, who keeps a press, and that neither side uses the other one when it is gone (A-UI-1).
#include "project.h"
#include "selection.h"
#include "theme.h"
#include "view_layer.h"
#include "viewport.h"

#include <QtTest>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Writes down what it is told, and takes what it is told to take.
class Layer : public ViewLayer {
public:
    Layer(QString name, QStringList &log) : m_name(std::move(name)), m_log(log) {}

    bool takesPress = false, takesMoves = true, takesRelease = true, takesKeys = false, takesClicks = false;
    std::function<void()> onPress, onKey;

    void draw(render::View &, const ViewColours &) override { tell(u"draw"_s); }
    void hover(const std::optional<QPointF> &at) override { tell(at ? u"hover"_s : u"hover nothing"_s); }
    bool press(const QMouseEvent &, bool twice) override {
        tell(twice ? u"twice"_s : u"press"_s);
        const bool takes = takesPress;
        if (const auto what = onPress)
            what(); // which may delete this layer
        return takes;
    }
    bool move(const QMouseEvent &) override {
        tell(u"move"_s);
        return takesMoves;
    }
    bool release(const QMouseEvent &) override {
        tell(u"release"_s);
        return takesRelease;
    }
    bool click(const QPointF &) override {
        tell(u"click"_s);
        return takesClicks;
    }
    bool key(QKeyEvent &) override {
        tell(u"key"_s);
        const bool takes = takesKeys;
        if (const auto what = onKey)
            what();
        return takes;
    }
    void keysLost() override { tell(u"keys lost"_s); }

private:
    void tell(const QString &what) { m_log << m_name + u' ' + what; }
    QString m_name;
    QStringList &m_log;
};

} // namespace

class ViewLayerTest : public QObject {
    Q_OBJECT
private slots:
    void init();
    void theHigherOneIsAskedFirst();
    void whatIsTakenGoesNoFurther();
    void aPressIsKeptUntilTheButtonIsUp();
    void theOtherButtonsAreForTheViewMeanwhile();
    void aLayerThatComesDuringAPressWaits();
    void aLayerThatGoesDuringAPressLeavesItToNobody();
    void aLostReleaseIsForgottenWithTheNextPress();
    void aLayerThatIsNotShown();
    void everyLayerHearsThatTheKeysAreGone();
    void aDeletedLayerIsNotCalled();
    void aLayerDeletesAnother();
    void theViewGoesFirst();

private:
    bool mouse(QEvent::Type type, Qt::MouseButton button = Qt::LeftButton) {
        const bool isDown = type == QEvent::MouseButtonPress || type == QEvent::MouseButtonDblClick;
        QMouseEvent event(type, QPointF(100, 100), QPointF(100, 100), button, isDown ? button : Qt::NoButton, Qt::NoModifier);
        return m_layers->take(event);
    }
    bool key(QEvent::Type type = QEvent::KeyPress) {
        QKeyEvent event(type, Qt::Key_A, Qt::NoModifier);
        return m_layers->take(event);
    }
    QStringList told() { return std::exchange(m_log, {}); }

    QStringList m_log;
    std::unique_ptr<ViewLayers> m_layers;
};

void ViewLayerTest::init() {
    m_log.clear();
    m_layers = std::make_unique<ViewLayers>();
}

// By rank and not by the order in which they come; of two with one rank the later one is the higher one. Drawing goes the other way.
void ViewLayerTest::theHigherOneIsAskedFirst() {
    Layer edits(u"edits"_s, m_log), sketch(u"sketch"_s, m_log), tools(u"tools"_s, m_log), second(u"second"_s, m_log), picks(u"picks"_s, m_log);
    m_layers->add(edits, ViewLayer::Rank::SketchEdits);
    m_layers->add(sketch, ViewLayer::Rank::Sketch);
    m_layers->add(tools, ViewLayer::Rank::SketchTools);
    m_layers->add(second, ViewLayer::Rank::SketchTools);
    m_layers->add(picks, ViewLayer::Rank::SketchPicks);
    const auto all = [](const QString &what) {
        QStringList list;
        for (const auto &name : {u"edits"_s, u"second"_s, u"tools"_s, u"picks"_s, u"sketch"_s})
            list << name + u' ' + what;
        return list;
    };
    QVERIFY(!mouse(QEvent::MouseButtonPress));
    QCOMPARE(told(), all(u"press"_s));
    QVERIFY(!mouse(QEvent::MouseButtonDblClick));
    QCOMPARE(told(), all(u"twice"_s));
    for (const auto type : {QEvent::ShortcutOverride, QEvent::KeyPress, QEvent::KeyRelease}) {
        QVERIFY(!key(type));
        QCOMPARE(told(), all(u"key"_s));
    }
    QVERIFY(!m_layers->click({1, 1}));
    QCOMPARE(told(), all(u"click"_s));
    m_layers->hover(QPointF(1, 1));
    QCOMPARE(told(), all(u"hover"_s));
    m_layers->hover(std::nullopt);
    QCOMPARE(told(), all(u"hover nothing"_s));
    render::View view;
    m_layers->draw(view, viewColours(QPalette()));
    auto upwards = all(u"draw"_s);
    std::reverse(upwards.begin(), upwards.end());
    QCOMPARE(told(), upwards);
}

void ViewLayerTest::whatIsTakenGoesNoFurther() {
    Layer low(u"low"_s, m_log), middle(u"middle"_s, m_log), high(u"high"_s, m_log);
    m_layers->add(low, ViewLayer::Rank::Sketch);
    m_layers->add(middle, ViewLayer::Rank::SketchTools);
    m_layers->add(high, ViewLayer::Rank::SketchEdits);
    high.takesMoves = false;
    middle.takesKeys = middle.takesClicks = true;
    QVERIFY(key());
    QCOMPARE(told(), QStringList({u"high key"_s, u"middle key"_s}));
    QVERIFY(m_layers->click({1, 1}));
    QCOMPARE(told(), QStringList({u"high click"_s, u"middle click"_s}));
    QVERIFY(mouse(QEvent::MouseMove, Qt::NoButton));
    QCOMPARE(told(), QStringList({u"high move"_s, u"middle move"_s}));
    QWheelEvent wheel({1, 1}, {1, 1}, {}, {0, 120}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QVERIFY(!m_layers->take(wheel)); // always for the view
    QCOMPARE(told(), QStringList());
}

void ViewLayerTest::aPressIsKeptUntilTheButtonIsUp() {
    Layer low(u"low"_s, m_log), high(u"high"_s, m_log);
    m_layers->add(low, ViewLayer::Rank::SketchPicks);
    m_layers->add(high, ViewLayer::Rank::SketchEdits);
    low.takesPress = true;
    QVERIFY(mouse(QEvent::MouseButtonPress));
    QCOMPARE(told(), QStringList({u"high press"_s, u"low press"_s}));
    QVERIFY(mouse(QEvent::MouseMove, Qt::NoButton));
    QCOMPARE(told(), QStringList(u"low move"_s));
    low.takesMoves = low.takesRelease = false; // then they are for the view, and for no other layer
    QVERIFY(!mouse(QEvent::MouseMove, Qt::NoButton));
    QVERIFY(!mouse(QEvent::MouseButtonRelease));
    QCOMPARE(told(), QStringList({u"low move"_s, u"low release"_s}));
    QVERIFY(mouse(QEvent::MouseMove, Qt::NoButton)); // free again
    QCOMPARE(told(), QStringList(u"high move"_s));
    QVERIFY(!mouse(QEvent::MouseButtonRelease));
    QCOMPARE(told(), QStringList());
}

void ViewLayerTest::theOtherButtonsAreForTheViewMeanwhile() {
    Layer layer(u"layer"_s, m_log);
    m_layers->add(layer, ViewLayer::Rank::SketchTools);
    layer.takesPress = true;
    QVERIFY(mouse(QEvent::MouseButtonPress));
    QVERIFY(!mouse(QEvent::MouseButtonPress, Qt::MiddleButton));
    QVERIFY(!mouse(QEvent::MouseButtonRelease, Qt::MiddleButton));
    QVERIFY(mouse(QEvent::MouseButtonRelease));
    QCOMPARE(told(), QStringList({u"layer press"_s, u"layer release"_s}));
}

void ViewLayerTest::aLayerThatComesDuringAPressWaits() {
    Layer low(u"low"_s, m_log), high(u"high"_s, m_log);
    m_layers->add(low, ViewLayer::Rank::SketchPicks);
    low.takesPress = high.takesPress = true;
    QVERIFY(mouse(QEvent::MouseButtonPress));
    m_layers->add(high, ViewLayer::Rank::SketchEdits);
    QVERIFY(mouse(QEvent::MouseMove, Qt::NoButton));
    QVERIFY(mouse(QEvent::MouseButtonRelease));
    QCOMPARE(told(), QStringList({u"low press"_s, u"low move"_s, u"low release"_s}));
    QVERIFY(mouse(QEvent::MouseButtonPress));
    QCOMPARE(told(), QStringList(u"high press"_s));
}

void ViewLayerTest::aLayerThatGoesDuringAPressLeavesItToNobody() {
    Layer low(u"low"_s, m_log);
    auto high = std::make_unique<Layer>(u"high"_s, m_log);
    m_layers->add(low, ViewLayer::Rank::SketchPicks);
    m_layers->add(*high, ViewLayer::Rank::SketchEdits);
    high->takesPress = true;
    QVERIFY(mouse(QEvent::MouseButtonPress));
    high.reset();
    QVERIFY(!mouse(QEvent::MouseMove, Qt::NoButton));
    QVERIFY(!mouse(QEvent::MouseButtonRelease));
    QCOMPARE(told(), QStringList(u"high press"_s));
    QVERIFY(!mouse(QEvent::MouseButtonPress));
    QCOMPARE(told(), QStringList(u"low press"_s));
    // It may also go by what its own press does.
    high = std::make_unique<Layer>(u"high"_s, m_log);
    m_layers->add(*high, ViewLayer::Rank::SketchEdits);
    high->takesPress = true;
    high->onPress = [&high] { high.reset(); };
    QVERIFY(mouse(QEvent::MouseButtonPress));
    QVERIFY(!mouse(QEvent::MouseMove, Qt::NoButton));
    QVERIFY(!mouse(QEvent::MouseButtonRelease));
    QCOMPARE(told(), QStringList(u"high press"_s));
}

// A window that comes up during a press can keep the release for itself.
void ViewLayerTest::aLostReleaseIsForgottenWithTheNextPress() {
    Layer low(u"low"_s, m_log), high(u"high"_s, m_log);
    m_layers->add(low, ViewLayer::Rank::SketchPicks);
    m_layers->add(high, ViewLayer::Rank::SketchEdits);
    high.takesPress = true;
    QVERIFY(mouse(QEvent::MouseButtonPress));
    high.takesPress = false;
    low.takesPress = true;
    QVERIFY(mouse(QEvent::MouseButtonPress));
    QVERIFY(mouse(QEvent::MouseButtonRelease));
    QCOMPARE(told(), QStringList({u"high press"_s, u"high press"_s, u"low press"_s, u"low release"_s}));
}

void ViewLayerTest::aLayerThatIsNotShown() {
    Layer layer(u"layer"_s, m_log);
    m_layers->add(layer, ViewLayer::Rank::SketchTools);
    layer.setShown(false);
    layer.takesClicks = true;
    render::View view;
    m_layers->draw(view, viewColours(QPalette()));
    m_layers->hover(QPointF(1, 1));
    QVERIFY(!m_layers->click({1, 1}));
    QCOMPARE(told(), QStringList());
    QVERIFY(!mouse(QEvent::MouseButtonPress));
    QVERIFY(!key());
    QCOMPARE(told(), QStringList({u"layer press"_s, u"layer key"_s}));
}

void ViewLayerTest::everyLayerHearsThatTheKeysAreGone() {
    Layer low(u"low"_s, m_log), high(u"high"_s, m_log);
    m_layers->add(low, ViewLayer::Rank::Sketch);
    m_layers->add(high, ViewLayer::Rank::SketchEdits);
    QFocusEvent out(QEvent::FocusOut);
    QVERIFY(!m_layers->take(out));
    QEvent away(QEvent::WindowDeactivate);
    QVERIFY(!m_layers->take(away));
    QCOMPARE(told(), QStringList({u"high keys lost"_s, u"low keys lost"_s, u"high keys lost"_s, u"low keys lost"_s}));
}

// Through the view itself: the owner of a layer is deleted, and the view goes on with the others.
void ViewLayerTest::aDeletedLayerIsNotCalled() {
    Project project;
    Selection selection;
    Viewport view(project, selection, nullptr, Viewport::Without::Graphics);
    view.resize(400, 300);
    Layer low(u"low"_s, m_log);
    QObject owner;
    struct Owned : QObject, Layer {
        Owned(QObject *parent, QStringList &log) : QObject(parent), Layer(u"high"_s, log) {}
    };
    auto *high = new Owned(&owner, m_log);
    view.addLayer(low, ViewLayer::Rank::SketchPicks);
    view.addLayer(*high, ViewLayer::Rank::SketchEdits);
    QTest::keyPress(&view, Qt::Key_A);
    const auto both = told();
    QVERIFY(both.contains(u"high key"_s));
    QCOMPARE(both.filter(u"high"_s).size(), both.filter(u"low"_s).size());
    delete high;
    QTest::keyClick(&view, Qt::Key_A);
    QTest::mouseClick(&view, Qt::LeftButton, {}, {100, 100});
    const auto one = told();
    QVERIFY(one.contains(u"low key"_s));
    QVERIFY(one.contains(u"low press"_s));
    QCOMPARE(one.filter(u"high"_s), QStringList());
}

void ViewLayerTest::aLayerDeletesAnother() {
    auto low = std::make_unique<Layer>(u"low"_s, m_log);
    Layer high(u"high"_s, m_log);
    m_layers->add(*low, ViewLayer::Rank::Sketch);
    m_layers->add(high, ViewLayer::Rank::SketchEdits);
    high.onKey = [&low] { low.reset(); };
    QVERIFY(!key());
    QCOMPARE(told(), QStringList(u"high key"_s));
}

// The layer must not touch the view any more, and can go into another one.
void ViewLayerTest::theViewGoesFirst() {
    Project project;
    Selection selection;
    auto layer = std::make_unique<Layer>(u"layer"_s, m_log);
    auto view = std::make_unique<Viewport>(project, selection, nullptr, Viewport::Without::Graphics);
    view->addLayer(*layer, ViewLayer::Rank::SketchTools);
    view.reset();
    told();
    m_layers->add(*layer, ViewLayer::Rank::SketchTools);
    QVERIFY(!key());
    QCOMPARE(told(), QStringList(u"layer key"_s));
    m_layers.reset();
    layer.reset();
}

QTEST_MAIN(ViewLayerTest)
#include "view_layer_test.moc"
