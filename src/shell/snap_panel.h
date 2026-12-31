/**
 * @file
 * The panel of a motor at the end of a rail (R-MOT-007, SCR-MOTION-02.E8).
 */
#pragma once

#include "assembly_tool.h"

#include <QJsonObject>

class LengthField;
class Project;
class QCheckBox;
class QFormLayout;
class QLabel;
class QRadioButton;

/** Asks on which side of the rail the belt goes and how far the motor stands from it, and whether it gets a pulley. */
class SnapPanel : public AssemblyToolPanel {
    Q_OBJECT
public:
    explicit SnapPanel(Project &project, QWidget *parent = nullptr);

    /** Starts anew: at the back, with a pulley, at the offsets that the core takes. */
    void begin();
    void enter() override;

    /** What snap_motor takes of it, but for the pulley: `side`, and the offsets that somebody set. */
    QJsonObject arguments() const;
    bool wantsPulley() const;
    /** Whether the belt goes along the back of the rail. */
    bool isBack() const;
    /** Takes offsets that were dragged in the view. */
    void setOffsets(double out, double beside);
    /** Shows the answer of snap_plan. */
    void show(const QJsonObject &plan);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void ask(const QString &name, const QJsonValue &value);

    QFormLayout *m_form, *m_foot = nullptr;
    QRadioButton *m_front, *m_back;
    LengthField *m_out, *m_beside;
    QCheckBox *m_pulley;
    QLabel *m_problem, *m_warning;
    QJsonObject m_asked; ///< The offsets that somebody set.
};
