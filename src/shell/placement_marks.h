/**
 * @file
 * How firmly the parts of the assembly are placed, in the 3D view (R-ASM-012 C2, UXR-ASM-001).
 */
#pragma once

#include "renderer.h"
#include "view_layer.h"

#include <QObject>

#include <memory>

class AssemblyWork;
class Viewport;

/**
 * Draws a part that is not placed at all with a dashed outline and the tag "free", and one that is partly placed with an arrow for each
 * way that it can still go; a placed part looks as it always does. The shapes tell them apart, not only the colours. Shown only while
 * parts are positioned, or where a rule positions one, so that an assembly that was put together by hand stays plain.
 */
class PlacementMarks : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view. */
    PlacementMarks(AssemblyWork &work, Viewport &viewport, QObject *parent);

    /** Leaves the marks out while the parts are shown apart, where they do not stand. */
    void setLeftOut(bool isLeftOut);

    void draw(render::View &view, const ViewColours &colours) override;

private:
    void tag(render::View &view, const render::Bounds &box);

    AssemblyWork &m_work;
    Viewport &m_view;
    std::shared_ptr<const render::Image> m_tag;
    double m_tagRatio = 0;
    bool m_isLeftOut = false;
};
