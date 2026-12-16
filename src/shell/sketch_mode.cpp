#include "sketch_mode.h"

#include "sketch_command.h"
#include "sketch_targets.h"
#include "sketch_values.h"
#include "theme.h"

#include <QAction>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>

namespace {

constexpr double PLANE = 50; ///< From the middle of an origin plane to its sides, as the view draws them.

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

QString planeName(const QString &id) {
    return id == QLatin1String("front")   ? SketchMode::tr("the Front plane")
           : id == QLatin1String("right") ? SketchMode::tr("the Right plane")
                                          : SketchMode::tr("the Top plane");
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

bool SketchMode::Target::operator==(const Target &other) const {
    return plane == other.plane && face.has_value() == other.face.has_value() && (!face || face->item == other.face->item);
}

SketchMode::SketchMode(Project &project, Selection &selection, ToolRegister &tools, Viewport &viewport)
    : m_project(project), m_selection(selection), m_tools(tools), m_viewport(viewport),
      m_values(new SketchValues(project, viewport, viewport.drawsIntoWindow())), m_drawing(new SketchTools(project, viewport, *m_values, this)),
      m_rules(new SketchRules(project, this)), m_picks(new SketchPicks(project, viewport, this)), m_marks(new SketchMarks(*m_rules, viewport, this)),
      m_arrows(new SketchArrows(*m_rules, *m_picks, *m_marks, viewport, this)),
      m_constrain(new SketchConstrain(project, *m_rules, *m_picks, viewport, this)), m_edits(new SketchEdits(project, viewport, *m_values, this)), m_enter(new QAction(&viewport)) {
    viewport.addLayer(*this, Rank::Sketch);
    tools.build(QStringLiteral("sketch"), [this] { begin(); }, [this] { end(); }, this);
    m_enter->setObjectName(QStringLiteral("finishSketch"));
    m_enter->setShortcuts({QKeySequence(Qt::Key_Return), QKeySequence(Qt::Key_Enter)});
    m_enter->setShortcutContext(Qt::WidgetShortcut); // a button or a field takes it first
    m_enter->setEnabled(false);
    viewport.addAction(m_enter);
    connect(m_enter, &QAction::triggered, this, &SketchMode::enter);
    connect(&m_note, &SketchNote::changed, this, &SketchMode::changed);
    connect(m_drawing, &SketchTools::said, this, &SketchMode::say);
    connect(m_edits, &SketchEdits::said, this, &SketchMode::say);
    const auto next = [this] {
        share();
        m_note.moveOn();
        emit changed();
    };
    connect(m_drawing, &SketchTools::changed, this, next);
    connect(m_edits, &SketchEdits::changed, this, next);
    connect(m_picks, &SketchPicks::said, this, &SketchMode::say);
    connect(m_picks, &SketchPicks::selectedAlone, &selection, [&selection] { selection.clear(); });
    connect(m_picks, &SketchPicks::changed, this, [this] {
        if (!m_picks->items().isEmpty()) {
            m_rules->choose({});
            m_rules->clearClash();
        }
        m_note.moveOn();
        emit changed();
    });
    connect(m_picks, &SketchPicks::dropped, this, &SketchMode::read);
    m_picks->setCover([this](const QPointF &at) { return m_marks->covers(at); });
    connect(m_rules, &SketchRules::said, this, &SketchMode::say);
    connect(m_rules, &SketchRules::changed, this, &SketchMode::showStates);
    connect(m_rules, &SketchRules::marked, this, [this] {
        m_viewport.update();
        emit changed();
    });
    connect(m_marks, &SketchMarks::clicked, this, [this](const QString &rule) {
        m_picks->clear(); // so that the list has all rules, and this one among them
        m_rules->choose(rule);
    });
    connect(m_constrain, &SketchConstrain::said, this, &SketchMode::say);
    connect(m_constrain, &SketchConstrain::constructionWanted, this, &SketchMode::switchConstruction);
    connect(m_constrain, &SketchConstrain::repeatWanted, this, [this] {
        if (m_last.isEmpty())
            say(tr("Space repeats the last tool. Pick one first, or select shapes to see which rules fit"));
        else
            useTool(m_last);
    });
    connect(&project, &Project::changed, this, &SketchMode::read);
    connect(&viewport, &QObject::destroyed, this, [this, &project] { // a window deletes its children in any order
        disconnect(&project, nullptr, this, nullptr);
        m_sketch.reset();
        m_picking = Picking::nothing;
    });
    share();
}

QString SketchMode::hint() const {
    if (!m_note.text().isEmpty())
        return m_note.text();
    if (m_picking == Picking::attach)
        return tr("Click a flat face or a plane to sketch on · Esc keeps the sketch where it is");
    if (m_picking == Picking::create) {
        const auto part = partForNew();
        if (m_project.parts().size() > 1) // otherwise there is no question where it goes
            for (const auto &one : m_project.parts())
                if (one.id == part)
                    return tr("Click a flat face or a plane to sketch on, in %1 · Esc ends it").arg(one.name);
        return tr("Click a flat face or a plane to sketch on · Esc ends it");
    }
    if (!m_sketch)
        return {};
    if (isCrossing())
        return tr("This outline crosses itself here");
    if (!m_edits->active().isEmpty())
        return m_edits->hint();
    if (!m_drawing->active().isEmpty())
        return m_drawing->hint();
    if (m_picks->hasSpline())
        return tr("Double-click a spline to add a point · Delete takes the selected points away");
    if (!m_rules->chosen().isEmpty())
        return tr("Delete removes this rule · The eye in the list hides its mark · Esc selects nothing");
    if (const auto freedom = sayFreedom(*m_rules, m_picks->items()); !freedom.isEmpty())
        return tr("%1 · Space shows the rules that fit").arg(freedom);
    if (!m_picks->items().isEmpty())
        return tr("Space shows the rules that fit · Shift-click selects more · Esc selects nothing");
    if (const auto conflict = m_rules->conflict(); !conflict.isEmpty())
        return conflict;
    return m_sketch->entities.isEmpty() ? tr("Pick a tool and draw your first shape")
                                        : tr("Click selects, a drag moves what the rules let move · Enter or Esc finishes the sketch");
}

/** Whether an outline crosses itself and nobody is in the middle of the next shape. */
bool SketchMode::isCrossing() const { return m_sketch && !m_sketch->crossings.isEmpty() && !m_drawing->isDrawing() && !m_edits->hasBegun(); }

void SketchMode::useTool(const QString &tool) {
    if (!m_sketch)
        return;
    if (m_picking == Picking::attach)
        escape();
    m_picks->cancelDrag();
    m_rules->clearClash();
    if (!tool.isEmpty())
        m_last = tool;
    if (SketchEdits::has(tool)) {
        const auto whole = m_picks->selected();
        QStringList selected; // as the sketch has them
        for (const auto &value : std::as_const(m_sketch->entities))
            if (const auto id = value[QLatin1String("id")].toString(); whole.contains(id))
                selected << id;
        m_picks->clear(); // the tool has them now
        m_drawing->use({});
        m_edits->use(tool, selected);
    } else {
        m_edits->use({});
        m_drawing->use(tool);
    }
}

void SketchMode::switchConstruction() {
    if (!m_sketch)
        return;
    const auto whole = m_picks->selected();
    if (whole.isEmpty())
        return say(tr("Construction needs a line or a curve"));
    QJsonArray ids;
    bool all = true;
    for (const auto &value : std::as_const(m_sketch->entities))
        if (const auto id = value[QLatin1String("id")].toString(); whole.contains(id)) {
            ids << id;
            all = all && value[QLatin1String("construction")].toBool();
        }
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("entities"), ids}, {QStringLiteral("construction"), !all}};
    if (!m_project.execute(commandText(QStringLiteral("set_construction"), args, newId())))
        say(m_project.problem());
}

