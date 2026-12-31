#include "toolpath_layer.h"

#include "ghosts.h"
#include "theme.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double WHOLE = 1e9;    ///< In mm: a dash that no path is longer than, so that a line stays in one piece.
constexpr double DOT = 1.5;      ///< Of the way above the blank, in mm, as the gap after it.
constexpr double MARK = 2;       ///< From the middle of a cross to the end of an arm, in mm.
constexpr float FADED = 0.25F;   ///< Of the operations that are not selected.

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

render::Lines crosses(const QList<UnreachedPlace> &places) {
    render::Lines lines;
    for (const auto &place : places)
        for (const auto &arm : {render::Vec3{MARK, 0, 0}, render::Vec3{0, MARK, 0}, render::Vec3{0, 0, MARK}})
            lines.push_back({place.at - arm, place.at + arm});
    return lines;
}

} // namespace

ToolpathLayer::ToolpathLayer(Viewport &viewport, WorkspaceSwitch &workspaces, QObject *parent) : QObject(parent), m_viewport(viewport), m_workspaces(workspaces) {
    m_viewport.addLayer(*this, Rank::Toolpaths);
    m_viewport.keep(*this);
}

void ToolpathLayer::setPaths(const QList<OperationPath> &paths) {
    m_bodies.clear();
    for (const auto &path : paths)
        m_bodies.insert(path.id, {.cuts = render::dashes(path.cuts, WHOLE, 0), .above = render::dashes(path.above, DOT, DOT),
                                  .marks = render::dashes(crosses(path.unreached), WHOLE, 0)});
    m_viewport.update();
}

void ToolpathLayer::show(const QSet<QString> &operations, const QString &selected) {
    m_shown = operations;
    m_selected = selected;
    m_viewport.update();
}

// trace: R-CAM-009.C10
ToolpathLayer::Drawn ToolpathLayer::drawn(const QString &operation) const {
    if (m_workspaces.workspace() != WorkspaceSwitch::Cam || !m_shown.contains(operation) || !m_bodies.contains(operation))
        return {};
    auto drawn = m_bodies.value(operation);
    drawn.strength = m_selected.isEmpty() || operation == m_selected ? 1.0F : FADED;
    if (operation != m_selected)
        drawn.marks.reset();
    return drawn;
}

void ToolpathLayer::draw(render::View &view, const ViewColours &colours) {
    for (const auto &operation : std::as_const(m_shown)) {
        const auto path = drawn(operation);
        const auto put = [&](const std::shared_ptr<const render::Body> &body, const QColor &tint, double width) {
            if (body)
                view.layers.push_back({.body = body, .fill = {}, .line = colour(tint, path.strength), .width = width, .over = true});
        };
        put(path.cuts, colours.accent, 1.5);
        put(path.above, colours.accent, 1);
        put(path.marks, colours.ghostCheck, 2.5);
    }
}
