#include "repair_mode.h"

#include "ghosts.h"
#include "interface_scale.h"
#include "project.h"
#include "rebuild_mode.h"
#include "sketch_command.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "step_edit.h"
#include "theme.h"
#include "tool_register.h"
#include "view_modes.h"

#include <QApplication>
#include <QEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

constexpr double DASH = 7, CROSS = 6; ///< Of the line from the old place, and half the cross at it, in pixels.

QJsonArray numbers(const render::Vec3 &vector) { return {vector.x, vector.y, vector.z}; }

render::Vec3 point(const float (&at)[3]) { return {at[0], at[1], at[2]}; }

QString entry(const StepToFix &step) { return QStringLiteral("repair:") + step.id; }

} // namespace

RepairMode::RepairMode(const ModeHost &host, RebuildMode &steps)
    : m_host(host), m_steps(steps), m_viewport(host.viewport), m_card(host.viewport, host.viewport.drawsIntoWindow()),
      m_coach([](const CoachInput &input, const JobToken &token) { // seconds at most (R-APP-017 C3)
                  const auto view = Project::readApart(*input.apart, token.flag());
                  return view ? readCoach(*view) : std::nullopt;
              },
              [this](const CoachInput &input) { return isOpenNow() && input.step == m_card.state().step.id; },
              [this](const CoachInput &, std::optional<Coach> coach) {
                  if (coach)
                      m_card.showCoach(*coach);
                  placeLater();
              }) {
    setParent(&host.owner);
    m_viewport.addLayer(*this, Rank::Repair);
    m_viewport.keep(*this);
    m_viewport.installEventFilter(this);
    m_viewport.corner().installEventFilter(this);
    connect(&steps, &RebuildMode::fixWanted, this, [this] { open(); });
    connect(&steps, &RebuildMode::stateChanged, this, &RepairMode::refresh);
    connect(&host.project, &Project::bodiesChanged, this, &RepairMode::refresh); // the candidates are numbered as in the bodies that are shown
    connect(&host.project, &Project::changed, this, &RepairMode::refresh);       // and undo takes back something else
    connect(&host.tools, &ToolRegister::activeChanged, this, [this] {
        if (!m_host.tools.active().isEmpty())
            close();
    });
    if (auto *sketching = host.modes.find<SketchPart>())
        connect(&sketching->mode(), &SketchMode::changed, this, [this, sketching] {
            if (sketching->mode().sketch())
                close();
        });
    connect(&m_card, &RepairCard::moved, this, [this] {
        outline();
        const auto *part = m_card.missing();
        pick(part && part->candidates.isEmpty());
        placeLater();
    });
    connect(&m_card, &RepairCard::pickWanted, this, &RepairMode::pick);
    // Queued, as the card that sent it changes or goes.
    connect(&m_card, &RepairCard::accepted, this, &RepairMode::accept, Qt::QueuedConnection);
    connect(&m_card, &RepairCard::letGo, this, &RepairMode::letGo, Qt::QueuedConnection);
    connect(&m_card, &RepairCard::editWanted, this, &RepairMode::edit, Qt::QueuedConnection);
    connect(&m_card, &RepairCard::fixWanted, this, &RepairMode::fix, Qt::QueuedConnection);
    connect(&m_card, &RepairCard::suppressWanted, this, &RepairMode::suppress, Qt::QueuedConnection);
    connect(&m_card, &RepairCard::undoWanted, &host.project, &Project::undo, Qt::QueuedConnection);
    connect(&m_card, &RepairCard::closeWanted, this, &RepairMode::close, Qt::QueuedConnection);
    whenScaled(*this, [this] { placeLater(); });
    join(host.modes);
}

void RepairMode::open(const QString &step) {
    const auto &all = m_steps.state().toFix;
    const auto found = std::ranges::find(all, step, &StepToFix::id);
    if (all.isEmpty())
        return;
    const auto wanted = found == all.end() ? all.first() : *found; // a copy, as what follows may change the list
    m_host.showModel();
    m_host.tools.endActive();
    if (auto *sketching = m_host.modes.find<SketchPart>())
        sketching->mode().finish();
    show(wanted);
    m_card.enter();
    announce();
}

void RepairMode::close() {
    if (!isOpenNow())
        return;
    if (m_card.isEntered()) // before it is hidden, or Qt looks for another one
        m_viewport.setFocus();
    m_card.hide();
    m_coach.cancel();
    m_marks = {};
    pick(false);
    announce();
}

