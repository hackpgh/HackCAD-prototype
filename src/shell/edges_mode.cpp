#include "edges_mode.h"

#include "drawing.h"
#include "interface_scale.h"
#include "preview_ghost.h"
#include "project.h"
#include "render_image.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QApplication>
#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLineF>
#include <QMouseEvent>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;

/** The size of a badge at 100 %: small, so that it hides little of the model. */
constexpr QSize BADGE{22, 18};

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), 1}; }

render::Vec3 point(const float (&at)[3]) { return {at[0], at[1], at[2]}; }

} // namespace

EdgesMode::EdgesMode(const ModeHost &host) : ModelOperationMode(host), m_panel(new EdgesPanel(host.project, host.properties.parentWidget())) {
    setUp(u"edges"_s, *m_panel, host);
    alsoBuild(u"chamfer"_s);
    connect(m_panel, &EdgesPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &EdgesPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &EdgesPanel::insideWanted, this, &EdgesMode::takeInside);
    connect(m_panel, &EdgesPanel::edited, this, [this] {
        preview(); // R-FEAT-009 C1
        announce();
        m_viewport.update();
    });
    // What is worth a look stands in amber under the fields while the ghost that says it is the current one.
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        m_panel->warn(ghost().isFailed() ? QString() : ghost().check());
        m_panel->setAcceptable(!ghost().blocks());
        m_viewport.update(); // the picked edges turn red with a red ghost (S2)
    });
    opens(u"fillet"_s, u"edges"_s); // R-HIST-013
    opens(u"chamfer"_s, u"chamfer"_s);
    join(host.modes);
}

EdgesMode::~EdgesMode() = default;

/** A fillet or chamfer opened again: its groups, edges and sizes; the body is the one its edges were on. */
bool EdgesMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    const auto groups = settings[QLatin1String("groups")].toArray();
    if (groups.isEmpty())
        return false;
    m_panel->load(step[QLatin1String("type")].toString() == u"chamfer"_s, settings, step[QLatin1String("formulas")].toObject());
    m_part = step[QLatin1String("part")].toString();
    m_body = groups[0][QLatin1String("edges")][0][QLatin1String("feature")].toString();
    show();
    return true;
}

void EdgesMode::begin() {
    const bool keep = std::exchange(m_keep, false) && !m_body.isEmpty();
    if (!keep) {
        m_panel->reset();
        m_body.clear();
        m_part.clear();
    }
    m_panel->setChamfer(m_tools.active() == u"chamfer"_s); // F or C (I1); the edges stay (I3)
    m_panel->nameParts(true);
    m_panel->show();
    if (!keep) // edges selected before the tool are its first picks
        for (const auto &item : m_selection.items())
            if (item.kind == render::Kind::edge)
                pick(QString::fromStdString(item.body), item.number);
    show();
}

void EdgesMode::forget() {
    m_panel->nameParts(false);
    m_dragged = 0;
    m_badges.clear();
    // F after C, or C after F, ends one tool and starts the other at once: what was picked stays for it.
    m_keep = true;
    QTimer::singleShot(0, this, [this] {
        if (!isOn())
            m_keep = false;
    });
}

/** Asks a view of the core for edges; nothing, with the reason in the panel, when it has none. */
std::optional<QList<PickedEdge>> EdgesMode::asked(const QString &view, const QJsonObject &args) {
    QString why;
    const auto text = m_project.query(view, QJsonDocument(args).toJson(), &why);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (!text || answer.contains(QLatin1String("problem"))) {
        m_panel->refuse(text ? answer[QLatin1String("problem")].toString() : why);
        return std::nullopt;
    }
    const auto names = answer[QLatin1String("edges")].toArray();
    const auto numbers = answer[QLatin1String("numbers")].toArray();
    QList<PickedEdge> edges;
    for (qsizetype i = 0; i < names.size() && i < numbers.size(); ++i)
        edges.append({.name = names[i].toObject(), .number = std::uint32_t(numbers[i].toInt())});
    return edges;
}

