#include "sketch_placement.h"

#include "project.h"
#include "selection.h"
#include "sketch_canvas.h"
#include "sketch_command.h"
#include "sketch_note.h"
#include "theme.h"
#include "tool_register.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>

namespace {

/** The origin planes with their directions, as the core has them (R-SKT-005). */
struct OriginPlane {
    const char *id;
    render::Plane place;
};
const OriginPlane ORIGIN_PLANES[] = {
    {"top", {{0, 0, 0}, {1, 0, 0}, {0, 0, 1}}},
    {"front", {{0, 0, 0}, {1, 0, 0}, {0, -1, 0}}},
    {"right", {{0, 0, 0}, {0, 1, 0}, {1, 0, 0}}},
};

const render::Plane &originPlane(const QString &id) {
    for (const auto &plane : ORIGIN_PLANES)
        if (id == QLatin1String(plane.id))
            return plane.place;
    return ORIGIN_PLANES[0].place;
}

QJsonArray numbers(const render::Vec3 &vector) { return {vector.x, vector.y, vector.z}; }

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

QSet<QString> sketches(const Project &project) {
    QSet<QString> ids;
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            if (feature.type == QLatin1String("sketch"))
                ids << feature.id;
    return ids;
}

QString featureName(const Project &project, const QString &id) {
    for (const auto &part : project.parts())
        for (const auto &feature : part.features)
            if (feature.id == id)
                return feature.name;
    return id;
}

} // namespace

bool SketchPlacement::Target::operator==(const Target &other) const {
    return plane == other.plane && face.has_value() == other.face.has_value() && (!face || face->item == other.face->item);
}