/** Follows the project: shows the same step as it is now, or the next one when that is repaired, and goes with the last one. */
void RepairMode::refresh() {
    if (!isOpenNow())
        return;
    const auto &all = m_steps.state().toFix;
    if (all.isEmpty())
        return close();
    const auto same = std::ranges::find(all, m_card.state().step.id, &StepToFix::id);
    const bool wasEntered = m_card.isEntered();
    show(same == all.end() ? all.first() : *same);
    if (wasEntered)
        m_card.enter();
}

void RepairMode::show(const StepToFix &step) {
    const auto &undo = m_host.project.undoStep();
    m_card.show(readRepair(m_host.project, step), undo ? undo->name : QString());
    askCoach(step);
    const auto *part = m_card.missing();
    pick(part && part->candidates.isEmpty()); // then there is nothing else to do than to click one
    outline();
    m_card.raise();
    placeLater();
}

void RepairMode::pick(bool on) {
    m_picking = on && m_card.missing();
    m_lit.reset();
    m_pressed.reset();
    m_card.setPicking(m_picking);
    if (m_picking)
        m_viewport.modes().set(ViewMode::Select);
    m_viewport.update();
    announce();
}

/** Puts something in the place of what is missing. */
bool RepairMode::replace(const QJsonObject &target) {
    const auto *part = m_card.missing();
    QJsonObject args{{QStringLiteral("feature"), m_card.state().step.id}, {part->isFace ? QStringLiteral("attachment") : QStringLiteral("edge"), target}};
    if (!part->isFace)
        args.insert(QStringLiteral("entity"), part->entity);
    if (m_host.project.execute(commandText(part->isFace ? QStringLiteral("attach_sketch") : QStringLiteral("relink_edge"), args, newId())))
        return true;
    m_card.say(m_host.project.problem());
    placeLater();
    return false;
}

void RepairMode::accept() {
    if (const auto *one = m_card.candidate(); one && isOpenNow())
        replace(one->target);
}

void RepairMode::letGo() {
    const auto *part = m_card.missing();
    if (!part || part->entity.isEmpty() || !isOpenNow())
        return;
    const QJsonObject args{{QStringLiteral("feature"), m_card.state().step.id}, {QStringLiteral("entities"), QJsonArray{part->entity}}};
    if (!m_host.project.execute(commandText(QStringLiteral("break_link"), args, newId())))
        m_card.say(m_host.project.problem());
}

/** Switches the step off (DLG-MODEL-01.E5); the card then goes to the next step to fix, or goes. */
void RepairMode::suppress() {
    if (!isOpenNow())
        return;
    const QJsonObject args{{QStringLiteral("features"), QJsonArray{m_card.state().step.id}}, {QStringLiteral("suppressed"), true}};
    if (!m_host.project.execute(commandText(QStringLiteral("suppress_steps"), args, newId())))
        m_card.say(m_host.project.problem());
}

/** Asks the coach about a failed step beside the window; the card says what the rebuild said until it answers. */
void RepairMode::askCoach(const StepToFix &step) {
    if (!step.failed)
        return m_coach.cancel();
    QString why;
    auto apart = m_host.project.queryApart(QStringLiteral("coach"),
                                           QJsonDocument(QJsonObject{{QStringLiteral("feature"), step.id}}).toJson(QJsonDocument::Compact), &why);
    if (!apart)
        return m_coach.cancel();
    m_coach.start({.step = step.id, .apart = std::move(apart)});
}

/** Applies the first fix of the coach as one step that undo takes back (R-APP-017 C5); the card goes when the step builds. */
void RepairMode::fix() {
    const auto &coach = m_card.coach();
    if (!isOpenNow() || !coach || coach->command.isEmpty())
        return;
    if (!m_host.project.execute(commandText(coach->command, coach->arguments, newId())))
        m_card.say(m_host.project.problem());
}

/** Opens the sketch of a step to check, or the settings of a failed one (SCR-HELP-03.E4). */
void RepairMode::edit() {
    const auto step = m_card.state().step;
    close();
    if (auto *steps = m_host.modes.find<StepEdit>(); steps && step.failed)
        return steps->edit(step.id);
    m_host.project.showPlace(step.id, {});
}

