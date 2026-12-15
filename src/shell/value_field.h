/**
 * @file
 * The field for a value: a number or a formula.
 */
#pragma once

#include "parameters.h"
#include "project.h"

#include <QWidget>

class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;

/**
 * The one control for values, SCR-PARAM-02. It takes a number, a number with a unit or a formula, offers the parameters
 * whose names begin as the one being typed, and shows the result while somebody types. A text that has no value stays in
 * the field, which gets a red border and says why; the former formula stays in use until then.
 *
 * Put it into a layout with the label beside it, and make line() the label's buddy. It grows by a line while it shows a
 * result or a problem.
 */
class ValueField : public QWidget {
    Q_OBJECT
public:
    /**
     * @param project must live longer
     * @param kind what the field takes: `number`, `length`, `angle` or `yes_no`; any when empty
     */
    explicit ValueField(Project &project, const QString &kind = QStringLiteral("length"), QWidget *parent = nullptr);

    /**
     * Shows another formula. Does not emit formulaChanged().
     * Its plain numbers count in the units that the project has now.
     */
    void setFormula(const QString &formula);
    /** The formula in use. */
    const QString &formula() const { return m_formula; }

    /**
     * Says what the value belongs to, a parameter or a feature, which then does not count as another use of a name. The
     * field shows the formula of a parameter by itself, also after it changed or the units did.
     */
    void setOwner(const QString &id);

    /** Why the text in the field is not in use; empty when it is. */
    const QString &problem() const { return m_problem; }
    /** Shows why the project did not take the formula of the last formulaChanged(), and uses the one before it again. */
    void refuse(const QString &reason);

    /** Where the text is typed. */
    QLineEdit *line() const;

signals:
    /** Somebody typed another formula, and it has a value of the right kind. */
    void formulaChanged(const QString &formula);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    class Line;
    bool pressed(int key);
    void startEditing();
    void stopEditing();
    void typed();
    bool accept();
    void restore();
    void follow();
    void showRest();
    void showResult(const FormulaResult &result);
    void showProblem(const FormulaResult &result, bool say);
    void offer();
    void insert();
    void showHover();
    void place(QWidget &popup) const;
    void hidePopups();
    FormulaResult read(const QString &text) const;

    Project &m_project;
    QString m_kind, m_owner, m_formula, m_former, m_problem;
    bool m_editing = false, m_edited = false;
    Line *m_line;
    QLabel *m_below;
    QListWidget *m_names;
    QFrame *m_hover;
    QLabel *m_other, *m_uses;
};
