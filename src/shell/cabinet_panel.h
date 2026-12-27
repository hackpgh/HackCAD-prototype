/**
 * @file
 * The fields of the tool Cabinet in the properties (DLG-WOOD-01 E1, E2).
 */
#pragma once

#include "stocked_panel.h"

#include <QJsonObject>

/**
 * The panel of a cabinet: its three outside sizes, how its panels are joined, and the sheet they are cut from. It starts with the sizes
 * of a common base cabinet, so that a newcomer sees one at once.
 */
class CabinetPanel : public StockedPanel {
    Q_OBJECT
public:
    CabinetPanel(Project &project, QWidget *parent);

    /** Starts again with the usual sizes. */
    void reset();
    /** Shows the settings of a cabinet that is there. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);
    /** Shows what the view `cabinet_preview` says: why it cannot be made, and the size to blame. */
    void showPreview(const QJsonObject &preview) { showRefusal(preview[QLatin1StringView("problem")].toString(), preview[QLatin1StringView("field")].toString()); }
};
