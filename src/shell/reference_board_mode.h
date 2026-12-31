/**
 * @file
 * The tool Reference board: a board that people have, typed from measurements (R-ELEC-025, DLG-ELEC-07).
 */
#pragma once

#include "previewed_mode.h"
#include "reference_board_panel.h"

/** The tool "reference_board". The view shows the board with its holes and ports; a click on an edge of it adds a port there (E3). */
class ReferenceBoardMode : public PreviewedMode {
    Q_OBJECT
public:
    explicit ReferenceBoardMode(const ModeHost &host);
    ReferenceBoardPanel &panel() const { return *m_panel; }

    MODEL_OPERATION_PUBLIC_OVERRIDES

private:
    PREVIEWED_MODE_OVERRIDES

    ReferenceBoardPanel *m_panel;
    QJsonObject m_place; ///< Of a board that is there.
};
