#include "final_result.h"

#include "choice_button.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "step_edit.h"
#include "step_pictures.h"
#include "theme.h"
#include "used_by.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QSet>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <utility>

namespace {

/** The ends of a segment, rounded to a thousandth of a millimetre and in an order of their own, to find the same edge in another mesh. */
using Key = std::array<long long, 6>;

Key keyOf(const render::Body::Segment &segment) {
    const auto round = [](float value) { return std::llround(double(value) * 1000); };
    std::array<long long, 3> from{round(segment.from[0]), round(segment.from[1]), round(segment.from[2])};
    std::array<long long, 3> to{round(segment.to[0]), round(segment.to[1]), round(segment.to[2])};
    if (to < from)
        std::swap(from, to);
    return {from[0], from[1], from[2], to[0], to[1], to[2]};
}

/** The segments of the old body that the new one, if any, does not have. */
void addGone(const render::Body &old, const render::Body *now, render::Lines &lines) {
    std::set<Key> kept;
    if (now)
        for (const auto &segment : now->segments)
            kept.insert(keyOf(segment));
    for (const auto &segment : old.segments)
        if (!kept.contains(keyOf(segment)))
            lines.push_back({{segment.from[0], segment.from[1], segment.from[2]}, {segment.to[0], segment.to[1], segment.to[2]}});
}

} // namespace

FinalResult::FinalResult(const ModeHost &host, StepPictures &pictures, QObject *parent)
    : QObject(parent), m_viewport(host.viewport), m_pictures(pictures), m_sketch(host.modes.find<SketchPart>()->mode()),
      m_edit(*host.modes.find<StepEdit>()), m_switch(new QWidget), m_result(new ChoiceButton(tr("Result"))),
      m_atStep(new ChoiceButton(tr("At this step"))) {
    nameScreenPart(*m_switch, QLatin1StringView("SCR-MODEL-04.E3"), tr("Which part shows"));
    auto *row = new QHBoxLayout(m_switch);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 2);
    auto *group = new QButtonGroup(m_switch); // one of them is on
    const auto add = [&](QAbstractButton *button, const char *name, const QString &tip) {
        button->setObjectName(QLatin1StringView(name));
        button->setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the sketch
        button->setToolTip(tip);
        group->addButton(button);
        row->addWidget(button);
    };
    add(m_result, "finalResult", tr("Shows the finished part, with every step built on this sketch"));
    add(m_atStep, "atThisStep", tr("Shows the part as it was before the steps built on this sketch; the history stays as it is"));
    m_result->setChecked(true);
    connect(m_result, &QAbstractButton::clicked, this, [this] { choose(true); });
    connect(m_atStep, &QAbstractButton::clicked, this, [this] { choose(false); });
    m_edit.banner().addControl(*m_switch);
    m_switch->hide();

    // after the view and the Used by strip, which were made before: they have the new bodies and steps by then
    connect(&m_sketch, &SketchMode::changed, this, &FinalResult::sketchChanged);
    connect(&host.project, &Project::featuresChanged, this, &FinalResult::sketchChanged);
    connect(&host.project, &Project::bodiesChanged, this, &FinalResult::compare);
    connect(&m_pictures, &StepPictures::shapesChanged, this, &FinalResult::showStep);
    m_viewport.addLayer(*this, Rank::FinalResult);
}

FinalResult::~FinalResult() = default;

/** A sketch opens or closes, or the steps built on it are others. */
void FinalResult::sketchChanged() {
    const auto &sketch = m_sketch.sketch();
    const auto open = sketch ? sketch->id : QString();
    if (open != m_open) {
        m_open = open;
        m_before = open.isEmpty() ? render::Scene() : m_viewport.bodies(); // the part as it was opened on (C5)
        m_outline.clear();
        m_dashes.reset();
        m_result->setChecked(true); // Result at each opening (C1)
        choose(true);
    }
    const bool feeds = !m_open.isEmpty() && !m_edit.usedBy().steps().isEmpty();
    m_switch->setVisible(feeds); // only for a sketch that later steps are built on (E3)
    if (!feeds && !m_showsResult) {
        m_result->setChecked(true);
        choose(true);
    }
}

void FinalResult::choose(bool result) {
    m_showsResult = result;
    setShown(result && !m_open.isEmpty()); // the old outline only over the finished part (S5), while a sketch is open
    showStep();
}

/**
 * The bodies of the part just before the first step built on the sketch, beside those of the other parts, while At this step is chosen;
 * the view shows the part as it is otherwise.
 */
void FinalResult::showStep() {
    if (m_showsResult || m_open.isEmpty()) {
        m_sketch.showBefore({});
        if (std::exchange(m_stands, false)) // only its own: another tool may show something there, the parts apart for one
            m_viewport.setStandIn(std::nullopt);
        return;
    }
    const auto users = m_edit.usedBy().steps();
    const auto &shapes = m_pictures.shapes();
    const auto first = std::ranges::find_if(shapes.steps, [&](const StepShape &step) { return users.contains(step.id); });
    if (users.isEmpty() || first == shapes.steps.end())
        return; // until the steps of the part are read; the view shows the part meanwhile
    auto scene = m_viewport.bodies();
    for (const auto &step : shapes.steps)
        for (const auto &body : step.bodies)
            scene.remove(body.id.toStdString()); // of this part
    if (first != shapes.steps.begin()) {
        const auto before = m_pictures.sceneOf(std::prev(first)->id);
        for (const auto &[id, body] : before.bodies())
            scene.set(id, body);
    }
    m_viewport.setStandIn(std::move(scene));
    m_stands = true;
    m_sketch.showBefore(first->id);
}

/** The edges of the bodies as the sketch was opened on them that the bodies have no longer (C5). */
void FinalResult::compare() {
    if (m_open.isEmpty())
        return;
    m_outline.clear();
    const auto &now = m_viewport.bodies();
    for (const auto &[id, body] : m_before.bodies())
        if (const auto *same = now.find(id); same != body.body.get())
            addGone(*body, same, m_outline);
    m_dashes.reset();
    if (const auto bounds = m_before.bounds(); bounds && !m_outline.empty()) {
        const auto size = bounds->high - bounds->low;
        const double dash = std::clamp(std::sqrt(render::dot(size, size)) / 60, 0.2, 5.0); // a little longer for a larger part
        m_dashes = render::dashes(m_outline, dash, dash * 0.6);
    }
    m_viewport.update();
}

void FinalResult::draw(render::View &view, const ViewColours &colours) {
    if (!m_dashes || !m_viewport.showsBodies())
        return;
    const auto &edge = colours.edge;
    view.layers.push_back({.body = m_dashes, .fill = {}, .line = {edge.redF(), edge.greenF(), edge.blueF(), 0.8F}, .width = 1.5, .over = true});
}
