#include "print_feature_mode.h"

#include "edge_pick.h"
#include "preview_ghost.h"
#include "project.h"
#include "region_pick.h"
#include "selection.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace {

using Qt::StringLiterals::operator""_s;

} // namespace

PrintFeatureMode::PrintFeatureMode(const ModeHost &host)
    : ModelOperationMode(host), m_panel(new PrintFeaturePanel(host.project, host.properties.parentWidget())) {
    setUp(u"print_features"_s, *m_panel, host);
    opens(u"snap_fit"_s, u"print_features"_s); // R-HIST-013
    opens(u"living_hinge"_s, u"print_features"_s);
    opens(u"spring"_s, u"print_features"_s);
    opens(u"diffuser"_s, u"print_features"_s);
    connect(m_panel, &PrintFeaturePanel::accepted, this, [this] { commit(); });
    connect(m_panel, &PrintFeaturePanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &PrintFeaturePanel::edited, this, [this] {
        preview();
        announce();
        m_viewport.update();
    });
    connect(m_panel, &PrintFeaturePanel::bodyCleared, this, [this](int which) {
        if (which == 0) // the second becomes the first, so that the one left is always the first
            m_bodies[0] = m_bodies[1];
        m_bodies[1].clear();
        if (m_bodies[0].isEmpty())
            m_part.clear();
        show();
    });
    connect(m_panel, &PrintFeaturePanel::edgeCleared, this, [this] {
        m_edge = {};
        m_panel->setEdge({});
        show();
    });
    connect(m_panel, &PrintFeaturePanel::testFitWanted, this, [this] { // E6: the pieces of SCR-MODEL-09 for the first body
        const auto first = m_bodies[0];
        m_tools.endActive();
        if (!first.isEmpty())
            m_selection.set({render::Item{.body = first.toStdString(), .kind = render::Kind::body, .number = 0}});
        m_tools.start(u"fits"_s);
    });
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (isOn() && ghost().isCurrent())
            m_panel->setAcceptable(!ghost().blocks());
    });
    join(host.modes);
}

PrintFeatureMode::~PrintFeatureMode() = default;

void PrintFeatureMode::begin() {
    m_panel->reset();
    m_bodies = {};
    m_part.clear();
    m_edge = {};
    readSizes();
    m_panel->nameParts(true);
    m_panel->show();
    for (const auto &item : m_selection.items()) // the bodies selected first, in their order; an edge for a diffuser
        if (item.kind == render::Kind::body || item.kind == render::Kind::face)
            useBody(QString::fromStdString(item.body));
        else if (item.kind == render::Kind::edge && m_edge.isEmpty())
            pickEdge(QString::fromStdString(item.body), item.number);
    if (!m_edge.isEmpty() && m_bodies[0].isEmpty())
        m_panel->setKind(u"diffuser"_s);
    show();
}

/** E5: the clearance and the thinnest strip of the printer chosen. */
void PrintFeatureMode::readSizes() {
    if (const auto text = m_project.query(u"print_feature_sizes"_s))
        m_panel->suggest(QJsonDocument::fromJson(*text).object());
}

/** A step opened again: its settings, with the two bodies it joins. */
bool PrintFeatureMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    readSizes();
    m_panel->load(m_project, step[QLatin1String("type")].toString(), settings, step[QLatin1String("formulas")].toObject());
    m_part = step[QLatin1String("part")].toString();
    m_edge = settings[QLatin1String("edge")].toObject();
    if (!m_edge.isEmpty())
        m_panel->setEdge(tr("Edge of %1").arg(bodyName(m_edge[QLatin1String("feature")].toString())));
    const auto keys = m_panel->bodyKeys();
    for (std::size_t i = 0; i < keys.size(); ++i)
        m_bodies.at(i) = settings[keys.at(i)].toString();
    show();
    return true;
}

void PrintFeatureMode::forget() { m_panel->nameParts(false); }

/** The first empty place takes the body; with both taken, the second is replaced. The same body twice is not taken. */
void PrintFeatureMode::useBody(const QString &body) {
    if (body.isEmpty() || body == m_bodies[0] || body == m_bodies[1])
        return;
    if (m_bodies[0].isEmpty()) {
        m_bodies[0] = body;
        m_part = partOf(body);
    } else {
        m_bodies[1] = body;
    }
}

/** E4: the edge, named as the core names it, and the part of its body; S4 when the core cannot name it. */
void PrintFeatureMode::pickEdge(const QString &body, std::uint32_t number) {
    QString why;
    const auto edges = edge_pick::ask(m_project, u"edge_pick"_s, {{u"body"_s, body}, {u"edge"_s, double(number)}, {u"chain"_s, false}}, &why);
    if (!edges || edges->isEmpty()) {
        m_panel->refuse(why.isEmpty() ? tr("Pick the edge of a closed opening") : why);
        return;
    }
    m_edge = edges->front().name;
    m_part = partOf(body);
    m_panel->setEdge(tr("Edge of %1").arg(bodyName(body)));
}

