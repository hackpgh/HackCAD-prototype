/**
 * @file
 * The Split tool: a split with pins, dovetails or bosses, a two-part enclosure, or a lip on a split (SCR-MODEL-10).
 */
#pragma once

#include "model_operation_mode.h"
#include "split_panel.h"

#include <QPointF>
#include <QString>

#include <array>
#include <optional>

/**
 * The tool "split". A body selected first, or the body of a face clicked, is the one to split or to make an enclosure of; the cut
 * starts in the middle of it (E2), and with "A flat face…" the next flat face clicked is the one to split along. A lip goes on a split
 * of the part that is chosen in the panel (E9), or between two bodies that are already apart: the first clicked or selected has the
 * lip, the second the groove (R-FEAT-034). The ghost shows the back half, or why the step cannot be built: the plane that
 * misses the body, the pins without material round them (S1, S2). Enter or OK adds one add_split, add_enclosure or add_lip; a
 * two-part enclosure is Shell, Split and Lip as one group, one undo (I3). Esc or Cancel leaves the project as it was.
 */
class SplitMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work. */
    explicit SplitMode(const ModeHost &host);
    ~SplitMode() override;

    SplitPanel &panel() const { return *m_panel; }
    /** The body with the lip and the one with the groove, between two bodies; empty while there is none. */
    const std::array<QString, 2> &lipBodies() const { return m_lipBodies; }
    /** The body to split; empty while there is none. */
    const QString &body() const { return m_body; }

    MODEL_OPERATION_PUBLIC_OVERRIDES
    std::optional<bool> hasOwnPick(const QString &what) const override;

private:
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;
    void useBody(const QString &body) override;
    void placeMiddle();
    void readSplits();
    void useLipBody(const QString &body);

    SplitPanel *m_panel;
    QString m_body, m_part;
    std::array<QString, 2> m_lipBodies; ///< The body with the lip and the one with the groove, in the order clicked
};
