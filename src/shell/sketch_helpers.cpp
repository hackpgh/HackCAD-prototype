#include "sketch_helpers.h"

#include <QKeySequence>

#include <algorithm>

SketchHelpers::SketchHelpers(Project &project, SketchRules &rules, Viewport &viewport, QObject *parent)
    : QObject(parent), view(viewport), face(project, viewport, this), values(project, viewport, viewport.drawsIntoWindow()), field(project, viewport, viewport.drawsIntoWindow()), drawing(project, viewport, values, this),
      pace(project, this), picks(project, pace, viewport, this), marks(rules, viewport, this), corners(project, picks, viewport, this), clash(rules, marks, viewport, this), arrows(rules, picks, marks, viewport, this),
      constrain(project, rules, picks, viewport, this), origin(project, picks, viewport, this), sizes(project, rules, marks, picks, field, viewport, this),
      measuring(project, rules, marks, picks, field, viewport, this), edits(project, viewport, values, this), projecting(project, viewport, this),
      fromPart(project, viewport, this), overlays(project, picks, viewport, this), shapes(project, picks, viewport, this), pattern(project, picks, viewport, this), text(project, viewport, this),
      enter(&viewport) {
    picks.setCover([this](const QPointF &at) { return marks.covers(at); });
    marks.setHeld([this](const QString &shape) { // their marks stay at any zoom (R-SKT-046 C5)
        const auto &items = picks.items();
        return (!shape.isEmpty() && shape == picks.hovered()) || std::any_of(items.begin(), items.end(), [&](const SketchItem &item) { return item.entity == shape; });
    });
    connect(&constrain, &SketchConstrain::menuOpens, &origin, &SketchOrigin::addTo);
    connect(&constrain, &SketchConstrain::menuOpens, &overlays, &SketchOverlays::addSelected);
    connect(&constrain, &SketchConstrain::menuOpens, &pattern, &SketchPattern::addTo);
    enter.setObjectName(QStringLiteral("finishSketch"));
    enter.setShortcuts({QKeySequence(Qt::Key_Return), QKeySequence(Qt::Key_Enter)});
    enter.setShortcutContext(Qt::WidgetShortcut); // a button or a field takes it first
    enter.setEnabled(false);
    viewport.addAction(&enter);
    add(edits);
    add(drawing);
    add(measuring);
    add(projecting);
    add(fromPart);
    add(overlays);
    add(shapes);
    add(pattern);
    add(text);
    viewport.keep(*this);
}

SketchTool *SketchHelpers::familyOf(const QString &tool) const {
    for (auto *family : m_tools)
        if (family->has(tool))
            return family;
    return nullptr;
}

SketchTool *SketchHelpers::familyOn() const {
    for (auto *family : m_tools)
        if (!family->active().isEmpty())
            return family;
    return nullptr;
}
