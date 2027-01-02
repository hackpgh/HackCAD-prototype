/**
 * @file
 * The Fit tool: the gap of a fit for the part that goes in, and the test pieces that find the right gap (SCR-MODEL-09).
 */
#pragma once

#include "fit_panel.h"
#include "model_operation_mode.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <optional>

/**
 * The tool "fits". A body selected first, or the body clicked, is the part that goes in (E1); the panel shows the fit chosen with the
 * value it takes and where it comes from (view `fit`). Test fit, Enter or OK, adds one add_fit_test: five pieces around the gap as a
 * part of their own (R-FEAT-025 C2). A size of "Which one fitted?" saves that gap with save_fit, and every use of the fit follows (C4).
 * Nothing is drawn as a ghost: the pieces are a part of their own, apart from the model.
 */
class FitMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work. */
    explicit FitMode(const ModeHost &host);
    ~FitMode() override;

    FitPanel &panel() const { return *m_panel; }
    /** The body that goes in; empty while there is none. */
    const QString &body() const { return m_body; }

    MODEL_OPERATION_PUBLIC_OVERRIDES
    bool hintFades() const override;

private:
    MODEL_OPERATION_STEP_OVERRIDES
    void useBody(const QString &body) override;
    QJsonObject fitView() const;
    QList<double> testSizes(const QJsonObject &fit) const;
    void save(double gap);
    void refresh();

    FitPanel *m_panel;
    QString m_body, m_part, m_saved;
    std::optional<double> m_savedGap; ///< A gap saved, whose places are counted when the rebuild has ended.
};
