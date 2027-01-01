#include "sketch_copy_mode.h"

#include "drawing.h"
#include "interface_scale.h"
#include "model_tree.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "sketch_in_place.h"
#include "sketch_links.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "sketch_placement.h"
#include "sketch_shelf.h"
#include "theme.h"
#include "timeline.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QFrame>
#include <QJsonArray>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QPushButton>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr double GHOST_WIDTH = 1.5;
constexpr double POINT_MARK = 4; // pixels at 100 %: half the size of the cross that shows a point

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

bool isHelp(const QJsonObject &entity) { return entity[QLatin1String("construction")].toBool(); }

/** The nearest point of a line through points. */
render::Vec2 nearestOn(const std::vector<render::Vec2> &line, const render::Vec2 &point) {
    render::Vec2 best = line.front();
    double nearest = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i + 1 < line.size(); ++i) {
        const auto way = line[i + 1] - line[i];
        const double along = dot(way, way) > 0 ? std::clamp(dot(point - line[i], way) / dot(way, way), 0.0, 1.0) : 0.0;
        const auto at = line[i] + way * along;
        if (const double away = length(point - at); away < nearest) {
            nearest = away;
            best = at;
        }
    }
    return best;
}

} // namespace

SketchCopyMode::SketchCopyMode(const ModeHost &host) : QObject(&host.owner), m_project(host.project), m_view(host.viewport), m_tools(host.tools), m_links(host.timeline.links()), m_sketches(host.modes.find<SketchPart>()) {
    host.viewport.addLayer(*this, Rank::ModelTool);
    host.viewport.keep(*this);
    m_handles = new QFrame;
    nameScreenPart(*m_handles, QLatin1StringView("SCR-SKETCH-06.E6"), tr("Placing the copy"));
    auto *row = new QHBoxLayout(m_handles);
    row->setContentsMargins(0, 0, 0, 0);
    m_anchorLabel = new QLabel(tr("Anchor"));
    row->addWidget(m_anchorLabel);
    m_anchorList = new QComboBox;
    m_anchorList->setObjectName(QStringLiteral("copyAnchor"));
    m_anchorList->setAccessibleName(tr("Anchor of the copy"));
    m_anchorList->setFocusPolicy(Qt::NoFocus); // the keys stay with the view
    row->addWidget(m_anchorList);
    connect(m_anchorList, &QComboBox::activated, this, [this](int index) {
        m_anchor = std::size_t(std::max(index, 0));
        changed();
    });
    const auto button = [&](const QString &name, const QString &text, void (SketchCopyMode::*does)()) {
        auto *one = new QPushButton(text);
        one->setObjectName(name);
        one->setFocusPolicy(Qt::NoFocus);
        connect(one, &QPushButton::clicked, this, does);
        row->addWidget(one);
    };
    button(QStringLiteral("copyRotate"), tr("Rotate 90°"), &SketchCopyMode::rotate);
    button(QStringLiteral("copyMirror"), tr("Mirror"), &SketchCopyMode::mirror);
    auto *ok = new QPushButton(tr("OK"));
    ok->setObjectName(QStringLiteral("copyOk"));
    ok->setFocusPolicy(Qt::NoFocus);
    connect(ok, &QPushButton::clicked, this, [this] { accept(); });
    row->addWidget(ok);
    m_handles->hide();
    host.hintRow.insertWidget(1, m_handles); // right after the hint, so that the bodies button stays at the right end (R-SKT-048)
    connect(&host.tree.shelf(), &SketchShelf::copyWanted, this, &SketchCopyMode::begin);
    connect(&host.tree.shelf(), &SketchShelf::linkWanted, this, &SketchCopyMode::beginLinked);
    connect(&host.timeline, &Timeline::partShown, &host.tree.shelf(), &SketchShelf::setPart);
    host.tree.shelf().setPart(host.timeline.part());
    connect(&host.timeline.links(), &SketchLinks::placeWanted, this, &SketchCopyMode::placeAgain);
    connect(&host.tree.links(), &SketchLinks::placeWanted, this, &SketchCopyMode::placeAgain);
    host.viewport.installEventFilter(this); // after the menu of the faces, so that this is asked first
    join(host.modes);
}

SketchCopyMode::~SketchCopyMode() { delete m_handles; }

void SketchCopyMode::begin(const QString &sketch) {
    m_source = readSketch(m_project, sketch);
    if (!m_source)
        return cancel();
    m_step = Step::face;
    m_linked = false;
    m_again.clear();
    m_turns = 0;
    m_mirrored = false;
    m_problem.clear();
    fillAnchors();
    m_view.setFocus();
    changed();
}

void SketchCopyMode::beginLinked(const QString &sketch) {
    begin(sketch);
    m_linked = isActive();
    changed();
}

