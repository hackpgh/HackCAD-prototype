/**
 * @file
 * The tool Cutout: openings in a shell for the controls, the ports or the displays of a board (R-ELEC-027 C2, R-ELEC-028, R-ELEC-038 C2, DLG-ELEC-04).
 */
#pragma once

#include "cutout_panel.h"
#include "previewed_mode.h"

/**
 * The tool "cutout". A click on a board picks it, and a click on any other part picks the shell. The view shows the edges of the
 * openings on the shell, and that of the control or port whose row is chosen stronger.
 */
class CutoutMode : public PreviewedMode {
    Q_OBJECT
public:
    explicit CutoutMode(const ModeHost &host);
    CutoutPanel &panel() const { return *m_panel; }

    MODEL_OPERATION_PUBLIC_OVERRIDES
    MODEL_OPERATION_GUIDE_OVERRIDES

private:
    PREVIEWED_MODE_OVERRIDES
    void useBody(const QString &body) override;
    /** What the view says before anything is picked: the boards with controls or ports. */
    QJsonObject offer() const;

    CutoutPanel *m_panel;
};