void SketchMode::useRule(const QString &rule) {
    if (m_sketch && !isPicking())
        m_constrain->use(rule);
}

void SketchMode::selectFree() {
    if (!m_sketch || isPicking())
        return;
    const auto free = m_rules->freeEntities();
    useTool({});
    m_picks->selectAll(free);
    m_viewport.setFocus();
}

/** Draws the shapes as they are held now. */
void SketchMode::showStates() {
    m_canvas.setStates([this](const QString &shape) { return m_rules->stateOf(shape); });
    m_viewport.update();
}

/** Enter in the view, SCR-SKETCH-01.I2: first for what is being drawn. */
void SketchMode::enter() {
    if (isPicking() || !(m_edits->enter() || m_drawing->enter()))
        finish();
}

/** Gives the tools and the picks the sketch as it is now, and the pointer to one of them. Trim with T hides the tool below it. */
void SketchMode::share() {
    const bool isOpen = m_sketch && !isPicking();
    m_picks->setShown(isOpen);
    m_drawing->setShown(isOpen && m_edits->active().isEmpty());
    m_edits->setShown(isOpen);
    m_picks->setSketch(m_sketch);
    m_marks->setShown(isOpen);
    m_marks->setSketch(m_sketch);
    m_arrows->setShown(isOpen);
    m_arrows->setSketch(m_sketch);
    m_constrain->setShown(isOpen);
    m_constrain->setSketch(m_sketch);
    const bool isFree = isOpen && tool().isEmpty();
    m_picks->setActive(isFree);
    m_marks->setActive(isFree);
    m_constrain->setActive(isFree);
    m_canvas.hover(m_picks->region());
    m_edits->allowHold(!isPicking() && !m_drawing->isDrawing());
}

