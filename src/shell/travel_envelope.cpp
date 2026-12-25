#include "travel_envelope.h"

#include "ghosts.h"
#include "print_meshes.h"
#include "project.h"
#include "render_image.h"
#include "theme.h"
#include "viewport.h"
#include "workspace_mode.h"
#include "workspace_tabs.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

/** The travel box of a machine as shapes, from its corners: bit 0 of their number is x, bit 1 y and bit 2 z of the machine. */
void shape(TravelEnvelope::Machine &machine, const QJsonArray &corners) {
    std::array<render::Vec3, 8> points;
    for (int i = 0; i < 8; ++i) {
        const auto at = corners[i].toArray();
        points[i] = {at[0].toDouble(), at[1].toDouble(), at[2].toDouble()};
    }
    machine.low = machine.high = points[0];
    for (const auto &p : points) {
        machine.low = {std::min(machine.low.x, p.x), std::min(machine.low.y, p.y), std::min(machine.low.z, p.z)};
        machine.high = {std::max(machine.high.x, p.x), std::max(machine.high.y, p.y), std::max(machine.high.z, p.z)};
    }
    QJsonArray triangles;
    for (const auto &side : {std::array{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}}) // from outside, counter-clockwise
        for (const int corner : {side[0], side[1], side[2], side[0], side[2], side[3]})
            for (const auto &number : corners[corner].toArray())
                triangles.append(number);
    machine.box = print_meshes::surfaceOf(triangles, {}, {});
    render::Lines edges;
    for (int from = 0; from < 8; ++from)
        for (const int step : {1, 2, 4})
            if (!(from & step))
                edges.push_back({points[from], points[from | step]});
    const auto size = machine.high - machine.low;
    const double dash = std::clamp(std::sqrt(render::dot(size, size)) / 60, 0.2, 10.0);
    machine.edges = render::dashes(edges, dash, dash * 0.6);
}

} // namespace

TravelEnvelope::TravelEnvelope(const ModeHost &host)
    : m_project(host.project), m_viewport(host.viewport), m_tree(host.tree), m_workspaces(host.workspaces),
      m_reading([](const Asked &asked, const JobToken &token) { return Project::readApart(*asked.apart, token.flag()); },
                [](const Asked &) { return true; }, // a change of the model cancels it
                [this](const Asked &, const std::optional<QByteArray> &answer) {
                    if (answer)
                        take(*answer);
                }) {
    setParent(&host.owner);
    m_later.setSingleShot(true);
    connect(&m_later, &QTimer::timeout, this, &TravelEnvelope::read);
    const auto later = [this] {
        m_reading.cancel();
        m_later.start(0);
    };
    connect(&m_project, &Project::opened, this, [this] {
        m_off.clear();
        take({}); // the machines of the project before it
    });
    for (const auto moved : {&Project::opened, &Project::changed, &Project::rebuildMoved})
        connect(&m_project, moved, this, later);
    connect(&m_project, &Project::bodiesChanged, this, later);
    connect(&m_tree, &ModelTree::travelWanted, this, &TravelEnvelope::show);
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, [this] { m_viewport.update(); });
    m_viewport.addLayer(*this, Rank::TravelEnvelope);
    m_viewport.keep(*this);
    later();
}

TravelEnvelope::~TravelEnvelope() = default;

void TravelEnvelope::show(const QString &step, bool shown) {
    if (shown == isShown(step))
        return;
    if (shown)
        m_off.remove(step);
    else
        m_off.insert(step);
    tellTree();
    m_viewport.update();
}

/** Asks the core where the machines move, unless a rebuild runs, whose end asks again. */
void TravelEnvelope::read() {
    if (m_project.isClosed())
        return take({});
    const auto listed = m_project.query(u"inserted_parts"_s);
    const auto parts = listed ? QJsonDocument::fromJson(*listed).object()[QLatin1String("parts")].toArray() : QJsonArray();
    if (std::ranges::none_of(parts, [](const auto &part) { return part.toObject()[QLatin1String("machine")].toBool(); }))
        return take({}); // as in most projects: nothing is built for it
    if (m_project.rebuild().isRunning)
        return;
    if (auto apart = m_project.queryApart(u"machine_travel"_s, "{}"))
        m_reading.start({std::move(apart)});
}

void TravelEnvelope::take(const QByteArray &answer) {
    const auto machines = QJsonDocument::fromJson(answer).object()[QLatin1String("machines")].toArray();
    if (machines.isEmpty() && m_machines.isEmpty())
        return;
    m_machines.clear();
    for (const auto &value : machines) {
        const auto one = value.toObject();
        Machine machine{.step = one[QLatin1String("feature")].toString(), .name = one[QLatin1String("name")].toString(),
                        .inside = {}, .low = {}, .high = {}, .box = {}, .edges = {}, .label = {}};
        for (const auto &body : one[QLatin1String("inside")].toArray())
            machine.inside << body.toObject()[QLatin1String("name")].toString();
        shape(machine, one[QLatin1String("corners")].toArray());
        m_machines << std::move(machine);
    }
    tellTree();
    m_viewport.update();
}

void TravelEnvelope::tellTree() {
    QHash<QString, ModelTree::Travel> travel;
    for (const auto &machine : std::as_const(m_machines))
        travel.insert(machine.step, {.isShown = isShown(machine.step), .inside = machine.inside});
    m_tree.showTravel(travel);
}

void TravelEnvelope::draw(render::View &view, const ViewColours &colours) {
    if (m_workspaces.workspace() != WorkspaceSwitch::Model)
        return;
    const double ratio = m_viewport.devicePixelRatio();
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    for (auto &machine : m_machines) {
        if (!isShown(machine.step) || m_viewport.hidden().contains(machine.step.toStdString()))
            continue;
        const auto &tint = machine.inside.isEmpty() ? colours.reference : colours.ghostCheck;
        view.layers.push_back({.body = machine.box, .fill = colour(tint, 0.12F), .line = {}, .width = 1, .over = false});
        view.layers.push_back({.body = machine.edges, .fill = {}, .line = colour(tint, 1), .width = 1.5, .over = true});
        if (machine.inside.isEmpty())
            continue;
        if (!machine.label || ratio != m_ratio) // the others are made again when they are drawn
            machine.label = renderImage(valuePicture(tr("In the travel box: %1").arg(machine.inside.join(u", "_s)), false, ratio));
        const auto seen = view.camera.project({(machine.low.x + machine.high.x) / 2, (machine.low.y + machine.high.y) / 2, machine.high.z}, size);
        if (!view.camera.perspective || seen.depth > 0)
            view.labels.push_back({{std::round(seen.at.x * ratio - machine.label->width / 2.0), std::round(seen.at.y * ratio)}, machine.label});
    }
    m_ratio = ratio;
}
