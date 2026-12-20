#include "shell_mode.h"

#include "drawing.h"
#include "preview_ghost.h"
#include "project.h"
#include "region_pick.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), 1}; }

render::Vec3 point(const float (&at)[3]) { return {at[0], at[1], at[2]}; }

/** Adds the edges around a face of a body to a drawing; nothing for a face it does not have. */
void outline(render::Drawing &lines, const render::Body &body, std::uint32_t face) {
    if (face == 0 || face >= body.face_edges.size())
        return;
    for (const auto edge : body.face_edges[face]) {
        if (edge >= body.edges.size())
            continue;
        const auto range = body.edges[edge];
        for (std::uint32_t i = range.first; i < range.first + range.count; ++i)
            lines.line_in_space({point(body.segments[i].from), point(body.segments[i].to)});
    }
}

/** The middle of a face of a body and the way it looks out, from the corners of its triangles; nothing for a face it does not have. */
std::optional<std::pair<render::Vec3, render::Vec3>> middleOf(const render::Body &body, std::uint32_t face) {
    if (face == 0 || face >= body.faces.size() || body.faces[face].count == 0)
        return std::nullopt;
    const auto range = body.faces[face];
    render::Vec3 sum{0, 0, 0}, out{0, 0, 0};
    for (std::uint32_t i = range.first; i < range.first + range.count; ++i) {
        const auto &corner = body.vertices[body.triangles[i]];
        sum = sum + point(corner.position);
        out = out + point(corner.normal);
    }
    const double length = render::length(out);
    if (length < 1e-9)
        return std::nullopt;
    return std::pair{sum * (1.0 / range.count), out * (1 / length)};
}

} // namespace

ShellMode::ShellMode(const ModeHost &host) : ModelOperationMode(host), m_panel(new ShellPanel(host.project, host.properties.parentWidget())) {
    setUp(u"shell"_s, *m_panel, host);
    alsoBuild(u"draft"_s);
    opens(u"shell"_s, u"shell"_s); // R-HIST-013
    opens(u"draft"_s, u"draft"_s);
    connect(m_panel, &ShellPanel::accepted, this, [this] { commit(); });
    connect(m_panel, &ShellPanel::cancelled, this, [this] { m_tools.endActive(); });
    connect(m_panel, &ShellPanel::clearWanted, this, [this] {
        m_panel->clearFaces();
        show();
    });
    connect(m_panel, &ShellPanel::edited, this, [this] {
        preview(); // R-FEAT-009 C1
        announce();
        m_viewport.update();
    });
    // The section follows the ghost; a red one keeps the shape of the last that could be built (S2).
    connect(&ghost(), &PreviewGhost::changed, this, [this] {
        if (!isOn() || !ghost().isCurrent())
            return;
        if (!m_panel->isDraft() && !ghost().isFailed())
            m_panel->cut(m_viewport.scene().find(m_body.toStdString()), ghost().body().get());
        m_panel->warn(ghost().isFailed() ? QString() : ghost().check());
        m_panel->setAcceptable(!ghost().blocks());
        m_viewport.update(); // the thinnest place, or the face that cannot lean, in red
    });
    join(host.modes);
}

ShellMode::~ShellMode() = default;

void ShellMode::begin() {
    m_panel->reset();
    m_panel->setDraft(m_tools.active() == u"draft"_s);
    m_body.clear();
    m_part.clear();
    m_arrow.forget();
    m_panel->nameParts(true);
    m_panel->show();
    // I1: a body selected first is the one to hollow, faces selected first are its first picks.
    for (const auto &item : m_selection.items()) {
        if (item.kind == render::Kind::body && !m_panel->isDraft())
            useBody(QString::fromStdString(item.body));
        else if (item.kind == render::Kind::face)
            pick(item);
    }
    show();
}

/** A shell or draft opened again: its settings and faces; the body is the one it hollows, or that of its first face. */
bool ShellMode::load(const QJsonObject &step) {
    const auto settings = step[QLatin1String("settings")].toObject();
    const bool draft = step[QLatin1String("type")].toString() == u"draft"_s;
    m_panel->load(m_project, draft, settings, step[QLatin1String("formulas")].toObject());
    m_part = step[QLatin1String("part")].toString();
    m_body = settings[QLatin1String("body")].toString(settings[QLatin1String("faces")][0][QLatin1String("feature")].toString());
    show();
    return true;
}

void ShellMode::forget() {
    m_panel->nameParts(false);
    m_arrow.forget();
    m_tip.reset();
}

void ShellMode::useBody(const QString &body) {
    if (body == m_body)
        return;
    if (!m_body.isEmpty())
        m_panel->clearFaces(); // faces of one body only
    m_body = body;
    m_part = partOf(body);
}

/** A face to leave open or to lean, or taken out again; with "A face…" the one the pull goes from. */
void ShellMode::pick(const render::Item &face) {
    const bool pull = m_panel->isDraft() && m_panel->picksPull();
    QString why;
    const auto name = faceName(face, &why, pull); // the pull goes from a flat face; any face may be open or lean
    if (!name || name->isEmpty()) {
        m_panel->refuse(why);
        return;
    }
    m_panel->refuse({});
    useBody(QString::fromStdString(face.body));
    const PickedFace picked{.name = *name, .number = face.number};
    if (pull)
        m_panel->setPullFace(picked);
    else
        m_panel->toggleFace(picked);
}