void SketchCopyMode::placeAgain(const QString &instance) {
    const auto link = linkOf(m_project, instance);
    const auto now = readSketch(m_project, instance);
    m_source = link && now ? readSketch(m_project, link.sketch) : std::nullopt;
    if (!m_source)
        return cancel();
    const auto anchor = link.placement[QLatin1String("anchor")].toObject();
    m_linked = true;
    m_again = instance;
    m_part = now->part;
    m_plane = now->place;
    m_points = {{0, 0}};
    m_edges.clear();
    m_anchors = {{anchor, readPoint(anchor[QLatin1String("at")]), {}}}; // the one that it has; the core keeps it
    m_anchor = 0;
    m_position = readPoint(link.placement[QLatin1String("position")]);
    m_turns = link.placement[QLatin1String("rotation")].toInt();
    m_mirrored = link.placement[QLatin1String("mirrored")].toBool();
    m_problem.clear();
    m_step = Step::place;
    m_view.setFocus();
    changed();
}

void SketchCopyMode::cancel() {
    if (m_step != Step::nothing || m_source)
        leave();
}

void SketchCopyMode::leave() {
    m_step = Step::nothing;
    m_source.reset();
    m_again.clear();
    m_linked = false;
    m_problem.clear();
    changed();
}

bool SketchCopyMode::accept() {
    if (m_step != Step::place || !m_source || m_anchors.empty())
        return false;
    QJsonObject args{{QStringLiteral("position"), writePoint(m_position)},
                     {QStringLiteral("rotation"), m_turns},
                     {QStringLiteral("mirrored"), m_mirrored}};
    if (m_again.isEmpty()) {
        args.insert(QStringLiteral("from"), m_source->id);
        args.insert(QStringLiteral("part"), m_part);
        args.insert(QStringLiteral("attachment"), m_attachment);
        args.insert(QStringLiteral("anchor"), m_anchors[m_anchor].json);
        if (m_linked)
            args.insert(QStringLiteral("linked"), true);
    } else {
        args.insert(QStringLiteral("feature"), m_again);
    }
    if (!m_project.execute(commandText(m_again.isEmpty() ? QStringLiteral("copy_sketch") : QStringLiteral("place_copy"), args, newId()))) {
        m_problem = m_project.problem();
        changed();
        return false;
    }
    leave();
    return true;
}

void SketchCopyMode::rotate() {
    if (m_step == Step::nothing)
        return;
    m_turns = (m_turns + 1) % 4;
    changed();
}

void SketchCopyMode::mirror() {
    if (m_step == Step::nothing)
        return;
    // A mirror after a turn is the same as the opposite turn after a mirror.
    m_turns = (4 - m_turns) % 4;
    m_mirrored = !m_mirrored;
    changed();
}

void SketchCopyMode::nextAnchor() {
    if (m_anchors.empty())
        return;
    m_anchor = (m_anchor + 1) % m_anchors.size();
    changed();
}

void SketchCopyMode::fillAnchors() {
    m_anchors.clear();
    std::vector<Anchor> points;
    std::vector<render::Vec2> shapes;
    int circles = 0, others = 0;
    for (const auto &value : m_source->entities) {
        const auto entity = value.toObject();
        if (!overlayOf(entity).isEmpty())
            continue; // a copy leaves the references behind
        const auto id = entity[QLatin1String("id")].toString(), kind = entity[QLatin1String("kind")].toString();
        if (kind == QLatin1String("point")) {
            const auto at = readPoint(entity[QLatin1String("position")]);
            points.push_back({{{QStringLiteral("kind"), QStringLiteral("point")}, {QStringLiteral("entity"), id}}, at, tr("Point %1").arg(++others)});
        } else if (kind == QLatin1String("circle") || kind == QLatin1String("arc") || kind == QLatin1String("ellipse")) {
            const auto at = readPoint(entity[QLatin1String("center")]);
            m_anchors.push_back({{{QStringLiteral("kind"), QStringLiteral("centre")}, {QStringLiteral("entity"), id}}, at,
                                 kind == QLatin1String("circle") ? tr("Centre of circle %1").arg(++circles) : tr("Centre of curve %1").arg(++circles)});
        }
        if (isHelp(entity))
            continue;
        const auto line = outlineOf(entity);
        shapes.insert(shapes.end(), line.begin(), line.end());
        if (kind == QLatin1String("point"))
            shapes.push_back(points.back().at);
    }
    auto centre = m_source->originAt();
    if (!shapes.empty()) {
        auto low = shapes.front(), high = shapes.front();
        for (const auto &one : shapes) {
            low = {std::min(low.x, one.x), std::min(low.y, one.y)};
            high = {std::max(high.x, one.x), std::max(high.y, one.y)};
        }
        centre = (low + high) * 0.5;
    }
    const auto first = m_anchors.empty() ? 0 : 1; // the first circle's centre, else the centre of the outline (C2)
    m_anchors.insert(m_anchors.begin() + first, Anchor{{{QStringLiteral("kind"), QStringLiteral("outline")}}, centre, tr("Centre of the outline")});
    m_anchors.insert(m_anchors.end(), points.begin(), points.end());
    m_anchors.push_back({{{QStringLiteral("kind"), QStringLiteral("origin")}}, m_source->originAt(), tr("Origin")});
    m_anchor = 0;
    m_anchorList->clear();
    for (const auto &one : m_anchors)
        m_anchorList->addItem(one.name);
}

