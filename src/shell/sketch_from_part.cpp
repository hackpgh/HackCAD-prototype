#include "sketch_from_part.h"

#include "ghosts.h"
#include "project.h"
#include "sketch_command.h"
#include "theme.h"
#include "view_modes.h"

#include <QApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLineF>
#include <QMouseEvent>

#include <cstddef>
#include <limits>
#include <optional>
#include <utility>

namespace {

render::Vec3 point(const float (&at)[3]) { return {at[0], at[1], at[2]}; }

} // namespace

SketchFromPart::SketchFromPart(Project &project, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_viewport(viewport), m_card(viewport, viewport.drawsIntoWindow()) {
    connect(&viewport.modes(), &ViewModes::changed, this, [this] { m_pressed.reset(); });
    // Other shapes have other edges; the outline is made again from the new ones.
    connect(&project, &Project::bodiesChanged, this, [this] {
        m_lit.reset();
        if (!m_outlined.isEmpty())
            outline(std::exchange(m_outlined, {}));
    });
    connect(&m_card, &NamedFeaturesCard::partWanted, this, [this](const QString &part) { show({{QStringLiteral("part"), part}}, std::nullopt); });
    connect(&m_card, &NamedFeaturesCard::tickWanted, this, &SketchFromPart::tick);
    connect(&m_card, &NamedFeaturesCard::hovered, this, &SketchFromPart::outline);
    connect(&m_card, &NamedFeaturesCard::closed, this, [this] {
        end();
        m_viewport.setFocus();
    });
    viewport.addLayer(*this, Rank::SketchTools);
    viewport.installEventFilter(this); // a view of another size has the part elsewhere
    m_card.keepClearOf(viewport.corner());
}

/** The card stays beside the point of the part it was opened at when the view gets another size. */
bool SketchFromPart::eventFilter(QObject *watched, QEvent *event) {
    if (watched == &m_viewport && event->type() == QEvent::Resize && m_anchor && m_card.isVisible()) {
        const auto seen = m_viewport.camera().project(*m_anchor, {double(m_viewport.width()), double(m_viewport.height())}).at;
        m_card.moveTo(QPoint(int(seen.x), int(seen.y)));
    }
    return QObject::eventFilter(watched, event);
}

void SketchFromPart::use(const QString &, const SketchSelected &) {
    const bool wasOn = m_on;
    end();
    if (wasOn || !m_sketch)
        return;
    m_on = true;
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus();
    emit changed();
}

void SketchFromPart::setSketch(const std::optional<SketchState> &sketch) {
    m_sketch = sketch;
    if (!m_on)
        return;
    if (!m_sketch)
        return end();
    if (m_card.isVisible()) // S2: what a tick, an undo or a redo did is ticked or not
        show({{QStringLiteral("part"), m_card.part()}}, std::nullopt);
}

/** Ends the tool and tells it, when it was on. */
void SketchFromPart::end() {
    m_pressed.reset();
    m_lit.reset();
    m_card.close();
    outline({});
    if (std::exchange(m_on, false))
        emit changed();
}

bool SketchFromPart::escape() {
    const bool was = m_on;
    end();
    return was;
}

QString SketchFromPart::hint() const {
    if (m_card.isVisible())
        return tr("Tick features to project · Click another part to list it · Esc ends the tool");
    return tr("Click a part to list its named features · Esc ends the tool");
}

bool SketchFromPart::list(const QString &part, const QPoint &at) {
    if (!m_on)
        use({}, {});
    return show({{QStringLiteral("part"), part}}, at);
}

/** Asks the core for the list of a part, and opens the card at a point or fills it where it is. */
bool SketchFromPart::show(const QJsonObject &args, const std::optional<QPoint> &at) {
    if (!m_sketch)
        return false;
    auto asked = args;
    asked.insert(QStringLiteral("sketch"), m_sketch->id);
    QString problem;
    const auto text = m_project.query(QStringLiteral("named_features"), QJsonDocument(asked).toJson(), &problem);
    const auto answer = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (text)
        problem = answer[QLatin1String("problem")].toString();
    if (!problem.isEmpty()) {
        emit said(problem);
        return false;
    }
    const bool wasOpen = m_card.isVisible();
    if (at) {
        const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
        const auto hit = m_viewport.scene().pick(m_viewport.camera(), size, {double(at->x()), double(at->y())}, render::Scene::REACH);
        m_anchor = hit ? std::optional(hit->point) : std::nullopt;
        m_card.open(answer, *at);
    }
    else
        m_card.fill(answer);
    if (!wasOpen)
        emit changed(); // another hint
    return true;
}

/** C5: all edges of the feature come in as one step, or go. The card shows what the core did when the sketch is read again. */
void SketchFromPart::tick(const QString &feature, bool on) {
    if (!m_sketch)
        return;
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("named"), feature}, {QStringLiteral("on"), on}};
    if (!m_project.execute(commandText(QStringLiteral("project_feature"), args, newId())))
        emit said(m_project.problem());
}

