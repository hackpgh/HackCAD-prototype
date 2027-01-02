#include "preview_ghost.h"

#include "ghosts.h"
#include "sketch_command.h"
#include "theme.h"

#include <QJsonObject>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace {

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

/** The edges of a body as dashes, a little longer for a larger one. */
std::shared_ptr<const render::Body> dashedEdges(const render::Body &body) {
    render::Lines lines;
    lines.reserve(body.segments.size());
    for (const auto &segment : body.segments)
        lines.push_back({{segment.from[0], segment.from[1], segment.from[2]}, {segment.to[0], segment.to[1], segment.to[2]}});
    const auto size = body.bounds.high - body.bounds.low;
    const double dash = std::clamp(std::sqrt(render::dot(size, size)) / 60, 0.2, 5.0);
    return render::dashes(lines, dash, dash * 0.6);
}

} // namespace

PreviewGhost::PreviewGhost(Project &project, QObject *parent) : QObject(parent), m_project(project) {
    connect(&m_project, &Project::previewReady, this, &PreviewGhost::take);
}

void PreviewGhost::request(const QString &type, const QJsonObject &args) {
    m_asked = m_project.requestPreview(commandText(type, args, {}));
    if (m_asked != 0)
        return; // the last ghost stays until this one is ready (S4)
    m_shown = 0;
    m_failed = true;
    m_reason = m_project.problem();
    m_check.clear();
    m_marks = {};
    m_element = 0;
    emit changed();
}

void PreviewGhost::clear() {
    m_project.cancelPreview();
    m_asked = m_shown = 0;
    m_failed = m_removes = false;
    m_element = 0;
    m_reason.clear();
    m_check.clear();
    m_marks = {};
    m_body.reset();
    m_edges.reset();
    emit changed();
}

void PreviewGhost::take(quint64 number) {
    if (number != m_asked || m_asked == 0)
        return; // asked for by another tool, or dropped meanwhile
    auto preview = m_project.takePreview();
    if (!preview)
        return;
    m_shown = quint64(preview->result[QLatin1String("number")].toInteger());
    m_failed = preview->result[QLatin1String("state")].toString() == QLatin1String("failed");
    m_reason = m_failed ? (preview->result[QLatin1String("reason")].toString() + u' ' + preview->result[QLatin1String("advice")].toString()).trimmed()
                        : QString();
    if (m_failed && m_reason.isEmpty())
        m_reason = tr("This step cannot be built.");
    m_check = m_failed ? QString() : preview->result[QLatin1String("check")].toString();
    m_marks = {};
    for (const auto name : {QLatin1String("artwork"), QLatin1String("inlay"), QLatin1String("carving")})
        if (preview->result.contains(name))
            m_marks = preview->result[name].toObject();
    m_element = m_failed ? std::uint32_t(preview->result[QLatin1String("element")].toInteger()) : 0;
    if (!m_failed) {
        m_removes = preview->result[QLatin1String("removes")].toBool();
        show(preview->mesh ? std::make_shared<const render::Body>(*preview->mesh) : nullptr);
    } // a red ghost keeps the shape of the last one that could be built
    emit changed();
}

void PreviewGhost::show(const std::shared_ptr<const render::Body> &body) {
    m_body = body;
    m_edges = body ? dashedEdges(*body) : nullptr;
}

void PreviewGhost::draw(render::View &view, const ViewColours &colours) const {
    if (!m_body)
        return;
    const bool redCut = m_redCuts && m_removes; // it lies inside the body, so its surfaces are seen through that
    const auto &tint = m_failed || redCut ? colours.ghostFailed : m_check.isEmpty() ? colours.ghost : colours.ghostCheck;
    view.layers.push_back({.body = m_body, .fill = colour(tint, 0.3F), .line = colour(tint, 0), .width = 1, .over = redCut, .through = redCut});
    if (m_edges)
        view.layers.push_back({.body = m_edges, .fill = {}, .line = colour(tint, 1), .width = 1.5, .over = true});
}