std::vector<std::vector<render::Vec2>> SketchCopyMode::ghost() const {
    std::vector<std::vector<render::Vec2>> lines;
    if (!m_source || m_anchors.empty())
        return lines;
    const auto from = m_anchors[m_anchor].at;
    const auto placed = [&](render::Vec2 point) {
        point = point - from;
        if (m_mirrored)
            point.x = -point.x;
        for (int i = 0; i < m_turns; ++i)
            point = {-point.y, point.x};
        return point + m_position;
    };
    for (const auto &value : m_source->entities) {
        const auto entity = value.toObject();
        if (isHelp(entity))
            continue;
        auto line = outlineOf(entity);
        if (entity[QLatin1String("kind")].toString() == QLatin1String("point"))
            line = {readPoint(entity[QLatin1String("position")])};
        std::transform(line.begin(), line.end(), line.begin(), placed);
        if (!line.empty())
            lines.push_back(std::move(line));
    }
    return lines;
}

std::optional<QString> SketchCopyMode::hint() const {
    if (m_step == Step::nothing || !m_source)
        return {};
    const auto problem = m_problem.isEmpty() ? QString() : m_problem + QStringLiteral(" · ");
    if (m_step == Step::face)
        return problem + (m_linked ? tr("Click a face to put %1 on, linked: it changes with its source · Esc ends it")
                                   : tr("Click a face to put a copy of %1 on · Esc ends it"))
                             .arg(m_source->name);
    if (!m_again.isEmpty())
        return problem + tr("Click or Enter places it · R turns, M mirrors · Esc leaves it where it was");
    return problem + tr("Click or Enter places it · R turns, M mirrors, A next anchor · Esc ends it"); // the anchor is in the list beside it
}

void SketchCopyMode::draw(render::View &view, const ViewColours &colours) {
    if (m_step != Step::place)
        return;
    render::Drawing drawing(m_plane);
    const SketchSight sight(m_view.camera(), {double(m_view.width()), double(m_view.height())}, m_plane);
    for (const auto &line : ghost()) {
        if (line.size() > 1) {
            drawing.line(line);
            continue;
        }
        const double half = scaled(POINT_MARK) * sight.pixel(line.front());
        const auto at = line.front();
        drawing.line({{at.x - half, at.y}, {at.x + half, at.y}});
        drawing.line({{at.x, at.y - half}, {at.x, at.y + half}});
    }
    if (!drawing.empty())
        view.layers.push_back({.body = drawing.body(), .fill = {}, .line = colour(colours.ghost), .width = GHOST_WIDTH, .over = true});
}

void SketchCopyMode::hover(const std::optional<QPointF> &at) {
    if (m_step == Step::place && at)
        follow(*at);
}

bool SketchCopyMode::click(const QPointF &at) {
    if (m_step == Step::face) {
        pickFace(at);
        return true;
    }
    if (m_step != Step::place)
        return false;
    follow(at);
    accept();
    return true;
}

bool SketchCopyMode::eventFilter(QObject *watched, QEvent *event) {
    if (watched != &m_view || event->type() != QEvent::ContextMenu || !m_tools.active().isEmpty() || isActive() || !m_sketches || !m_sketches->inPlace())
        return QObject::eventFilter(watched, event);
    const auto at = static_cast<QContextMenuEvent *>(event)->pos();
    const auto sketch = m_sketches->inPlace()->drawingAt(at); // nothing while a sketch is open
    if (sketch.isEmpty() || !linkOf(m_project, sketch))
        return QObject::eventFilter(watched, event);
    auto *menu = new QMenu(&m_view);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setToolTipsVisible(true);
    m_links.addTo(*menu, sketch);
    menu->popup(m_view.mapToGlobal(at));
    return true;
}