QString SketchMode::whereItLies() const {
    if (!m_sketch)
        return {};
    if (m_sketch->lostFace)
        return tr("What it was on is gone. It lies where that was.");
    const auto &attachment = m_sketch->attachment;
    if (const auto face = attachment[QLatin1String("face")].toObject(); !face.isEmpty()) {
        const auto name = featureName(m_project, face[QLatin1String("feature")].toString());
        return attachment.contains(QLatin1String("at")) ? tr("On a plane that touches %1").arg(name) : tr("On a face of %1").arg(name);
    }
    if (const auto datum = attachment[QLatin1String("datum")].toString(); !datum.isEmpty())
        return tr("On %1").arg(featureName(m_project, datum));
    const auto plane = planeName(attachment[QLatin1String("plane")].toString());
    return attachment[QLatin1String("offset")].toDouble() == 0 ? tr("On %1").arg(plane) : tr("On a plane parallel to %1").arg(plane);
}

/** The part that was chosen last, or else the last one; empty when there is none. */
QString SketchMode::partForNew() const {
    const auto &parts = m_project.parts();
    for (const auto &part : parts)
        if (part.id == m_part)
            return part.id;
    return parts.isEmpty() ? QString() : parts.last().id;
}

/** The tool Sketch starts: on the selected face, or it asks for one. */
void SketchMode::begin() {
    m_picking = Picking::create;
    m_note.clear();
    const auto &items = m_selection.items();
    if (items.size() == 1 && items[0].kind == render::Kind::face) {
        const auto &clicked = m_viewport.clicked();
        const auto point = clicked && clicked->item == items[0] ? std::optional(clicked->point) : pointOf(items[0]);
        if (point)
            take({items[0], *point});
    }
    m_viewport.update();
    emit changed();
}

/** The tool ends without a sketch. */
void SketchMode::end() {
    if (m_picking != Picking::create)
        return;
    m_picking = Picking::nothing;
    m_target.reset();
    m_note.clear();
    closeOffer();
    m_viewport.update();
    emit changed();
}

/** The middle of the largest triangle, which is on the face whatever its outline is. */
std::optional<render::Vec3> SketchMode::pointOf(const render::Item &face) const {
    const auto *body = m_viewport.scene().find(face.body);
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

/** What is under a place: a face of the model, or else the nearest origin plane. A plane lets the model show through, so it takes no click from it. */
std::optional<SketchMode::Target> SketchMode::targetAt(const QPointF &at) const {
    const auto &camera = m_viewport.camera();
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const render::Vec2 place{at.x(), at.y()};
    const auto ray = camera.ray(place, size);
    if (auto hit = m_viewport.scene().pick(camera, size, place, 0); hit && hit->item.kind == render::Kind::face)
        return Target{std::move(hit), {}};
    std::optional<Target> found;
    double nearest = 0;
    for (const auto &plane : ORIGIN_PLANES) {
        const auto point = render::meet(ray, plane.place);
        if (!point)
            continue;
        const auto on = plane.place.from(*point);
        const double depth = dot(*point - ray.from, ray.direction);
        if (std::max(std::abs(on.x), std::abs(on.y)) > PLANE || (camera.perspective && depth <= 0) || (found && depth >= nearest))
            continue;
        nearest = depth;
        found = Target{{}, QLatin1String(plane.id)};
    }
    return found;
}

void SketchMode::hover(const std::optional<QPointF> &at) {
    if (m_sketch && !isPicking())
        m_canvas.hover(m_picks->region()); // which heard it before, as all layers above this one
    if (!isPicking() || m_offer)
        return;
    const auto target = at ? targetAt(*at) : std::nullopt;
    if (target == m_target)
        return;
    m_target = target;
    m_lit.reset();
    if (m_target && !m_target->plane.isEmpty()) {
        render::Drawing plane(originPlane(m_target->plane));
        plane.rectangle({-PLANE, -PLANE}, {PLANE, PLANE});
        m_lit = plane.body();
    }
    m_viewport.update();
}

bool SketchMode::click(const QPointF &at) {
    if (!isPicking())
        return false;
    if (const auto target = targetAt(at))
        pick(*target);
    else
        say(tr("Nothing flat is there. Click a flat face or a plane · Esc ends it"));
    return true;
}

void SketchMode::pick(const Target &target) {
    if (target.face)
        return take(*target.face);
    const QJsonObject attachment{{QStringLiteral("plane"), target.plane}};
    if (m_picking == Picking::attach)
        attach(attachment);
    else
        create(attachment, {});
}

/** Attaches to a face, or offers what there is instead (R-SKT-007). */
void SketchMode::take(const render::Hit &face) {
    const auto &camera = m_viewport.camera();
    const auto viewer = camera.perspective ? camera.eye() - face.point : camera.back();
    const QJsonObject args{{QStringLiteral("body"), QString::fromStdString(face.item.body)},
                           {QStringLiteral("face"), double(face.item.number)},
                           {QStringLiteral("at"), numbers(face.point)},
                           {QStringLiteral("viewer"), numbers(viewer)}};
    QString reason;
    const auto text = m_project.query(QStringLiteral("sketch_face"), QJsonDocument(args).toJson(), &reason);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (!answer.contains(QLatin1String("offers"))) {
        const auto why = text ? answer[QLatin1String("problem")].toString() : reason;
        return say(tr("%1 Click another one or a plane · Esc ends it").arg(why));
    }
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
        return say(tr("This face is curved. Click a flat one or a plane · Esc keeps the sketch where it is"));
    }
    if (fit == QLatin1String("suitable") && !offers.isEmpty())
        return create(offers.first().attachment, {});
    offer(fit, offers, face.point);
}

