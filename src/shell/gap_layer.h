/**
 * @file
 * The gaps between two nets that the bit cannot enter, in the 3D view of the CAM tab (SCR-CAM-05 E4).
 */
#pragma once

#include "isolation_panel.h"
#include "view_layer.h"

#include <QList>
#include <QObject>

#include <memory>

class Viewport;
namespace render {
class Body;
}

/** Puts a ring around each gap, a larger one around the chosen gap, and brings that one into the middle of the view. */
class GapLayer : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view. */
    GapLayer(Viewport &viewport, QObject *parent);

    /** Shows these gaps, or none. */
    void show(const QList<CopperGap> &gaps, int chosen);
    /** Looks at a gap from where the view looks now, near enough to see it. */
    void lookAt(const CopperGap &gap);

    const std::shared_ptr<const render::Body> &rings() const { return m_rings; }
    const std::shared_ptr<const render::Body> &chosen() const { return m_chosen; }

    void draw(render::View &view, const ViewColours &colours) override;

private:
    Viewport &m_viewport;
    std::shared_ptr<const render::Body> m_rings, m_chosen; ///< Null when there is none.
};