/** Puts an edge, and with Tangent chain those that go on from it, into the active group; on another body it starts again there. */
void EdgesMode::pick(const QString &body, std::uint32_t edge) {
    if (body != m_body) {
        const bool chamfer = m_panel->isChamfer();
        m_panel->reset();
        m_panel->setChamfer(chamfer);
        m_body = body;
        m_part = partOf(body);
    }
    const QJsonObject args{{u"body"_s, body}, {u"edge"_s, double(edge)}, {u"chain"_s, m_panel->chain()}};
    if (const auto edges = asked(u"edge_pick"_s, args)) {
        m_panel->refuse({});
        m_panel->addEdges(*edges);
    }
}

/** Every inside edge of the body into the active group (E5). */
void EdgesMode::takeInside() {
    if (!isOn())
        return;
    if (m_body.isEmpty()) {
        m_panel->refuse(tr("Click an edge of the body first"));
        return;
    }
    if (const auto edges = asked(u"inside_edges"_s, QJsonObject{{u"body"_s, m_body}})) {
        m_panel->refuse(edges->isEmpty() ? tr("This body has no inside corners.") : QString());
        m_panel->addEdges(*edges);
    }
    show();
}

/** A click on an edge picks it, or takes it out when it is picked (C4, I2). */
bool EdgesMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto hit = m_viewport.scene().pick(m_viewport.camera(), size, {at.x(), at.y()}, scaled(render::Scene::REACH));
    if (!hit || hit->item.kind != render::Kind::edge)
        return true; // the faces are not picked while the tool is on
    const QString body = QString::fromStdString(hit->item.body);
    if (body == m_body && m_panel->groupOf(hit->item.number) >= 0)
        m_panel->removeEdge(hit->item.number);
    else
        pick(body, hit->item.number);
    show();
    return true;
}

/** The edge whose badge is under a point, other than `besides`; 0 when there is none. */
std::uint32_t EdgesMode::badgeAt(const QPointF &at, std::uint32_t besides) const {
    for (const auto &[edge, place] : m_badges)
        if (edge != besides && place.contains(at))
            return edge;
    return 0;
}

std::optional<QRectF> EdgesMode::badgeOf(std::uint32_t edge) const {
    for (const auto &[one, place] : m_badges)
        if (one == edge)
            return place;
    return std::nullopt;
}

/** A press on a badge starts to drag it (E9). */
bool EdgesMode::press(const QMouseEvent &event, bool twice) {
    if (!isOn() || twice || event.button() != Qt::LeftButton)
        return false;
    m_dragged = badgeAt(event.position());
    if (m_dragged == 0)
        return false;
    m_pressed = m_dragAt = event.position();
    return true;
}

bool EdgesMode::move(const QMouseEvent &event) {
    if (!isOn() || m_dragged == 0)
        return false;
    m_dragAt = event.position();
    m_viewport.update();
    return true;
}

/** Dropping a badge on another one moves its edge to that group; a click on a badge makes its group the active one. */
bool EdgesMode::release(const QMouseEvent &event) {
    const auto dragged = std::exchange(m_dragged, 0);
    if (!isOn() || dragged == 0)
        return false;
    if (QLineF(m_pressed, event.position()).length() < QApplication::startDragDistance()) {
        m_panel->setActiveGroup(m_panel->groupOf(dragged));
    } else if (const auto onto = badgeAt(event.position(), dragged)) {
        m_panel->moveEdge(dragged, m_panel->groupOf(onto));
    }
    show();
    return true;
}

/** Opens the panel over a narrow window once an edge is picked, and shows the ghost. */
void EdgesMode::show() {
    if (!isOn())
        return;
    if (m_panel->edgeCount() == 0) { // no ghost, and nothing to say about one
        m_panel->warn({});
        m_panel->setAcceptable(true);
    }
    if (openOver(m_panel->edgeCount() > 0))
        m_panel->enter();
    preview();
    announce();
    m_viewport.update();
}