void SketchMode::offer(const QString &fit, const QList<SketchOffer> &offers, const render::Vec3 &point) {
    closeOffer();
    m_target.reset();
    m_offer = new SketchOfferPopup(fit, offers, &m_viewport);
    connect(m_offer, &SketchOfferPopup::previewed, this, [this, point](const SketchOffer &one) {
        auto around = one.place; // the sketch's origin may be far from where the member looks
        around.origin = one.place.at(one.place.from(point));
        m_canvas.offer(around);
        m_viewport.update();
    });
    connect(m_offer, &SketchOfferPopup::chosen, this, [this, point](const SketchOffer &one) { create(one.attachment, one.onto, point); });
    connect(m_offer, &SketchOfferPopup::cancelled, this, [this] { m_tools.endActive(); });
    const auto at = m_viewport.camera().project(point, {double(m_viewport.width()), double(m_viewport.height())}).at;
    m_offer->openAt(m_viewport.mapToGlobal(QPointF(at.x, at.y).toPoint()));
}

void SketchMode::closeOffer() {
    m_canvas.offer({});
    if (auto *popup = m_offer.data()) {
        m_offer.clear();
        disconnect(popup, nullptr, this, nullptr);
        popup->close();
    }
}

void SketchMode::say(const QString &note) {
    m_note.say(note);
}

/** Makes a sketch as one step, with a part for it when there is none, and opens it. */
void SketchMode::create(const QJsonObject &attachment, const QJsonObject &onto, const std::optional<render::Vec3> &at) {
    const auto group = newId();
    auto part = partForNew();
    const bool withPart = part.isEmpty();
    const auto before = sketches(m_project);
    if (withPart) {
        if (!m_project.execute(commandText(QStringLiteral("create_part"), {{QStringLiteral("name"), tr("Part 1")}}, group)))
            return say(m_project.problem());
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
        return say(why);
    }
    const auto made = sketches(m_project) - before;
    if (made.isEmpty())
        return;
    m_clicked = at;
    const auto id = *made.cbegin();
    if (const auto &step = m_project.undoStep())
        m_made = {id, step->command, step->name};
    open(id);
}

/** Moves the open sketch to another face or plane, as one step. */
void SketchMode::attach(const QJsonObject &attachment) {
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("attachment"), attachment}};
    m_note.clear();
    m_picking = Picking::nothing; // before the project changes, so that nobody asks for a face any more
    m_target.reset();
    if (!m_project.execute(commandText(QStringLiteral("attach_sketch"), args, newId()))) {
        m_picking = Picking::attach;
        return say(m_project.problem());
    }
    share();
    m_viewport.setFocus();
    emit changed();
}