SketchPlacement::SketchPlacement(Project &project, Selection &selection, ToolRegister &tools, SketchCanvas &canvas, SketchNote &note,
                                 Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_selection(selection), m_tools(tools), m_canvas(canvas), m_note(note), m_view(viewport) {
    viewport.addLayer(*this, Rank::SketchPlacement);
}

SketchPlacement::~SketchPlacement() { delete m_offer.data(); }

QString SketchPlacement::hint() const {
    if (m_picking == Picking::attach)
        return tr("Click a flat face or a plane to sketch on · Esc keeps the sketch where it is");
    if (m_picking != Picking::create)
        return {};
    const auto part = partForNew();
    if (m_project.parts().size() > 1) // otherwise there is no question where it goes
        for (const auto &one : m_project.parts())
            if (one.id == part)
                return tr("Click a flat face or a plane to sketch on, in %1 · Esc ends it").arg(one.name);
    return tr("Click a flat face or a plane to sketch on · Esc ends it");
}

QString SketchPlacement::describe(const QJsonObject &attachment) const {
    if (const auto face = attachment[QLatin1String("face")].toObject(); !face.isEmpty()) {
        const auto name = featureName(m_project, face[QLatin1String("feature")].toString());
        return attachment.contains(QLatin1String("at")) ? tr("On a plane that touches %1").arg(name) : tr("On a face of %1").arg(name);
    }
    if (const auto datum = attachment[QLatin1String("datum")].toString(); !datum.isEmpty())
        return tr("On %1").arg(featureName(m_project, datum));
    if (const auto blank = attachment[QLatin1String("blank")].toString(); !blank.isEmpty())
        return tr("On the axis of %1").arg(featureName(m_project, blank));
    if (attachment.contains(QLatin1String("joint")))
        return tr("Where the two parts meet");
    const auto id = attachment[QLatin1String("plane")].toString();
    const auto plane = id == QLatin1String("front") ? tr("the Front plane") : id == QLatin1String("right") ? tr("the Right plane") : tr("the Top plane");
    return attachment[QLatin1String("offset")].toDouble() == 0 ? tr("On %1").arg(plane) : tr("On a plane parallel to %1").arg(plane);
}

/** The part that was chosen last, or else the last one; empty when there is none. */
QString SketchPlacement::partForNew() const {
    const auto &parts = m_project.parts();
    for (const auto &part : parts)
        if (part.id == m_part)
            return part.id;
    return parts.isEmpty() ? QString() : parts.last().id;
}

void SketchPlacement::begin() {
    m_note.clear();
    const auto items = m_selection.items();
    const bool oneFace = items.size() == 1 && items[0].kind == render::Kind::face;
    if (!oneFace)
        m_selection.clear(); // nothing a sketch can lie on: it waits as with nothing selected (R-SKT-051 C1)
    m_picking = Picking::create;
    if (oneFace) {
        const auto &clicked = m_view.clicked();
        const auto point = clicked && clicked->item == items[0] ? std::optional(clicked->point) : pointOf(items[0]);
        if (point)
            take({items[0], *point});
    }
    m_view.update();
    emit changed();
}

void SketchPlacement::end() {
    if (m_picking != Picking::create)
        return;
    m_picking = Picking::nothing;
    m_target.reset();
    m_note.clear();
    closeOffer();
    m_view.update();
    emit changed();
}

void SketchPlacement::pickFace(const QString &sketch) {
    m_sketch = sketch;
    m_picking = Picking::attach;
    m_note.clear();
}

void SketchPlacement::stop() {
    m_picking = Picking::nothing;
    m_target.reset();
    m_note.clear();
    closeOffer();
}

/** The middle of the largest triangle, which is on the face whatever its outline is. */
std::optional<render::Vec3> SketchPlacement::pointOf(const render::Item &face) const {
    const auto *body = m_view.scene().find(face.body);
    if (!body || face.number >= body->faces.size())
        return {};
    std::optional<render::Vec3> best;
    double largest = -1;
    const auto range = body->faces[face.number];
    for (auto i = range.first; i + 2 < range.first + range.count; i += 3) {
        const auto corner = [&](std::uint32_t n) {
            const auto &at = body->vertices[body->triangles[i + n]].position;
            return render::Vec3{at[0], at[1], at[2]};
        };
        const auto a = corner(0), b = corner(1), c = corner(2);
        const double size = render::length(cross(b - a, c - a));
        if (size > largest) {
            largest = size;
            best = (a + b + c) * (1.0 / 3);
        }
    }
    return best;
}

/** A plane lets the model show through, so it takes no click from it. */
std::optional<SketchPlacement::Target> SketchPlacement::targetAt(const QPointF &at) const {
    const auto &camera = m_view.camera();
    const render::Size size{double(m_view.width()), double(m_view.height())};
    const render::Vec2 place{at.x(), at.y()};
    const auto ray = camera.ray(place, size);
    if (auto hit = m_view.scene().pick(camera, size, place, 0); hit && hit->item.kind == render::Kind::face)
        return Target{std::move(hit), {}};
    std::optional<Target> found;
    double nearest = 0;
    const double half = planeHalf();
    for (const auto &plane : ORIGIN_PLANES) {
        const auto point = render::meet(ray, plane.place);
        if (!point)
            continue;
        const auto on = plane.place.from(*point);
        const double depth = dot(*point - ray.from, ray.direction);
        if (std::max(std::abs(on.x), std::abs(on.y)) > half || (camera.perspective && depth <= 0) || (found && depth >= nearest))
            continue;
        nearest = depth;
        found = Target{{}, QLatin1String(plane.id)};
    }
    return found;
}

void SketchPlacement::hover(const std::optional<QPointF> &at) {
    if (!isPicking() || m_offer)
        return;
    const auto target = at ? targetAt(*at) : std::nullopt;
    if (target == m_target)
        return;
    light(target);
}

void SketchPlacement::light(const std::optional<Target> &target) {
    m_target = target;
    m_lit.reset();
    if (m_target && !m_target->plane.isEmpty()) {
        const double half = planeHalf();
        render::Drawing plane(originPlane(m_target->plane));
        plane.rectangle({-half, -half}, {half, half});
        m_lit = plane.body();
    }
    m_view.update();
}

QString SketchPlacement::litPlane() const { return m_target && !m_target->face ? m_target->plane : QString(); }

void SketchPlacement::lightPlane(const QString &plane) {
    if (m_picking != Picking::create || m_offer || litPlane() == plane)
        return;
    light(plane.isEmpty() ? std::nullopt : std::optional(Target{{}, plane}));
}

void SketchPlacement::choosePlane(const QString &plane) {
    if (m_picking == Picking::create && !m_offer)
        pick(Target{{}, plane});
}

/** The origin planes reach around the bodies, so that they can be clicked beside them (R-SKT-051 C5). */
double SketchPlacement::planeHalf() const { return render::origin_plane_half(m_view.scene().bounds()); }

bool SketchPlacement::click(const QPointF &at) {
    if (!isPicking())
        return false;
    if (const auto target = targetAt(at))
        pick(*target);
    else
        m_note.say(tr("Nothing flat is there. Click a flat face or a plane · Esc ends it"));
    return true;
}

void SketchPlacement::pick(const Target &target) {
    if (target.face)
        return take(*target.face);
    const QJsonObject attachment{{QStringLiteral("plane"), target.plane}};
    if (m_picking == Picking::attach)
        attach(attachment);
    else
        create(attachment, {});
}

/** Attaches to a face, or offers what there is instead (R-SKT-007). */
QJsonObject askAboutFace(const Project &project, const render::Camera &camera, const render::Hit &face, QString &why) {
    const auto viewer = camera.perspective ? camera.eye() - face.point : camera.back();
    const QJsonObject args{{QStringLiteral("body"), QString::fromStdString(face.item.body)},
                           {QStringLiteral("face"), double(face.item.number)},
                           {QStringLiteral("at"), numbers(face.point)},
                           {QStringLiteral("viewer"), numbers(viewer)}};
    QString reason;
    const auto text = project.query(QStringLiteral("sketch_face"), QJsonDocument(args).toJson(), &reason);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (!answer.contains(QLatin1String("offers")))
        why = text ? answer[QLatin1String("problem")].toString() : reason;
    return answer;
}

void SketchPlacement::take(const render::Hit &face) {
    QString why;
    const auto answer = askAboutFace(m_project, m_view.camera(), face, why);
    if (!answer.contains(QLatin1String("offers")))
        return m_note.say(tr("%1 Click another one or a plane · Esc ends it").arg(why));
    const auto fit = answer[QLatin1String("fit")].toString();
    QList<SketchOffer> offers;
    for (const auto &one : answer[QLatin1String("offers")].toArray()) {
        const auto json = one.toObject();
        offers << SketchOffer{json[QLatin1String("kind")].toString(), json[QLatin1String("attachment")].toObject(),
                              json[QLatin1String("onto")].toObject(), readPlane(json[QLatin1String("place")].toObject())};
    }
    if (m_picking == Picking::attach) { // a lost sketch goes to a flat face, whatever its size
        for (const auto &one : std::as_const(offers))
            if (one.kind == QLatin1String("face"))
                return attach(one.attachment);
        return m_note.say(tr("This face is curved. Click a flat one or a plane · Esc keeps the sketch where it is"));
    }
    if (fit == QLatin1String("suitable") && !offers.isEmpty())
        return create(offers.first().attachment, {});
    offer(fit, offers, face.point);
}

void SketchPlacement::offer(const QString &fit, const QList<SketchOffer> &offers, const render::Vec3 &point) {
    closeOffer();
    m_target.reset();
    m_offer = new SketchOfferPopup(fit, offers, &m_view);
    connect(m_offer, &SketchOfferPopup::previewed, this, [this, point](const SketchOffer &one) {
        auto around = one.place; // the sketch's origin may be far from where the member looks
        around.origin = one.place.at(one.place.from(point));
        m_canvas.offer(around);
        m_view.update();
    });
    connect(m_offer, &SketchOfferPopup::chosen, this, [this, point](const SketchOffer &one) { create(one.attachment, one.onto, point); });
    connect(m_offer, &SketchOfferPopup::cancelled, this, [this] { m_tools.endActive(); });
    const auto at = m_view.camera().project(point, {double(m_view.width()), double(m_view.height())}).at;
    m_offer->openAt(m_view.mapToGlobal(QPointF(at.x, at.y).toPoint()));
}

void SketchPlacement::closeOffer() {
    m_canvas.offer({});
    if (auto *popup = m_offer.data()) {
        m_offer.clear();
        disconnect(popup, nullptr, this, nullptr);
        popup->close();
    }
}

/** Makes a sketch as one step, with a part for it when there is none, and hands it on. */
void SketchPlacement::create(const QJsonObject &attachment, const QJsonObject &onto, const std::optional<render::Vec3> &at) {
    const auto group = newId();
    auto part = partForNew();
    const bool withPart = part.isEmpty();
    const auto before = sketches(m_project);
    if (withPart) {
        if (!m_project.execute(commandText(QStringLiteral("create_part"), {{QStringLiteral("name"), tr("Part 1")}}, group)))
            return m_note.say(m_project.problem());
        part = partForNew();
    }
    QJsonObject args{{QStringLiteral("part"), part},
                     {QStringLiteral("entities"), QJsonArray()},
                     {QStringLiteral("constraints"), QJsonArray()},
                     {QStringLiteral("attachment"), attachment}};
    if (!onto.isEmpty())
        args.insert(QStringLiteral("onto"), onto);
    if (!m_project.execute(commandText(QStringLiteral("add_sketch"), args, group))) {
        const auto why = m_project.problem();
        if (withPart)
            m_project.undo(); // an empty part is nothing anybody asked for
        return m_note.say(why);
    }
    const auto made = sketches(m_project) - before;
    if (made.isEmpty())
        return;
    const auto id = *made.cbegin();
    if (const auto &step = m_project.undoStep())
        m_made = {id, step->command, step->name};
    emit placed(id, at);
}

void SketchPlacement::removeUnused(const QString &sketch) {
    if (!sketches(m_project).contains(sketch))
        return; // which is why it was left
    const auto &step = m_project.undoStep();
    if (step && m_made.sketch == sketch && step->command == m_made.command && step->name == m_made.name)
        m_project.undo();
    else
        m_project.execute(commandText(QStringLiteral("delete_feature"), {{QStringLiteral("feature"), sketch}}, newId()));
}

/** Moves the open sketch to another face or plane, as one step. */
void SketchPlacement::attach(const QJsonObject &attachment) {
    const QJsonObject args{{QStringLiteral("feature"), m_sketch}, {QStringLiteral("attachment"), attachment}};
    m_note.clear();
    m_picking = Picking::nothing; // before the project changes, so that nobody asks for a face any more
    m_target.reset();
    if (!m_project.execute(commandText(QStringLiteral("attach_sketch"), args, newId()))) {
        m_picking = Picking::attach;
        return m_note.say(m_project.problem());
    }
    emit attached();
}

void SketchPlacement::draw(render::View &view, const ViewColours &colours) {
    if (!isPicking() || m_offer)
        return;
    view.origin_planes = true;
    view.plane_half = planeHalf();
    view.hovered.reset(); // only what a sketch can lie on is lit
    if (m_target && m_target->face)
        view.hovered = m_target->face->item;
    if (m_target && !m_target->plane.isEmpty() && m_lit)
        view.layers.push_back({.body = m_lit, .fill = colour(colours.plane), .line = colour(colours.hoverEdge), .width = 3});
}