/** C4: the edges of the feature, which are drawn over everything else; none for an empty ID, or while the model is rebuilt. */
void SketchFromPart::outline(const QString &feature) {
    if (feature == m_outlined && (m_outline || feature.isEmpty()))
        return;
    m_outlined = feature;
    m_outline.reset();
    m_edges = 0;
    m_viewport.update();
    if (feature.isEmpty())
        return;
    const auto text = m_project.query(QStringLiteral("feature_edges"), QJsonDocument(QJsonObject{{QStringLiteral("feature"), feature}}).toJson());
    render::Lines lines;
    for (const auto &value : QJsonDocument::fromJson(text.value_or(QByteArray())).object()[QLatin1String("bodies")].toArray()) {
        const auto one = value.toObject();
        const auto *body = m_viewport.scene().find(one[QLatin1String("body")].toString().toStdString());
        if (!body)
            continue;
        for (const auto &number : one[QLatin1String("edges")].toArray()) {
            const auto edge = std::size_t(number.toInteger());
            if (edge >= body->edges.size())
                continue;
            ++m_edges;
            const auto range = body->edges[edge];
            for (auto i = range.first; i < range.first + range.count; ++i)
                lines.push_back({point(body->segments[i].from), point(body->segments[i].to)});
        }
    }
    if (!lines.empty())
        m_outline = render::dashes(lines, std::numeric_limits<float>::max(), 0); // no line is as long as this dash
}

/** Any face or edge of a part; the body tells the core which part it is. */
std::optional<render::Item> SketchFromPart::itemAt(const QPointF &at) const {
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto hit = m_viewport.scene().pick(m_viewport.camera(), size, {at.x(), at.y()}, render::Scene::REACH);
    if (!hit || hit->item.body.empty())
        return {};
    return hit->item;
}

void SketchFromPart::hover(const std::optional<QPointF> &at) {
    if (!m_on || !isShown())
        return;
    const auto item = at ? itemAt(*at) : std::nullopt;
    if (item != m_lit) {
        m_lit = item;
        m_viewport.update();
    }
}

bool SketchFromPart::press(const QMouseEvent &event, bool) {
    const auto at = event.position();
    if (!m_on || !isShown() || event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() ||
        m_viewport.isOnCorner(at))
        return false;
    m_pressed = at;
    return true;
}

bool SketchFromPart::release(const QMouseEvent &event) {
    const auto pressed = std::exchange(m_pressed, {});
    if (!pressed || QLineF(*pressed, event.position()).length() >= QApplication::startDragDistance())
        return true;
    const auto item = itemAt(event.position());
    if (!item) {
        emit said(tr("No part is there. Click a face or an edge of one"));
        return true;
    }
    const auto place = event.position().toPoint();
    show({{QStringLiteral("body"), QString::fromStdString(item->body)}}, m_card.isVisible() ? std::nullopt : std::optional(place));
    return true;
}

void SketchFromPart::draw(render::View &view, const ViewColours &colours) {
    if (!m_on)
        return;
    if (m_lit && !m_card.isVisible() && m_viewport.scene().has(*m_lit))
        view.hovered = *m_lit;
    const auto &c = colours.accent;
    if (m_outline)
        view.layers.push_back({.body = m_outline, .fill = {}, .line = {float(c.redF()), float(c.greenF()), float(c.blueF()), 1}, .width = 3, .over = true});
}
