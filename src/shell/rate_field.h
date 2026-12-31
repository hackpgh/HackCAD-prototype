/**
 * @file
 * The field for a feed or a spindle speed.
 */
#pragma once

#include <QLineEdit>
#include <QString>

#include <optional>

class Project;

/**
 * Shows a feed in mm/min or in/min, as the units of the project are, or a spindle speed in rpm. A text that is no such number, or one that
 * the machine cannot do, stays in the field, which turns amber and says why, and the number stays as it was (R-CAM-007 C9, C10).
 */
class RateField : public QLineEdit {
    Q_OBJECT
public:
    enum class Kind { feed, speed };
    /** A field for a project, which must live longer. */
    RateField(Kind kind, const Project &project, QWidget *parent = nullptr);

    /** Shows a number, feeds in mm/min, as the core writes it; nothing empties the field. Does not emit typed(). */
    void setRate(std::optional<double> rate, const QString &shown = {});
    std::optional<double> rate() const { return m_rate; }
    /** What the machine can do; nothing for no limit. */
    void setLimits(std::optional<double> lowest, std::optional<double> highest);
    /** Why the text cannot be taken; empty when it can. */
    const QString &problem() const { return m_problem; }
    /** Says what the number is about, on hover and to a screen reader, while nothing is wrong with it. */
    void explain(const QString &text);
    /** Takes what was typed, as leaving the field does. */
    void read();

signals:
    /** Somebody typed another number, or emptied the field, so that the number is worked out again. */
    void typed(std::optional<double> rate);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    std::optional<double> numberIn(QString text) const;
    QString textOf(double rate) const;
    void showProblem(const QString &problem);

    const Kind m_kind;
    const Project &m_project;
    std::optional<double> m_rate, m_lowest, m_highest;
    QString m_shown, m_problem, m_explained;
};
