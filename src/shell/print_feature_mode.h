/**
 * @file
 * The Print features tool: a snap fit, a living hinge or a spring between two bodies, printed in place (SCR-MODEL-15).
 */
#pragma once

#include "model_operation_mode.h"
#include "print_feature_panel.h"

#include <QPointF>
#include <QString>

#include <array>
#include <optional>

/**
 * The tool "print_features". The first body clicked, or selected before the tool starts, is the body with the hooks, the first half
 * of a hinge or the moving body; the second is the one it holds on to or moves against (S1). The sizes the printer suggests come
 * from the view print_feature_sizes (E5). The ghost shows the step, or why it cannot be built: a strip thinner than the printer can
 * make (S2), no room for the spring's travel (S3). Enter or OK adds one add_snap_fit, add_living_hinge or add_spring; Test fit opens
 * the Fit tool on the first body (E6). Esc or Cancel leaves the project as it was.
 */
class PrintFeatureMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work. */
    explicit PrintFeatureMode(const ModeHost &host);
    ~PrintFeatureMode() override;

    PrintFeaturePanel &panel() const { return *m_panel; }
    /** The two bodies picked, in the order they were clicked; empty while there is none. */
    const std::array<QString, 2> &bodies() const { return m_bodies; }

    MODEL_OPERATION_PUBLIC_OVERRIDES

private:
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;
    void useBody(const QString &body);
    void showBodies();
    QString bodyName(const QString &body) const;
    void readSizes();

    PrintFeaturePanel *m_panel;
    std::array<QString, 2> m_bodies;
    QString m_part;
};