void SketchMode::open(const QString &sketch) {
    auto found = readSketch(m_project, sketch);
    if (!found || (m_sketch && m_sketch->id == sketch))
        return;
    m_picking = Picking::nothing;
    m_target.reset();
    m_note.clear();
    closeOffer();
    if (!m_before)
        m_before = m_viewport.place();
    m_sketch = std::move(found);
    m_last.clear();
    m_rules->read(sketch);
    m_tools.hold(tr("Finish the sketch first")); // which ends the active one
    m_selection.clear();
    m_viewport.modes().set(ViewMode::Select);
    m_canvas.show(m_sketch);
    m_drawing->setSketch(m_sketch);
    m_edits->setSketch(m_sketch);
    share();
    m_enter->setEnabled(true);
    m_viewport.setFocus();
    look();
    emit changed();
}

/** Looks straight at the sketch. */
void SketchMode::look() {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    m_viewport.goTo({straightOn(*m_sketch, m_viewport.camera(), size, m_clicked), false});
    m_viewport.update();
}

void SketchMode::finish() {
    if (!m_sketch)
        return;
    const auto before = std::exchange(m_before, {});
    const auto unused = m_sketch->entities.isEmpty() ? m_sketch->id : QString();
    leave();
    if (!unused.isEmpty())
        removeUnused(unused);
    if (before)
        m_viewport.goTo(*before);
}

/** Takes a sketch away in which nothing was drawn. When making it was the last step, the project is as if nothing had happened. */
void SketchMode::removeUnused(const QString &sketch) {
    if (!sketches(m_project).contains(sketch))
        return; // which is why it was left
    const auto &step = m_project.undoStep();
    if (step && m_made.sketch == sketch && step->command == m_made.command && step->name == m_made.name)
        m_project.undo();
    else
        m_project.execute(commandText(QStringLiteral("delete_feature"), {{QStringLiteral("feature"), sketch}}, newId()));
}

void SketchMode::leave() {
    const bool was = m_sketch || isPicking();
    m_picking = Picking::nothing;
    m_target.reset();
    m_note.clear();
    m_before.reset();
    m_clicked.reset();
    m_sketch.reset();
    closeOffer();
    m_drawing->setSketch({});
    m_edits->setSketch({});
    m_picks->clear();
    m_rules->read({});
    share();
    m_canvas.show({});
    m_enter->setEnabled(false);
    m_tools.hold({});
    m_tools.endActive();
    m_viewport.update();
    if (was)
        emit changed();
}

void SketchMode::pickFace() {
    if (!m_sketch)
        return;
    m_drawing->use({});
    m_edits->use({});
    m_picking = Picking::attach;
    m_note.clear();
    share();
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    m_viewport.update();
    emit changed();
}

void SketchMode::escape() {
    if (m_picking == Picking::attach) {
        m_picking = Picking::nothing;
        m_target.reset();
        m_note.clear();
        share();
        m_viewport.update();
        emit changed();
    } else if (!m_sketch) {
        m_tools.endActive();
    } else if (!m_picks->cancelDrag() && !m_viewport.cancelDrag() && !m_edits->escape() && !m_drawing->escape()) {
        if (m_rules->clearClash())
            emit changed(); // the status bar has another sentence
        if (!m_rules->chosen().isEmpty())
            return m_rules->choose({});
        if (m_picks->clear())
            return;
        if (m_selection.items().empty())
            finish();
        else
            m_selection.clear();
    }
}

/** Reads the open sketch again after a command, an undo or a redo. */
void SketchMode::read() {
    if (!m_sketch)
        return;
    auto now = readSketch(m_project, m_sketch->id);
    if (!now) // an undo took it away, or its part was deleted
        return finish();
    const bool moved = now->place != m_sketch->place;
    m_sketch = std::move(now);
    if (!m_picks->isDragging()) // which changes no rule; it is read when that is over
        m_rules->read(m_sketch->id);
    m_canvas.show(m_sketch);
    m_drawing->setSketch(m_sketch);
    m_edits->setSketch(m_sketch);
    share();
    if (moved)
        look();
    m_viewport.update();
    emit changed();
}

void SketchMode::draw(render::View &view, const ViewColours &colours) {
    if (isPicking() && !m_offer) {
        view.origin_planes = true;
        view.hovered.reset(); // only what a sketch can lie on is lit
        if (m_target && m_target->face)
            view.hovered = m_target->face->item;
        if (m_target && !m_target->plane.isEmpty() && m_lit)
            view.layers.push_back({.body = m_lit, .fill = colour(colours.plane), .line = colour(colours.hoverEdge), .width = 3});
    }
    m_canvas.draw(view, colours, gridSteps(m_project));
    if (m_sketch && !isPicking() && !tool().isEmpty())
        view.hovered.reset(); // a click is for the tool there
}
