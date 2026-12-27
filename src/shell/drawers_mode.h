/**
 * @file
 * The tool Drawers: 1 to 12 drawers for the opening of a cabinet (DLG-WOOD-01 E4 to E7).
 */
#pragma once

#include "drawers_panel.h"
#include "joint_ghost.h"
#include "previewed_mode.h"

#include <QJsonObject>
#include <QString>

class LibraryRail;

/**
 * The tool "drawers" (R-WOOD-009). It takes the cabinet that is selected or clicked, or the only one without drawers. The slides come from
 * the parts of the library with the tag "drawer slide"; while the library is still read, the core has those it is built with, and the
 * window does not wait.
 */
class DrawersMode : public PreviewedMode {
    Q_OBJECT
public:
    explicit DrawersMode(const ModeHost &host);
    DrawersPanel &panel() const { return *m_panel; }
    /** The step of the cabinet that gets the drawers; empty while none is picked. */
    const QString &cabinet() const { return m_cabinet; }

    MODEL_OPERATION_PUBLIC_OVERRIDES

private:
    PREVIEWED_MODE_OVERRIDES
    void useBody(const QString &body) override;
    void offerSlides();

    LibraryRail &m_library;
    DrawersPanel *m_panel;
    QString m_cabinet;
    JointGhost m_ghost;
};
