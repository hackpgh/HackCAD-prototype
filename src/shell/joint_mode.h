/**
 * @file
 * The tool Joinery: two parts that meet get a joint that changes both (SCR-WOOD-03).
 */
#pragma once

#include "apart_reader.h"
#include "joint_ghost.h"
#include "joint_panel.h"
#include "model_operation_mode.h"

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
class JointMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work; `longer` tells of the joints it makes and must live longer. */
    JointMode(const ModeHost &host, LongerParts &longer);
    ~JointMode() override;

    JointPanel &panel() const { return *m_panel; }
    /** The parts that are picked. */
    const QStringList &picked() const { return m_picked; }
    /** The last answer of `joint_preview`; empty while two parts are missing. */
    const QJsonObject &answer() const { return m_answer; }
    /** Whether the answer is for what the panel shows now. */
    bool isCurrent() const { return isOn() && !m_reader.isRunning() && !m_retry; }

    bool key(QKeyEvent &event) override;

    MODEL_OPERATION_PUBLIC_OVERRIDES

private:
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;
    void added(const QString &step) override;
    void useBody(const QString &body);
    void ask();
    void take(const QJsonObject &answer);
    void drawSizes(render::View &view);
    QStringList joints() const;

    LongerParts &m_longer;
    JointPanel *m_panel;
    QStringList m_picked;
    bool m_swapped = false; ///< Somebody decided which part gets the groove.
    QString m_first, m_second, m_group;
    QStringList m_before; ///< The joints there were when the tool started.
    QJsonObject m_answer;
    bool m_retry = false;  ///< The core refused to read, as it was rebuilding.
    bool m_commits = false; ///< Enter came before the answer.
    JointGhost m_ghost;
    QStringList m_sizes;
    double m_ratio = 0;
    std::vector<std::shared_ptr<render::Image>> m_labels; ///< The pictures of m_sizes, at m_ratio.
    ApartReader m_reader; ///< Last: it stops before the rest goes.
};
