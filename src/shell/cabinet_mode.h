/**
 * @file
 * The tool Cabinet: five panels from an outside size, joined at once (DLG-WOOD-01).
 */
#pragma once

#include "cabinet_panel.h"
#include "joint_ghost.h"
#include "previewed_mode.h"

#include <QJsonObject>
#include <QString>

#include <optional>

/**
 * The tool "cabinet" (R-WOOD-008). The ghost shows the five panels for the sizes in the panel; OK adds them with their joints as one step
 * of undo. Afterwards CabinetFacts lists the panels. A cabinet that is opened again keeps what was changed in single panels (C5).
 */
class CabinetMode : public PreviewedMode {
    Q_OBJECT
public:
    explicit CabinetMode(const ModeHost &host);
    CabinetPanel &panel() const { return *m_panel; }

    MODEL_OPERATION_PUBLIC_OVERRIDES

private:
    PREVIEWED_MODE_OVERRIDES

    CabinetPanel *m_panel;
    JointGhost m_ghost;
    QJsonObject m_kept; ///< The place and the offset of a cabinet that is opened again, which the panel does not show.
};