QString PrintFeatureMode::bodyName(const QString &body) const {
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == body)
                return feature.name.isEmpty() ? body : feature.name;
    return body;
}

/** The names of the bodies, and for a hinge the gap between them, the largest distance along an axis between their boxes (E2). */
void PrintFeatureMode::showBodies() {
    m_panel->setBodies(m_bodies[0].isEmpty() ? QString() : bodyName(m_bodies[0]), m_bodies[1].isEmpty() ? QString() : bodyName(m_bodies[1]));
    const auto *a = m_bodies[0].isEmpty() ? nullptr : m_viewport.scene().find(m_bodies[0].toStdString());
    const auto *b = m_bodies[1].isEmpty() ? nullptr : m_viewport.scene().find(m_bodies[1].toStdString());
    if (!a || !b) {
        m_panel->setGap({});
        return;
    }
    const double gap = std::max({b->bounds.low.x - a->bounds.high.x, a->bounds.low.x - b->bounds.high.x, b->bounds.low.y - a->bounds.high.y,
                                 a->bounds.low.y - b->bounds.high.y, b->bounds.low.z - a->bounds.high.z, a->bounds.low.z - b->bounds.high.z});
    m_panel->setGap(tr("%1 mm").arg(QString::number(std::max(gap, 0.0), 'g', 4)));
}

bool PrintFeatureMode::click(const QPointF &at) {
    const bool on = isOn();
    if (on && diffuser())
        return edge_pick::takeClick(m_viewport, at, [this](const edge_pick::Hit &hit) {
            pickEdge(hit.body, hit.number);
            show();
        }, [this](const QString &why) { refuse(why); });
    if (on) { // a click on a face takes its body; elsewhere it changes nothing
        if (const auto hit = faceAt(m_viewport, at); hit.has_value())
            useBody(QString::fromStdString(hit->item.body));
        show();
    }
    return on;
}

/** Opens the panel over a narrow window once there is a body, and shows the ghost once there are two. */
void PrintFeatureMode::show() {
    if (!isOn())
        return;
    showBodies();
    const bool both = diffuser() ? !m_edge.isEmpty() : !m_bodies[0].isEmpty() && !m_bodies[1].isEmpty();
    if (!both)
        m_panel->setAcceptable(true);
    present(both, [this] { m_panel->enter(); });
}

void PrintFeatureMode::draw(render::View &view, const ViewColours &colours) {
    if (isOn())
        drawGhost(view, colours);
}

std::optional<QString> PrintFeatureMode::hint() const {
    if (!isOn())
        return {};
    const auto kind = m_panel->kind();
    if (kind == u"diffuser"_s)
        return m_edge.isEmpty() ? tr("Click an edge round the opening to fill") : tr("Type the sizes · Enter adds the diffuser");
    if (m_bodies[0].isEmpty())
        return kind == u"snap_fit"_s       ? tr("Click the body with the hooks")
               : kind == u"living_hinge"_s ? tr("Click the first body")
                                           : tr("Click the moving body");
    if (m_bodies[1].isEmpty())
        return tr("Now click the body it moves against"); // S1
    return tr("Type the sizes · Enter adds the step");
}

bool PrintFeatureMode::hintIsNeeded() const { return isOn() && (diffuser() ? m_edge.isEmpty() : m_bodies[1].isEmpty()); }

bool PrintFeatureMode::diffuser() const { return m_panel->kind() == u"diffuser"_s; }

bool PrintFeatureMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> PrintFeatureMode::command(QString *why) const {
    if (diffuser()) {
        if (m_edge.isEmpty() || m_part.isEmpty()) {
            if (why)
                *why = tr("Click an edge round the opening to fill");
            return std::nullopt;
        }
        auto args = m_panel->arguments();
        args.insert(u"part"_s, m_part);
        args.insert(u"edge"_s, m_edge);
        return Command{.type = m_panel->commandType(), .args = args};
    }
    if (m_bodies[0].isEmpty() || m_bodies[1].isEmpty() || m_part.isEmpty()) {
        if (why)
            *why = m_bodies[0].isEmpty() ? tr("Click the first body") : tr("Now click the body it moves against");
        return std::nullopt;
    }
    auto args = m_panel->arguments();
    args.insert(u"part"_s, m_part);
    const auto keys = m_panel->bodyKeys();
    for (std::size_t i = 0; i < keys.size(); ++i)
        args.insert(keys.at(i), m_bodies.at(i));
    return Command{.type = m_panel->commandType(), .args = args};
}

void PrintFeatureMode::refuse(const QString &reason) { m_panel->refuse(reason); }

/** A1: what was added, between which bodies. */
QString PrintFeatureMode::saying(const QString &name) const {
    if (diffuser())
        return tr("%1 added in the opening of %2").arg(name, bodyName(m_edge[QLatin1String("feature")].toString()));
    return tr("%1 added between %2 and %3").arg(name, bodyName(m_bodies[0]), bodyName(m_bodies[1]));
}