bool SketchCopyMode::key(QKeyEvent &event) {
    if (m_step == Step::nothing || event.modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return false;
    const auto which = event.key();
    const bool mine = which == Qt::Key_R || which == Qt::Key_M || which == Qt::Key_A || which == Qt::Key_Return || which == Qt::Key_Enter;
    if (!mine)
        return false;
    if (event.type() == QEvent::ShortcutOverride) {
        event.accept();
        return true;
    }
    if (event.type() != QEvent::KeyPress)
        return true;
    if (which == Qt::Key_R)
        rotate();
    else if (which == Qt::Key_M)
        mirror();
    else if (which == Qt::Key_A)
        nextAnchor();
    else
        accept();
    return true;
}

void SketchCopyMode::pickFace(const QPointF &at) {
    const auto &camera = m_view.camera();
    const render::Size size{double(m_view.width()), double(m_view.height())};
    const auto hit = m_view.scene().pick(camera, size, {at.x(), at.y()}, 0);
    if (!hit || hit->item.kind != render::Kind::face) {
        m_problem = tr("That is no face of the model");
        return changed();
    }
    QString why;
    const auto answer = askAboutFace(m_project, camera, *hit, why);
    for (const auto &value : answer[QLatin1String("offers")].toArray()) {
        const auto offer = value.toObject();
        if (offer[QLatin1String("kind")].toString() != QLatin1String("face"))
            continue;
        m_attachment = offer[QLatin1String("attachment")].toObject();
        m_plane = readPlane(offer[QLatin1String("place")].toObject());
        m_part = partOf(hit->item.body);
        learnFace(hit->item);
        m_problem.clear();
        m_step = Step::place;
        follow(at);
        return changed();
    }
    m_problem = why.isEmpty() ? tr("A copy cannot lie on that face") : why;
    changed();
}

/** What there is to snap to on a face: its edges, the ends of their pieces, the centre of the box around it and the origin. */
void SketchCopyMode::learnFace(const render::Item &face) {
    m_points = {{0, 0}};
    m_edges.clear();
    const auto *body = m_view.scene().find(face.body);
    if (!body || face.number >= body->faces.size())
        return;
    const auto flat = [&](const float *at) { return m_plane.from({at[0], at[1], at[2]}); };
    std::optional<std::pair<render::Vec2, render::Vec2>> box;
    const auto range = body->faces[face.number];
    for (auto i = range.first; i < range.first + range.count; ++i) {
        const auto at = flat(body->vertices[body->triangles[i]].position);
        box = box ? std::pair(render::Vec2{std::min(box->first.x, at.x), std::min(box->first.y, at.y)},
                              render::Vec2{std::max(box->second.x, at.x), std::max(box->second.y, at.y)})
                  : std::pair(at, at);
    }
    if (box)
        m_points.push_back((box->first + box->second) * 0.5);
    if (face.number >= body->face_edges.size())
        return;
    for (const auto edge : body->face_edges[face.number]) {
        if (edge >= body->edges.size())
            continue;
        std::vector<render::Vec2> line;
        const auto pieces = body->edges[edge];
        for (auto i = pieces.first; i < pieces.first + pieces.count; ++i) {
            const auto &piece = body->segments[i];
            if (line.empty())
                line.push_back(flat(piece.from));
            line.push_back(flat(piece.to));
        }
        if (line.empty())
            continue;
        m_points.push_back(line.front());
        m_points.push_back(line.back());
        m_edges.push_back(std::move(line));
    }
}

/** The anchor goes under the pointer, or to a point or an edge of the face within reach (C3): points first. */
void SketchCopyMode::follow(const QPointF &at) {
    const SketchSight sight(m_view.camera(), {double(m_view.width()), double(m_view.height())}, m_plane);
    const auto under = sight.under(at);
    if (!under)
        return;
    const double reach = scaled(REACH) * sight.pixel(*under);
    auto position = *under;
    double nearest = reach;
    for (const auto &point : m_points)
        if (const double away = length(point - *under); away < nearest) {
            nearest = away;
            position = point;
        }
    if (nearest >= reach)
        for (const auto &edge : m_edges)
            if (const auto on = nearestOn(edge, *under); length(on - *under) < nearest) {
                nearest = length(on - *under);
                position = on;
            }
    if (position == m_position)
        return;
    m_position = position;
    m_view.update();
}

QString SketchCopyMode::partOf(const std::string &body) const {
    const auto id = QString::fromStdString(body);
    for (const auto &part : m_project.parts()) {
        if (part.id == id)
            return part.id;
        for (const auto &feature : part.features)
            if (feature.id == id)
                return part.id;
    }
    return m_source ? m_source->part : QString();
}

void SketchCopyMode::changed() {
    m_handles->setVisible(m_step == Step::place);
    m_anchorList->setVisible(m_again.isEmpty());
    m_anchorLabel->setVisible(m_again.isEmpty());
    if (m_anchorList->currentIndex() != int(m_anchor) && m_anchor < m_anchors.size())
        m_anchorList->setCurrentIndex(int(m_anchor));
    m_view.update();
    announce();
}