std::shared_ptr<const render::Image> EdgesMode::badge(QChar letter, double ratio) {
    const std::pair key{letter, ratio};
    for (const auto &[made, picture] : m_pictures)
        if (made == key)
            return picture;
    m_pictures.emplace_back(key, renderImage(groupBadge(letter, BADGE, ratio)));
    return m_pictures.back().second;
}

/** Each picked edge in the colour of its group, red while the ghost is (S2), with a badge of its letter beside its middle (E9). */
void EdgesMode::draw(render::View &view, const ViewColours &colours) {
    m_badges.clear();
    if (!isOn())
        return;
    drawGhost(view, colours);
    view.selected.clear(); // the picks are drawn in the colours of their groups
    const auto *body = m_viewport.scene().find(m_body.toStdString());
    if (!body)
        return;
    const bool failed = ghost().isCurrent() && ghost().isFailed();
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const double ratio = m_viewport.devicePixelRatio();
    const QSizeF place = QSizeF(scaled(BADGE));
    std::vector<render::Label> dragged;
    for (int group = 0; group < m_panel->groupCount(); ++group) {
        const QChar letter = m_panel->letter(group);
        render::Drawing lines(render::Plane{});
        for (const auto &edge : m_panel->edges(group)) {
            if (edge.number >= body->edges.size() || body->edges[edge.number].count == 0)
                continue;
            const auto range = body->edges[edge.number];
            for (std::uint32_t i = range.first; i < range.first + range.count; ++i)
                lines.line_in_space({point(body->segments[i].from), point(body->segments[i].to)});
            const auto &middle = body->segments[range.first + range.count / 2];
            const render::Vec3 at{(middle.from[0] + middle.to[0]) / 2.0, (middle.from[1] + middle.to[1]) / 2.0,
                                  (middle.from[2] + middle.to[2]) / 2.0};
            const auto seen = view.camera.project(at, size);
            if (view.camera.perspective && seen.depth <= 0)
                continue;
            // Beside the middle of the edge, up and to the right, so that the edge stays there to be clicked (I2).
            const QPointF gap(scaled(3), -scaled(3));
            QRectF box(QPointF(seen.at.x, seen.at.y - place.height()) + gap, place);
            if (edge.number == m_dragged)
                box.moveCenter(m_dragAt);
            m_badges.emplace_back(edge.number, box);
            render::Label label{{std::round(box.left() * ratio), std::round(box.top() * ratio)}, badge(letter, ratio)};
            (edge.number == m_dragged ? dragged : view.labels).push_back(label);
        }
        const auto line = failed ? colours.ghostFailed : EdgesPanel::colourOf(letter);
        if (auto body = lines.body()) // none for the edges of a step opened again, which are not on the shown body (load())
            view.layers.push_back({.body = std::move(body), .fill = {}, .line = colour(line), .width = 3, .over = true});
    }
    view.labels.insert(view.labels.end(), dragged.begin(), dragged.end()); // the dragged badge over the others
}

std::optional<QString> EdgesMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->edgeCount() == 0)
        return tr("Click the edges to round"); // S1
    return tr("Click more edges · Click a picked edge to take it out · Drag a badge onto another to move its edge · Enter adds the step");
}

bool EdgesMode::hintIsNeeded() const { return isOn() && m_panel->edgeCount() == 0; }

bool EdgesMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> EdgesMode::command(QString *why) const {
    if (m_part.isEmpty() || m_panel->edgeCount() == 0) {
        if (why)
            *why = tr("Click the edges to round");
        return std::nullopt;
    }
    auto args = m_panel->arguments();
    args.insert(u"part"_s, m_part);
    return Command{.type = m_panel->isChamfer() ? u"add_chamfer"_s : u"add_fillet"_s, .args = args};
}

void EdgesMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString EdgesMode::saying(const QString &name) const { return tr("%1 added").arg(name); }