/** A click on the arrow turns the pull round (E8); a click on a face picks it or takes it out (E2, E6). */
bool ShellMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    if (m_panel->isDraft() && m_arrow.isOn(at, m_viewport.camera(), size, 0)) {
        m_panel->flip();
        show();
        return true;
    }
    if (const auto hit = faceAt(m_viewport, at))
        pick(hit->item);
    show();
    return true;
}

/** Opens the panel over a narrow window once there is a body, and shows the ghost. */
void ShellMode::show() {
    if (!isOn())
        return;
    if (m_body.isEmpty()) {
        m_panel->warn({});
        m_panel->setAcceptable(true);
    }
    if (openOver(!m_body.isEmpty()))
        m_panel->enter();
    preview();
    announce();
    m_viewport.update();
}

/** The arrow of the pull direction on the side of the body it points to, or on the face it goes from. */
void ShellMode::placeArrow() {
    m_arrow.forget();
    const auto *body = m_viewport.scene().find(m_body.toStdString());
    if (!body || !m_panel->isDraft())
        return;
    const double way = m_panel->isFlipped() ? -1 : 1;
    if (m_panel->pull() == u"face"_s) {
        if (const auto face = middleOf(*body, m_panel->pullFace().number))
            m_arrow.place(face->first, face->second * -way); // into the body from the face (R-FEAT-015 C2)
        return;
    }
    const std::array<std::pair<QString, render::Vec3>, 3> normals{
        {{u"top"_s, {0, 0, 1}}, {u"front"_s, {0, -1, 0}}, {u"right"_s, {1, 0, 0}}}};
    for (const auto &[plane, normal] : normals)
        if (plane == m_panel->pull()) {
            const auto direction = normal * way;
            const auto half = (body->bounds.high - body->bounds.low) * 0.5;
            const double reach = std::abs(direction.x) * half.x + std::abs(direction.y) * half.y + std::abs(direction.z) * half.z;
            m_arrow.place((body->bounds.low + body->bounds.high) * 0.5 + direction * reach, direction);
        }
}

std::optional<QPointF> ShellMode::arrowTip() const { return m_tip; }

/** The ghost; the picked faces outlined, the one where the step fails in red (S2, S3); the pull arrow of a draft. */
void ShellMode::draw(render::View &view, const ViewColours &colours) {
    m_tip.reset();
    if (!isOn())
        return;
    drawGhost(view, colours);
    const auto *body = m_viewport.scene().find(m_body.toStdString());
    if (!body)
        return;
    render::Drawing picked(render::Plane{}), failed(render::Plane{});
    for (const auto &face : m_panel->faces())
        outline(picked, *body, face.number);
    if (ghost().isCurrent() && ghost().isFailed())
        outline(failed, *body, ghost().failedElement());
    if (auto lines = picked.body())
        view.layers.push_back({.body = std::move(lines), .fill = {}, .line = colour(colours.accent), .width = 3, .over = true});
    if (auto lines = failed.body())
        view.layers.push_back({.body = std::move(lines), .fill = {}, .line = colour(colours.ghostFailed), .width = 3, .over = true});
    placeArrow();
    if (!m_arrow.isPlaced())
        return;
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    m_arrow.draw(view, colours, size, m_viewport.devicePixelRatio(), 0, tr("Pull"), false);
    const auto tip = m_arrow.tip(view.camera, size, 0);
    m_tip = QPointF(tip.x, tip.y);
}

std::optional<QString> ShellMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->isDraft()) {
        if (m_panel->faces().isEmpty())
            return tr("Click the faces to lean");
        if (m_panel->picksPull())
            return tr("Click the face the mould comes off");
        return tr("Click more faces · Click the arrow to turn the pull round · Enter adds the step");
    }
    if (m_panel->faces().isEmpty())
        return tr("Click the faces to leave open"); // S1
    return tr("Click more faces to leave open · Click an open face to close it · Enter adds the step");
}

bool ShellMode::hintIsNeeded() const { return isOn() && m_panel->faces().isEmpty(); }

bool ShellMode::readFields() { return m_panel->read(); }

std::optional<ModelOperationMode::Command> ShellMode::command(QString *why) const {
    const bool draft = m_panel->isDraft();
    QString missing;
    if (m_part.isEmpty())
        missing = draft ? tr("Click the faces to lean") : tr("Click the faces to leave open");
    else if (draft && m_panel->faces().isEmpty())
        missing = tr("Click the faces to lean");
    else if (draft && m_panel->picksPull())
        missing = tr("Click the face the mould comes off");
    if (!missing.isEmpty()) {
        if (why)
            *why = missing;
        return std::nullopt;
    }
    auto args = m_panel->arguments();
    args.insert(u"part"_s, m_part);
    if (!draft)
        args.insert(u"body"_s, m_body);
    return Command{.type = draft ? u"add_draft"_s : u"add_shell"_s, .args = args};
}

void ShellMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString ShellMode::saying(const QString &name) const { return tr("%1 added").arg(name); }
