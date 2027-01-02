/**
 * @file
 * The tool Joinery: two parts that meet get a joint that changes both (SCR-WOOD-03).
 */
#pragma once

#include "joint_ghost.h"
#include "joint_panel.h"
#include "previewed_mode.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <vector>

class LongerParts;

namespace render {
struct Image;
}

/**
 * The tool "joinery" (R-WOOD-005, R-WOOD-006). It takes the parts that were selected before it starts, or two that are clicked, and
 * asks the core what joint they can have and what it would do; the view `joint_preview` answers on another thread. The ghost shows
 * what both parts get and lose at once (I2). Swap lets the parts change places (I3). Enter or OK adds the joint, and one in every
 * place like it, as one step of undo (I4), and LongerParts tells which parts got longer. A joint that is opened again shows its
 * settings, and what changes goes to all that were made with it.
 */
class JointMode : public PreviewedMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work; `longer` tells of the joints it makes and must live longer. */
    JointMode(const ModeHost &host, LongerParts &longer);
    ~JointMode() override;

    JointPanel &panel() const { return *m_panel; }
    /** The parts that are picked. */
    const QStringList &picked() const { return m_picked; }

    MODEL_OPERATION_PUBLIC_OVERRIDES
    bool hintFades() const override;

private:
    PREVIEWED_MODE_OVERRIDES
    void added(const QString &step) override;
    void useBody(const QString &body) override;
    void drawSizes(render::View &view);
    QStringList joints() const;

    LongerParts &m_longer;
    JointPanel *m_panel;
    QStringList m_picked;
    bool m_swapped = false; ///< Somebody decided which part gets the groove.
    QString m_first, m_second, m_group;
    QStringList m_before; ///< The joints there were when the tool started.
    JointGhost m_ghost;
    QStringList m_sizes;
    double m_ratio = 0;
    std::vector<std::shared_ptr<render::Image>> m_labels; ///< The pictures of m_sizes, at m_ratio.
};
