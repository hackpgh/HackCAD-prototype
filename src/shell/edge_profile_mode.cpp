#include "edge_profile_mode.h"

#include "drawing.h"
#include "edge_pick.h"
#include "interface_scale.h"
#include "preview_ghost.h"
#include "project.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>

#include <cstdint>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_L1;
using Qt::StringLiterals::operator""_s;

render::Vec3 point(const float (&at)[3]) { return {at[0], at[1], at[2]}; }

/** Adds an edge of a body to a drawing; nothing for an edge it does not have. */
void line(render::Drawing &lines, const render::Body &body, std::uint32_t edge) {
    if (edge == 0 || edge >= body.edges.size())
        return;
    const auto range = body.edges[edge];
    for (std::uint32_t i = range.first; i < range.first + range.count; ++i)
        lines.line_in_space({point(body.segments[i].from), point(body.segments[i].to)});
}

} // namespace

EdgeProfileMode::EdgeProfileMode(const ModeHost &host)
    : ModelOperationMode(host), m_panel(new EdgeProfilePanel(host.project, host.properties.parentWidget())) {
    setUp(u"edge_profile"_s, *m_panel, host);
    opens(u"edge_profile"_s, u"edge_profile"_s); // R-HIST-013
    connect(m_panel, &EdgeProfilePanel::accepted, this, [this] { commit(); });
    connect(m_panel, &EdgeProfilePanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &EdgeProfilePanel::clearWanted, this, [this] {
        m_panel->clearEdges();
        show();
    });
    connect(m_panel, &EdgeProfilePanel::edited, this, [this] {
        preview(); // R-FEAT-009 C1
        announce();
        m_viewport.update();
    });
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        m_panel->warn(ghost().isFailed() ? QString() : ghost().check());
        m_panel->setAcceptable(!ghost().blocks());
        m_viewport.update(); // the corner that is too tight in red (S3)
    });
    join(host.modes);
}

EdgeProfileMode::~EdgeProfileMode() = default;

void EdgeProfileMode::begin() {
    m_panel->reset();
    m_body.clear();
    m_part.clear();
    m_panel->nameParts(true);
    m_panel->show();
    for (const auto &item : m_selection.items()) // edges selected before the tool are its first picks
        if (item.kind == render::Kind::edge)
            pick(QString::fromStdString(item.body), item.number);
    readSketches();
    show();
}

void EdgeProfileMode::forget() { m_panel->nameParts(false); }

/** An edge profile opened again: its settings and edges; the body is the one its edges are on. */
bool EdgeProfileMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    m_part = step[QLatin1String("part")].toString();
    readSketches();
    m_panel->load(m_project, settings, step[QLatin1String("formulas")].toObject());
    m_body = settings[QLatin1String("edges")][0][QLatin1String("feature")].toString();
    show();
    return true;
}

/** The sketches of the part of the edges, or of every part while no edge is picked, newest first: the profile is drawn last as a rule. */
void EdgeProfileMode::readSketches() {
    QList<std::pair<QString, QString>> sketches;
    for (const auto &part : m_project.parts()) {
        if (!m_part.isEmpty() && part.id != m_part)
            continue;
        for (const auto &feature : part.features)
            if (feature.type == QLatin1String("sketch"))
                sketches.prepend({feature.id, feature.name});
    }
    m_panel->setSketches(sketches);
}

/** The edge and those that go on from it smoothly (E2); nothing, with the reason in the panel, when the core has none. */
std::optional<QList<PickedEdge>> EdgeProfileMode::chainOf(const QString &body, std::uint32_t edge) {
    const QJsonObject args{{u"body"_s, body}, {u"edge"_s, double(edge)}, {u"chain"_s, true}};
    QString why;
    const auto edges = edge_pick::ask(m_project, u"edge_pick"_s, args, &why);
    if (!edges)
        m_panel->refuse(why);
    return edges;
}

/** Puts an edge and its chain into the panel; on another body it starts again there, with the sketches of its part. */
void EdgeProfileMode::pick(const QString &body, std::uint32_t edge) {
    if (body != m_body) {
        m_panel->clearEdges();
        m_body = body;
        m_part = partOf(body);
        readSketches();
    }
    if (const auto edges = chainOf(body, edge)) {
        m_panel->refuse({});
        m_panel->addEdges(*edges);
    }
}

/** A click on an edge picks it with its chain, or takes the chain out when it is picked (E2). */
bool EdgeProfileMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    return edge_pick::takeClick(m_viewport, at, [this](const edge_pick::Hit &hit) {
        if (hit.body == m_body && m_panel->hasEdge(hit.number)) {
            if (const auto chain = chainOf(hit.body, hit.number))
                m_panel->removeEdges(*chain);
        } else {
            pick(hit.body, hit.number);
        }
        show();
    }, [this](const QString &why) { refuse(why); });
}

/** Opens the panel over a narrow window once an edge is picked, and shows the ghost (I2). */
void EdgeProfileMode::show() {
    if (!isOn())
        return;
    if (m_panel->edges().isEmpty()) {
        m_panel->warn({});
        m_panel->setAcceptable(true);
    }
    present(!m_panel->edges().isEmpty(), [this] { m_panel->enter(); });
}

/** The ghost; the picked edges in the accent colour, and the corner too tight for the profile in red (S3). */
void EdgeProfileMode::draw(render::View &view, const ViewColours &colours) {
    const auto *body = drawGhostOn(view, colours, m_body);
    if (!body)
        return;
    view.selected.clear(); // the picks are drawn here
    render::Drawing picked(render::Plane{}), failed(render::Plane{});
    for (const auto &edge : m_panel->edges())
        line(picked, *body, edge.number);
    if (ghost().isCurrent() && ghost().isFailed())
        line(failed, *body, ghost().failedElement());
    drawOutlines(view, colours, picked, failed, 4);
}

std::optional<QString> EdgeProfileMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->sketch().isEmpty())
        return tr("Pick a profile sketch, or sketch a new one"); // S1
    if (m_panel->edges().isEmpty())
        return tr("Click the edges to run the profile along");
    return tr("Click more edges · Click a picked edge to take its chain out · Enter adds the step");
}

bool EdgeProfileMode::hintIsNeeded() const { return isOn() && (m_panel->sketch().isEmpty() || m_panel->edges().isEmpty()); }

std::optional<bool> EdgeProfileMode::hasOwnPick(const QString &what) const {
    if (what == "sketch"_L1)
        return !m_panel->sketch().isEmpty();
    return what == "edges"_L1 ? std::optional(!m_panel->edges().isEmpty()) : std::nullopt;
}

bool EdgeProfileMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> EdgeProfileMode::command(QString *why) const {
    QString missing;
    if (m_panel->sketch().isEmpty())
        missing = tr("Pick a profile sketch, or sketch a new one");
    else if (m_part.isEmpty() || m_panel->edges().isEmpty())
        missing = tr("Click the edges to run the profile along");
    if (lacks(missing, why))
        return std::nullopt;
    auto args = m_panel->arguments();
    args.insert(u"part"_s, m_part);
    return Command{.type = u"add_edge_profile"_s, .args = args};
}

void EdgeProfileMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString EdgeProfileMode::saying(const QString &name) const { return tr("%1 added").arg(name); }
