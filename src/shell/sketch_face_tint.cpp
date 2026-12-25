#include "sketch_face_tint.h"

#include "drawing.h"
#include "project.h"
#include "renderer.h"
#include "sketch_canvas.h"
#include "theme.h"
#include "viewport.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace {

constexpr float FILL = 0.12F; // so light that every colour of the sketch stays as it is
constexpr double BORDER = 1;  // pixel

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

} // namespace

SketchFaceTint::SketchFaceTint(Project &project, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_viewport(viewport) {
    connect(&project, &Project::bodiesChanged, this, &SketchFaceTint::ask);
}

void SketchFaceTint::setSketch(const std::optional<SketchState> &sketch) {
    const auto face = sketch && !sketch->lostFace ? sketch->attachment[QLatin1String("face")].toObject() : QJsonObject();
    const auto on = QString::fromUtf8(QJsonDocument(face).toJson(QJsonDocument::Compact));
    const auto id = face.isEmpty() ? QString() : sketch->id;
    if (id == m_sketch && on == m_on)
        return; // as during a drag, which changes shapes only
    if (id != m_sketch)
        m_before.clear();
    m_sketch = id;
    m_on = on;
    m_faces.clear();
    m_made.reset();
    m_tint.reset();
    ask();
}

void SketchFaceTint::setBefore(const QString &step) {
    if (std::exchange(m_before, step) != step)
        ask();
}

void SketchFaceTint::ask() {
    m_asks = !m_sketch.isEmpty();
    if (m_asks)
        m_viewport.update();
}

/** Asks the core for the faces; nothing changes while it is busy, and the next picture asks again. */
void SketchFaceTint::read() {
    QJsonObject request{{QStringLiteral("sketch"), m_sketch}};
    if (!m_before.isEmpty())
        request.insert(QStringLiteral("before"), m_before);
    const auto answer = m_project.query(QStringLiteral("sketch_faces"), QJsonDocument(request).toJson(QJsonDocument::Compact));
    if (!answer)
        return;
    m_asks = false;
    m_made.reset();
    m_faces.clear();
    const auto bodies = QJsonDocument::fromJson(*answer)[QLatin1String("bodies")].toArray();
    for (const auto &body : bodies)
        for (const auto &number : body[QLatin1String("faces")].toArray())
            m_faces.emplace_back(body[QLatin1String("body")].toString().toStdString(), std::uint32_t(number.toInt()));
}

/** Makes the tint from the faces as the view shows them, unless it is made of the same already. */
void SketchFaceTint::make() {
    Made now{.bodies = {}, .cut = m_viewport.cut()};
    for (const auto &[body, number] : m_faces)
        now.bodies.push_back(m_viewport.scene().find(body)); // null when it is hidden
    if (m_made == now)
        return;
    render::Drawing drawing({});
    for (std::size_t i = 0; i < m_faces.size(); ++i)
        if (now.bodies[i])
            drawing.face(*now.bodies[i], m_faces[i].second, now.cut ? &*now.cut : nullptr);
    m_tint = drawing.body();
    m_made = std::move(now);
}

void SketchFaceTint::draw(render::View &view, const ViewColours &colours) {
    if (m_sketch.isEmpty() || !m_viewport.showsBodies())
        return;
    if (m_asks)
        read();
    if (!m_asks) // else the numbers may be those of other bodies than the view has now
        make();
    if (m_tint)
        view.layers.push_back({.body = m_tint, .fill = colour(colours.plane, FILL), .line = colour(colours.planeEdge, 1), .width = BORDER, .over = false});
}
