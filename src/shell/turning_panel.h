/**
 * @file
 * The section Turning profile of the right panel: how much of the blank stays square, what is wrong, and Revolve leg (R-WOOD-013).
 */
#pragma once

#include <QWidget>

class Project;
class QLabel;
class QPushButton;
class SketchTurning;
class ValueField;

/**
 * SCR-WOOD-06, in the Properties panel while a turning profile is open: Keep square above (E4), under it what has to be repaired
 * (S1 to S3), and Revolve leg (E5), which is off until nothing has to be. For a part that is turned already the field changes it at
 * once, and the button only goes back to the model.
 */
class TurningPanel : public QWidget {
    Q_OBJECT
public:
    /** Shows what this follows; both must live longer. */
    TurningPanel(Project &project, SketchTurning &turning, QWidget *parent = nullptr);

signals:
    /** The blank is turned to the profile: the sketch can be finished. */
    void done();

private:
    void show();
    void change(const QString &formula);
    void revolve();

    SketchTurning &m_turning;
    ValueField *m_square;
    QLabel *m_problem;
    QPushButton *m_revolve;
};
