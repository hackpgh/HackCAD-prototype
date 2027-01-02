/**
 * @file
 * The tool Enclosure: a printed case in two parts around a board (R-ELEC-026, R-ELEC-027, DLG-ELEC-03).
 */
#pragma once

#include "enclosure_panel.h"
#include "previewed_mode.h"

/**
 * The tool "enclosure". A click on a board picks it. The view shows the lines of the case, its lid lifted, and the opening of the port
 * whose row is pointed at. The steps of the base and of the lid both open this panel again.
 */
class EnclosureMode : public PreviewedMode {
    Q_OBJECT
public:
    explicit EnclosureMode(const ModeHost &host);
    EnclosurePanel &panel() const { return *m_panel; }
    /** Starts the tool with a board: Enclosure from board in a menu (I1). */
    void startWith(const QString &board);

    MODEL_OPERATION_PUBLIC_OVERRIDES
    MODEL_OPERATION_GUIDE_OVERRIDES

private:
    PREVIEWED_MODE_OVERRIDES
    void useBody(const QString &body) override;

    EnclosurePanel *m_panel;
};
