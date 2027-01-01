/**
 * @file
 * The field for a length.
 */
#pragma once

#include "project.h"

#include <QLineEdit>

/** A length in the units of the project with its unit, as calipers show it when `Project::show` would round it: "5 1/2 in", "0.177 in". */
QString exactLength(const Project &project, double length);

/** Turns a field amber while its text cannot be taken, and gives it the colours of the window again. */
void markField(QLineEdit &field, bool isWrong);

/**
 * Shows a length in the units of the project, and in the other system when the pointer rests on it. Takes a length in any
 * unit. A text that is no length stays in the field, which turns amber and says why, and the length stays as it was.
 */
class LengthField : public QLineEdit {
    Q_OBJECT
public:
    /** A field for a project, which must live longer. */
    explicit LengthField(Project &project, QWidget *parent = nullptr);

    /** The length in millimetres. */
    double length() const { return m_length; }
    /** Shows another length. Does not emit lengthChanged(). */
    void setLength(double length);
    /** Shows no length, for one that nobody knows; length() is 0 then. */
    void showNone();
    /** Says what the length is for, in the tooltip above the length in the other system. */
    void explain(const QString &text);
    /** Shows a length that is between the fractions of the project with decimals, such as 0.701 and not 11/16; with one or two more for a
     *  very small one, such as copper that is 0.0014 thick. */
    void showExactly(int moreDecimals = 0);
    /** Why the text in the field is no length; empty when it is one. */
    const QString &problem() const { return m_problem; }
    /** Takes what was typed, as leaving the field does; for a button that is pressed while the field has the keys. */
    void read();

signals:
    /** Somebody typed another length. */
    void lengthChanged(double length);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void showLength();
    void showProblem(const QString &problem);

    Project &m_project;
    double m_length = 0;
    bool m_isExact = false;
    int m_moreDecimals = 0;
    QString m_shown, m_problem, m_explanation;
};
