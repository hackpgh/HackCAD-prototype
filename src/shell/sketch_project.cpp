#include "sketch_project.h"

#include "drawing.h"
#include "project.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "theme.h"
#include "view_modes.h"

#include <QApplication>
#include <QJsonDocument>
#include <QLineF>
#include <QMouseEvent>

#include <optional>
#include <utility>

QList<SketchLink> linksOf(const SketchState &sketch, const QStringList &entities) {
    QList<SketchLink> links;
    for (const auto &value : sketch.entities) {
        const auto id = value[QLatin1String("id")].toString();
        const auto source = value[QLatin1String("source")].toObject();
        if (!source.isEmpty() && (entities.isEmpty() || entities.contains(id)))
            links << SketchLink{id, source[QLatin1String("lost")].toBool()};
    }
    return links;
}

SketchProject::SketchProject(Project &project, Viewport &viewport, QObject *parent) : QObject(parent), m_project(project), m_viewport(viewport) {
    connect(&viewport.modes(), &ViewModes::changed, this, [this] { m_pressed.reset(); });
    // Other shapes have other edges, and the core said nothing about those that it was about to replace.
    connect(&project, &Project::bodiesChanged, this, [this] {
        if (const auto item = std::exchange(m_lit, {}))
            look(m_viewport.scene().has(*item) ? item : std::nullopt);
    });
    viewport.addLayer(*this, Rank::SketchTools);
}

void SketchProject::setSketch(const std::optional<SketchState> &sketch) {
    m_sketch = sketch;
    look({}); // the model may be another one, with other numbers
    const bool isGone = !m_sketch || (!m_entity.isEmpty() && linksOf(*m_sketch, {m_entity}).isEmpty());
    if (m_on && isGone)
        end();
}

void SketchProject::use(bool wanted) {
    if (!m_on && !wanted)
        return;
    const bool isNext = wanted && m_sketch && active() != QLatin1String("project");
    end();
    if (!isNext)
        return;
    m_on = true;
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    emit changed();
}

void SketchProject::pickSource(const QString &entity, const QString &name) {
    if (!m_sketch || linksOf(*m_sketch, {entity}).isEmpty())
        return;
    end();
    m_entity = entity;
    m_name = name;
    m_on = true;
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    emit changed();
}

void SketchProject::breakLinks(const QStringList &entities) {
    if (!m_sketch)
        return;
    QJsonArray ids;
    for (const auto &link : linksOf(*m_sketch, entities))
        ids << link.entity;
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("entities"), ids}};
    if (!m_project.execute(commandText(QStringLiteral("break_link"), args, newId())))
        emit said(m_project.problem());
}

/** Ends the tool and tells it, when it was on. */
void SketchProject::end() {
    m_entity.clear();
    m_name.clear();
    m_pressed.reset();
    look({});
    if (std::exchange(m_on, false))
        emit changed();
}

bool SketchProject::escape() {
    const bool was = m_on;
    end();
    return was;
}

QString SketchProject::hint() const {
    if (!m_entity.isEmpty())
        return tr("Click the edge that %1 follows from now on · Esc leaves it as it is").arg(m_name.isEmpty() ? tr("this shape") : m_name);
    return tr("Click an edge of a part to project it, or a face for all its edges · Esc ends the tool");
}

/** The edge in reach, or else the face; a new source can only be an edge. */
std::optional<render::Item> SketchProject::itemAt(const QPointF &at) const {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto find = [&](double reach) { return m_viewport.scene().pick(m_viewport.camera(), size, {at.x(), at.y()}, reach); };
    auto hit = find(render::Scene::REACH);
    if (hit && hit->item.kind == render::Kind::vertex)
        hit = find(0);
    if (!hit || (hit->item.kind != render::Kind::edge && (hit->item.kind != render::Kind::face || !m_entity.isEmpty())))
        return {};
    return hit->item;
}

/** Asks the core about the item that the pointer is on, once. */
void SketchProject::look(const std::optional<render::Item> &item) {
    if (m_lit == item)
        return;
    m_lit = item;
    m_edges = {};
    m_problem.clear();
    m_ghost.reset();
    m_viewport.update();
    if (!m_lit || !m_sketch)
        return;
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id},
                           {QStringLiteral("body"), QString::fromStdString(m_lit->body)},
                           {m_lit->kind == render::Kind::edge ? QStringLiteral("edge") : QStringLiteral("face"), double(m_lit->number)}};
    const auto text = m_project.query(QStringLiteral("sketch_projection"), QJsonDocument(args).toJson(), &m_problem);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    m_edges = answer[QLatin1String("edges")].toArray();
    if (text)
        m_problem = answer[QLatin1String("problem")].toString();
    render::Drawing ghost(m_sketch->place);
    for (const auto &entity : answer[QLatin1String("entities")].toArray())
        if (const auto line = outlineOf(entity.toObject()); !line.empty())
            ghost.line(line);
    if (!ghost.empty())
        m_ghost = ghost.body();
}

void SketchProject::hover(const std::optional<QPointF> &at) {
    if (m_on && isShown())
        look(at ? itemAt(*at) : std::nullopt);
}

bool SketchProject::press(const QMouseEvent &event, bool) {
    const auto at = event.position();
    if (!m_on || !isShown() || event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() ||
        m_viewport.isOnCorner(at))
        return false;
    m_viewport.setFocus();
    m_pressed = at;
    return true;
}

bool SketchProject::release(const QMouseEvent &event) {
    const auto pressed = std::exchange(m_pressed, {});
    if (!pressed || QLineF(*pressed, event.position()).length() >= QApplication::startDragDistance())
        return true;
    look(itemAt(event.position()));
    take();
    return true;
}

/** Takes what the pointer is on, or says why not. */
void SketchProject::take() {
    if (!m_lit)
        return emit said(m_entity.isEmpty() ? tr("No part is there. Click an edge or a face of one") : tr("Click an edge of a part"));
    if (m_edges.isEmpty() || (m_entity.isEmpty() && !m_problem.isEmpty()))
        return emit said(m_problem);
    QJsonObject args{{QStringLiteral("feature"), m_sketch->id}};
    if (m_entity.isEmpty()) {
        args.insert(QStringLiteral("edges"), m_edges);
        if (!m_project.execute(commandText(QStringLiteral("project_edges"), args, newId())))
            emit said(m_project.problem());
        return;
    }
    args.insert(QStringLiteral("entity"), m_entity);
    args.insert(QStringLiteral("edge"), m_edges.first());
    const auto name = m_name;
    if (!m_project.execute(commandText(QStringLiteral("relink_edge"), args, newId())))
        return emit said(m_project.problem());
    end();
    emit said(tr("%1 follows the edge that you picked").arg(name.isEmpty() ? tr("This shape") : name));
}

void SketchProject::draw(render::View &view, const ViewColours &colours) {
    if (!m_on || !m_lit)
        return;
    view.hovered = *m_lit;
    const auto &c = colours.accent;
    if (m_ghost)
        view.layers.push_back({.body = m_ghost, .fill = {}, .line = {c.redF(), c.greenF(), c.blueF(), c.alphaF()}, .width = 3, .over = true});
}