std::optional<QString> RepairMode::hint() const {
    const auto *part = m_card.missing();
    if (!m_picking || !part)
        return {};
    return (part->isFace ? tr("Click the flat face that %1 lies on from now on · Esc ends picking")
                         : tr("Click the edge that %1 follows from now on · Esc ends picking"))
        .arg(m_card.state().step.name);
}

void RepairMode::escape() {
    if (m_picking)
        pick(false);
    else
        close();
}

QList<SearchEntry> RepairMode::searchEntries() const {
    QList<SearchEntry> entries;
    for (const auto &step : m_steps.state().toFix)
        entries << SearchEntry{.id = entry(step),
                               .name = step.failed ? tr("Fix %1").arg(step.name) : tr("Check %1").arg(step.name),
                               .line = step.reason,
                               .otherNames = {tr("Repair"), tr("Broken")},
                               .key = {},
                               .place = {},
                               .picture = {},
                               .reason = {}};
    return entries;
}

bool RepairMode::useEntry(const QString &id) {
    const auto &all = m_steps.state().toFix;
    const auto found = std::ranges::find(all, id, entry);
    if (found == all.end())
        return false;
    open(QString(found->id));
    return true;
}

/** What can be taken under the pointer; an edge wins over the corner at its end. */
std::optional<render::Hit> RepairMode::hitAt(const QPointF &at) const {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto find = [&](double reach) { return m_viewport.scene().pick(m_viewport.camera(), size, {at.x(), at.y()}, reach); };
    const auto *part = m_card.missing();
    if (!part)
        return {};
    auto hit = find(part->isFace ? 0 : render::Scene::REACH);
    if (hit && hit->item.kind == render::Kind::vertex)
        hit = find(0);
    if (!hit || hit->item.kind != (part->isFace ? render::Kind::face : render::Kind::edge))
        return {};
    if (part->isFace) {
        const auto face = m_host.project.measureFace(QString::fromStdString(hit->item.body), hit->item.number);
        if (!face || !face->flat)
            return {};
    }
    return hit;
}

void RepairMode::hover(const std::optional<QPointF> &at) {
    if (!m_picking)
        return;
    const auto hit = at ? hitAt(*at) : std::nullopt;
    const auto lit = hit ? std::optional(hit->item) : std::nullopt;
    if (std::exchange(m_lit, lit) != lit)
        m_viewport.update();
}

bool RepairMode::press(const QMouseEvent &event, bool) {
    if (!m_picking || event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() ||
        m_viewport.isOnCorner(event.position()))
        return false;
    m_pressed = event.position();
    return true;
}

bool RepairMode::release(const QMouseEvent &event) {
    const auto pressed = std::exchange(m_pressed, {});
    if (!m_picking || !pressed || QLineF(*pressed, event.position()).length() >= QApplication::startDragDistance())
        return true;
    if (const auto hit = hitAt(event.position())) {
        take(*hit);
    } else {
        m_card.say(m_card.missing()->isFace ? tr("No flat face is there. Click one that is flat") : tr("No edge is there. Click closer to one"));
        placeLater();
    }
    return true;
}

/** Puts what was clicked in the place of what is missing, when the core says that it fits. */
void RepairMode::take(const render::Hit &hit) {
    const auto &camera = m_viewport.camera();
    const bool isFace = m_card.missing()->isFace;
    QJsonObject args{{QStringLiteral("body"), QString::fromStdString(hit.item.body)}, {isFace ? QStringLiteral("face") : QStringLiteral("edge"), double(hit.item.number)}};
    if (isFace) {
        args.insert(QStringLiteral("at"), numbers(hit.point));
        args.insert(QStringLiteral("viewer"), numbers(camera.perspective ? camera.eye() - hit.point : camera.back()));
    } else {
        args.insert(QStringLiteral("feature"), m_card.state().step.id);
    }
    QString reason;
    const auto text = m_host.project.query(isFace ? QStringLiteral("sketch_face") : QStringLiteral("sketch_projection"), QJsonDocument(args).toJson(), &reason);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    QJsonObject target;
    if (isFace) {
        for (const auto &offer : answer[QLatin1String("offers")].toArray())
            if (target.isEmpty() && offer.toObject()[QLatin1String("kind")].toString() == QLatin1String("face"))
                target = offer.toObject()[QLatin1String("attachment")].toObject();
    } else {
        target = answer[QLatin1String("edges")].toArray().at(0).toObject();
    }
    if (!target.isEmpty()) {
        replace(target);
        return;
    }
    const auto why = text ? answer[QLatin1String("problem")].toString() : reason;
    m_card.say(why.isEmpty() ? tr("This one cannot be used. Click another one") : why);
    placeLater();
}

