/**
 * @file
 * The field for the zero of a job (DLG-CAM-01 E4, R-CAM-003).
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QWidget>

class QButtonGroup;
class QRadioButton;
class QToolButton;

/**
 * The top or the bottom of the blank, nine places on it as it lies in front of the member, and a button to point at any other place.
 * It speaks the argument `zero` of a job.
 */
class ZeroField : public QWidget {
    Q_OBJECT
public:
    explicit ZeroField(QWidget *parent = nullptr);

    /** The zero as a command takes it. */
    const QJsonObject &zero() const { return m_zero; }
    /** Shows another zero; empty stands for the top of the front left corner. Does not emit changed(). */
    void setZero(const QJsonObject &zero);
    /** Whether a place is to be pointed at in the view. */
    bool isPicking() const;
    void setPicking(bool picking);

signals:
    /** Somebody chose another zero. */
    void changed();
    /** isPicking() is different. */
    void pickingChanged();

private:
    void read();

    QJsonObject m_zero;
    QButtonGroup *m_heights, *m_places;
    QToolButton *m_pick;
};
