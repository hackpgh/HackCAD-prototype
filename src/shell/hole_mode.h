/**
 * @file
 * The Hole tool: where it puts holes on a face, their ghost, its panel, and the step it adds (SCR-MODEL-08).
 */
#pragma once

#include "hole_panel.h"
#include "model_operation_mode.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <optional>

class LibraryRail;

/**
 * The tool "hole" (H, I1). While it is on, a click on a flat face of a body puts a hole there; more clicks on the same face add more
 * holes to the same step, a click on another face starts again on it. The ghost shows the holes as they would be cut, red when one
 * misses the part (S2), amber when it is worth a look (S3, S4), with the words under the fields. With the pattern of a router base
 * chosen (E8, R-LIB-016 C2), a click on a round edge puts its screw holes about the middle of that edge, which they follow. Enter or OK adds one add_hole step and
 * selects it; Esc or Cancel leaves the project as it was.
 */
class HoleMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work. */
    explicit HoleMode(const ModeHost &host);
    ~HoleMode() override;

    HolePanel &panel() const { return *m_panel; }
    /** The face the holes start on, as add_hole names it; empty while none is clicked. */
    const QJsonObject &face() const { return m_face; }

    MODEL_OPERATION_PUBLIC_OVERRIDES

private:
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;
    void clear();
    void offerBases();
    /** Asks the core for the place of a hole and adds it; false when it gives none, with the reason in `why`. */
    bool place(const QString &body, const QJsonObject &where, QString &why);

    LibraryRail &m_library;
    HolePanel *m_panel;
    QJsonObject m_face;
    QString m_part;
};
