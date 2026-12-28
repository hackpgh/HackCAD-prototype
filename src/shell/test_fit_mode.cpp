#include "test_fit_mode.h"

#include "drawing_mode.h"
#include "fit_test.h"
#include "project.h"
#include "render_image.h"
#include "renderer.h"
#include "test_fit_panel.h"
#include "theme.h"
#include "tool_register.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QBoxLayout>
#include <QJsonArray>
#include <QKeyEvent>

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

/** The room shown around a place, so that a joint fills a good part of the view and its surroundings can still be recognised. */
constexpr double ROOM = 1.4;
/** At least so many millimetres are shown, or a thin gap would be seen without its joint. */
constexpr double LEAST = 25;

} // namespace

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
        m_panel->showSteps(m_exploded->steps()); // a row that was moved goes back
    });
    connect(&m_test, &FitTest::done, this, [this] { m_panel->showProblem({}); });
    connect(m_exploded, &ExplodedView::moved, this, &TestFitMode::showMoved);
    connect(m_exploded, &ExplodedView::leaving, this, &TestFitMode::makeRoom);
    connect(m_panel, &TestFitPanel::fixWanted, &m_test, &FitTest::fix);
    connect(m_panel, &TestFitPanel::showWanted, this, &TestFitMode::showPlace);
    connect(m_panel, &TestFitPanel::shareWanted, m_exploded, &ExplodedView::setShare);
    connect(m_panel, &TestFitPanel::playWanted, m_exploded, &ExplodedView::playOrPause);
    connect(m_panel, &TestFitPanel::stepWanted, m_exploded, &ExplodedView::step);
    connect(m_panel, &TestFitPanel::rowMoved, this, &TestFitMode::moveRow);
    connect(m_panel, &TestFitPanel::printWanted, this, [this] {
        if (auto *drawing = m_host.modes.find<DrawingMode>())
            drawing->openPlans(u"exploded"_s);
    });
    join(host.modes);
}

void TestFitMode::start() {
    m_on = true;
    m_said = -1;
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
    if (steps != m_exploded->steps() || m_panel->order().count() != steps.size())
        m_panel->showSteps(steps);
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
    if (!m_on)
        return;
    m_panel->showPlace(m_exploded->share(), m_exploded->isPlaying(), m_exploded->current());
    if (const int step = m_exploded->current(); step != m_said) {
        m_said = step;
        if (step >= 0 && step < m_exploded->steps().size()) {
            QAccessibleAnnouncementEvent event(&m_viewport, tr("Step %1, %2").arg(step + 1).arg(m_exploded->steps()[step].name));
            QAccessible::updateAccessibility(&event);
        }
    }
}

/** The view shows all parts where they are farthest apart, so that it does not move while they do. */
void TestFitMode::makeRoom() {
    std::vector<render::Vec3> corners;
    const auto add = [&](const std::string &id, const render::Vec3 &by) {
        if (const auto *body = m_viewport.bodies().find(id))
            for (const auto &corner : cornersOf(body->bounds))
                corners.push_back(corner + by);
    };
    for (const auto &[id, body] : m_viewport.bodies().bodies())
        add(id, {});
    for (const auto &step : m_exploded->steps())
        add(step.body.toStdString(), step.offset);
    if (corners.empty())
        return;
    auto camera = m_viewport.camera();
    camera.fit(corners, {double(m_viewport.width()), double(m_viewport.height())});
    m_viewport.goTo({.camera = camera, .untouched = false});
}

void TestFitMode::showPlace(const FitPlace &place) {
    m_exploded->together();
    const auto box = place.bounds();
    const auto middle = (box.low + box.high) * 0.5, half = (box.high - box.low) * (ROOM / 2);
    const auto grown = [](double length) { return std::max(length, LEAST / 2); };
    const render::Vec3 reach{grown(half.x), grown(half.y), grown(half.z)};
    auto camera = m_viewport.camera();
    camera.fit(cornersOf({middle - reach, middle + reach}), {double(m_viewport.width()), double(m_viewport.height())});
    m_viewport.goTo({.camera = camera, .untouched = false});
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
    } else if (const int step = m_exploded->current(); step >= 0 && step < m_exploded->steps().size()) {
        const auto &tint = colours.accentFace;
        view.colours[m_exploded->steps()[step].body.toStdString()] = {tint.redF(), tint.greenF(), tint.blueF(), 1};
    }
}

bool TestFitMode::key(QKeyEvent &event) {
    if (!m_on || (event.modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier)
        return false;
    const int way = event.key() == Qt::Key_Left ? -1 : event.key() == Qt::Key_Right ? 1 : 0;
    if (way == 0 && event.key() != Qt::Key_Space)
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress) {
        if (way != 0)
            m_exploded->step(way);
        else if (!event.isAutoRepeat())
            m_exploded->playOrPause();
    }
    return true;
}
