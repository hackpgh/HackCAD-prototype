/**
 * @file
 * The fields of the tool Panel from boards in the properties (SCR-WOOD-05).
 */
#pragma once

#include "board_ends.h"
#include "stocked_panel.h"

#include <QJsonObject>

/** The panel of a glued-up part: its size, how wide the boards are, how many it takes, and their ends with the rings. */
class GlueUpPanel : public StockedPanel {
    Q_OBJECT
public:
    GlueUpPanel(Project &project, QWidget *parent);

    BoardEnds &ends() const { return *m_ends; }
    /** Starts again with usual sizes; boards wider than the lumber of the project are not offered. */
    void reset();
    /** Shows the settings of a panel that is there. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);
    /** Shows what the view `glue_up_preview` says. */
    void showPreview(const QJsonObject &preview);

private:
    WrappedLabel *m_boards, *m_hint;
    BoardEnds *m_ends;
};
