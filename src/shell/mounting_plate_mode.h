/**
 * @file
 * The tool Mounting plate: one printed plate with standoffs for several modules (R-ELEC-024, DLG-ELEC-06).
 */
#pragma once

#include "mounting_plate_panel.h"
#include "previewed_mode.h"

#include <QHash>
#include <QPointF>

/**
 * The tool "mounting_plate". The view shows the plate and where each module goes, with the old place of one that is moved. A click on a
 * module chooses it, and the arrow keys move it in steps of 1 mm (A1).
 */
class MountingPlateMode : public PreviewedMode {
    Q_OBJECT
public:
    explicit MountingPlateMode(const ModeHost &host);
    MountingPlatePanel &panel() const { return *m_panel; }

    MODEL_OPERATION_PUBLIC_OVERRIDES
    MODEL_OPERATION_GUIDE_OVERRIDES
    bool key(QKeyEvent &event) override;

private:
    PREVIEWED_MODE_OVERRIDES
    QJsonObject arguments() const;

    MountingPlatePanel *m_panel;
    QHash<QString, QPointF> m_nudges; ///< How far people moved each module, in mm.
    QJsonValue m_height;              ///< Of the lower face of a plate that is there.
};
