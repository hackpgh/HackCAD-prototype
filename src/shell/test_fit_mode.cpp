#include "test_fit_mode.h"

#include "drawing_mode.h"
#include "fit_test.h"
#include "project.h"
#include "render_image.h"
#include "renderer.h"
#include "test_fit_panel.h"
#include "theme.h"
#include "tool_register.h"

#include <QBoxLayout>
#include <QJsonArray>

#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

TestFitMode::TestFitMode(const ModeHost &host, FitTest &test)
    : m_host(host), m_viewport(host.viewport), m_test(test), m_panel(new TestFitPanel), m_exploded(new ExplodedView(host.viewport, this)),
      m_reader(host.project, u"build_order"_s, [this](const QJsonObject &answer) { takeOrder(answer); }) {
    setParent(&host.owner);
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    m_panel->hide();
    host.tools.build(u"exploded_view"_s, [this] { start(); }, [this] { end(); }, this);
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.keep(*this);
    host.onNarrowChanged([this] { m_opened = m_on && m_host.openProperties(true); });
    connect(&host.project, &Project::changed, this, &TestFitMode::changed);
    connect(&host.project, &Project::bodiesChanged, this, &TestFitMode::changed);
    connect(&host.project, &Project::rebuildMoved, this, [this] {
        if (!m_isCurrent && !m_reader.isRunning())
            readOrder();
    }, Qt::QueuedConnection);
    connect(&m_test, &FitTest::changed, this, &TestFitMode::showFound);
    connect(&m_test, &FitTest::refused, this, [this](const QString &reason) {
        if (m_on)
            m_panel->showProblem(reason);
        m_panel->controls().showSteps(m_exploded->steps()); // a row that was moved goes back
    });
    connect(&m_test, &FitTest::done, this, [this] { m_panel->showProblem({}); });
    connect(m_exploded, &ExplodedView::moved, this, &TestFitMode::showMoved);
    connect(m_panel, &TestFitPanel::fixWanted, &m_test, &FitTest::fix);
    connect(m_panel, &TestFitPanel::showWanted, this, &TestFitMode::showPlace);
    const auto *controls = &m_panel->controls();
    connect(controls, &ExplodeControls::shareWanted, m_exploded, &ExplodedView::setShare);
    connect(controls, &ExplodeControls::playWanted, m_exploded, &ExplodedView::playOrPause);
    connect(controls, &ExplodeControls::stepWanted, m_exploded, &ExplodedView::step);
    connect(controls, &ExplodeControls::rowMoved, this, &TestFitMode::moveRow);
    connect(m_panel, &TestFitPanel::printWanted, this, [this] {
        if (auto *drawing = m_host.modes.find<DrawingMode>())
            drawing->openPlans(u"exploded"_s);
    });
    join(host.modes);
}

void TestFitMode::start() {
    m_on = true;
    m_before = m_viewport.place();
    m_panel->showProblem({});
    m_panel->show();
    m_opened = m_host.openProperties(true);
    showFound();
    changed();
    announce();
    m_viewport.setFocus(); // for Space and the arrows
}

void TestFitMode::end() {
    m_on = false;
    m_isCurrent = false;
    m_reader.cancel();
    m_exploded->setSteps({});
    m_exploded->together();
    m_panel->hide();
    if (m_before)
        m_viewport.goTo(*std::exchange(m_before, std::nullopt));
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
    m_viewport.update();
    announce();
}

void TestFitMode::endTool() {
    if (m_on)
        m_host.tools.endActive();
}

/** The model is different: the order is read again, and what is apart is made from the new bodies when it comes. */
void TestFitMode::changed() {
    m_isCurrent = false;
    m_reader.cancel();
    if (m_on)
        readOrder();
}

void TestFitMode::readOrder() {
    if (m_on)
        m_reader.read({}); // while the project rebuilds the core refuses, and its end asks again
}

void TestFitMode::takeOrder(const QJsonObject &answer) {
    m_isCurrent = true;
    const auto steps = buildSteps(answer);
    if (steps != m_exploded->steps() || m_panel->controls().order().count() != steps.size())
        m_panel->controls().showSteps(steps);
    m_exploded->setSteps(steps);
}

void TestFitMode::showFound() {
    if (!m_on)
        return;
    m_panel->showFound({.joints = m_test.joints(), .isCurrent = m_test.isCurrent(), .hasFailed = m_test.hasFailed(), .places = m_test.places()});
    m_marks.show(m_test.places());
    m_viewport.update();
}

void TestFitMode::showMoved() {
    if (m_on)
        m_panel->controls().showPlace(*m_exploded);
}

void TestFitMode::showPlace(const FitPlace &place) {
    m_exploded->together();
    zoomTo(m_viewport, place.bounds());
}

void TestFitMode::moveRow(int from, int to) {
    QStringList bodies;
    for (const auto &step : m_exploded->steps())
        bodies << step.body;
    if (from < 0 || to < 0 || from >= bodies.size() || to >= bodies.size())
        return;
    bodies.move(from, to);
    m_test.send(u"set_build_order"_s, {{u"bodies"_s, QJsonArray::fromStringList(bodies)}});
}

std::optional<QString> TestFitMode::hint() const {
    if (!m_on)
        return {};
    if (m_test.isCurrent() && m_test.joints() == 0)
        return tr("Join two parts to test the fit · Esc closes");
    return tr("Space plays or pauses the build order · left and right arrows step · Esc closes");
}

std::optional<QString> TestFitMode::properties() const {
    if (!m_on)
        return {};
    return QString();
}

void TestFitMode::draw(render::View &view, const ViewColours &colours) {
    if (!m_on)
        return;
    if (m_exploded->isTogether()) {
        m_marks.draw(view, colours, m_viewport);
    } else {
        m_exploded->tintCurrent(view, colours);
    }
}

bool TestFitMode::key(QKeyEvent &event) { return m_on && m_exploded->key(event); }
