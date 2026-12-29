/**
 * @file
 * The choice of how smooth a machined face is (SCR-MACH-04.E1), for the tool in the model and for the finish symbol of a drawing.
 */
#pragma once

#include <QLatin1StringView>
#include <QString>
#include <QWidget>

class QButtonGroup;
class QDoubleSpinBox;

/** A finish as drawings write it, such as "Ra 3.2". */
QString finishText(double finish);

/** The four usual finishes with what they feel like, and a field for another one, all as Ra in micrometres. */
class FinishChoice : public QWidget {
    Q_OBJECT
public:
    /** The finish that a face gets when nobody chooses (R-MACH-006 C1). */
    static constexpr double USUAL = 3.2;

    /** @param prefix the beginning of the object names of its controls, as a window has several of them */
    explicit FinishChoice(QLatin1StringView prefix, QWidget *parent = nullptr);

    /** The chosen finish in micrometres. */
    double finish() const;
    /** Shows a finish; says nothing. */
    void setFinish(double finish);

signals:
    /** Somebody chose another finish, or typed one. */
    void changed();
    /** Enter was pressed in the field. */
    void entered();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    QButtonGroup *m_choices;
    QDoubleSpinBox *m_other;
};