/** Makes the outlines of the candidates. */
void RepairMode::outline() {
    m_marks = {};
    const auto *part = m_card.missing();
    const auto *front = m_card.candidate();
    render::Lines chosen, others;
    if (part)
        for (const auto &one : part->candidates) {
            const auto *body = m_viewport.scene().find(one.body.toStdString());
            if (!body)
                continue;
            auto edges = std::vector{one.number};
            if (part->isFace)
                edges = one.number < body->face_edges.size() ? body->face_edges[one.number] : std::vector<std::uint32_t>();
            for (const auto edge : edges) {
                if (edge >= body->edges.size())
                    continue;
                const auto range = body->edges[edge];
                for (auto i = range.first; i < range.first + range.count; ++i)
                    (&one == front ? chosen : others).push_back({point(body->segments[i].from), point(body->segments[i].to)});
            }
        }
    const double whole = std::numeric_limits<float>::max(); // no line is as long as this dash
    m_marks.chosen = render::dashes(chosen, whole, 0);
    m_marks.others = render::dashes(others, whole, 0);
    m_viewport.update();
}

/** Makes the cross at the old place and the dashed line to the candidate, as large as this camera needs them. */
void RepairMode::drawWay(const render::View &view) {
    if (m_marks.seenFrom == view.camera)
        return;
    m_marks.seenFrom = view.camera;
    m_marks.way.reset();
    const auto *part = m_card.missing();
    if (!part || !part->place)
        return;
    const auto from = *part->place;
    if (view.camera.perspective && view.camera.project(from, view.size).depth <= 0)
        return;
    const double pixel = view.camera.pixel(from, view.size) * view.scale * scaled(1.0);
    const auto right = view.camera.right() * (CROSS * pixel), up = view.camera.up() * (CROSS * pixel);
    render::Lines lines{{from - right - up, from + right + up}, {from - right + up, from + right - up}};
    if (const auto *one = m_card.candidate(); one && render::length(one->place - from) > 2 * CROSS * pixel)
        lines.push_back({from, one->place});
    // The cross has to stay whole, and is shorter than three dashes.
    m_marks.way = render::dashes(lines, DASH * pixel, DASH * pixel * 0.6);
}

void RepairMode::draw(render::View &view, const ViewColours &) {
    if (!isOpenNow())
        return;
    if (m_picking) {
        view.hovered.reset(); // only what can be taken lights up
        if (m_lit && m_viewport.scene().has(*m_lit))
            view.hovered = m_lit;
    }
    drawWay(view);
    const auto c = checkColour(m_viewport.palette());
    const render::Colour amber{float(c.redF()), float(c.greenF()), float(c.blueF()), 1};
    const auto add = [&](const std::shared_ptr<const render::Body> &body, double width) {
        if (body)
            view.layers.push_back({.body = body, .fill = {}, .line = amber, .width = width, .over = true});
    };
    add(m_marks.others, 1.5);
    add(m_marks.chosen, 4);
    add(m_marks.way, 2);
}

/** Tab goes from the view into the card. */
bool RepairMode::key(QKeyEvent &event) {
    if (!isOpenNow() || event.key() != Qt::Key_Tab || event.modifiers() || event.type() == QEvent::KeyRelease)
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress)
        m_card.enter();
    return true;
}

bool RepairMode::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (type == QEvent::Resize || (watched == &m_viewport.corner() && (type == QEvent::Move || type == QEvent::ShowToParent || type == QEvent::HideToParent)))
        placeLater();
    return QObject::eventFilter(watched, event);
}

/** In the lower left corner, where the picture of the model seldom is, and clear of the widget and the buttons in the upper right one. */
void RepairMode::place() {
    if (!isOpenNow())
        return;
    const int edge = scaled(8);
    const auto &corner = m_viewport.corner();
    const auto size = m_card.sizeIn(m_viewport.size(), corner.isVisibleTo(&m_viewport) ? corner.geometry() : QRect());
    const QRect wanted(QPoint(edge, m_viewport.height() - edge - size.height()), size);
    if (wanted != m_card.geometry())
        m_card.setGeometry(wanted);
}

/** Texts and fonts settle after what changed them. */
void RepairMode::placeLater() {
    place();
    QMetaObject::invokeMethod(this, &RepairMode::place, Qt::QueuedConnection);
}
