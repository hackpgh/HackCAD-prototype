/**
 * @file
 * The field for a value: a number or a formula.
 */
#pragma once

#include "parameters.h"
#include "project.h"

#include <QWidget>

class NameList;
class QLabel;
class QLineEdit;
class QMenu;
class UsesPopup;

/**
 * The one control for values, SCR-PARAM-02. It takes a number, a number with a unit or a formula, offers the parameters whose names
 * match the one being typed, and shows the result while somebody types. A text that has no value stays in the field, which gets a
 * red border and says why; the former formula stays in use until then. After Enter on a name that nobody has made yet it asks for
 * its value (DLG-PARAM-01). At rest a value from a parameter reads "wall = 2 mm", and its popup and its menu lead to its other uses.
 *
 * Put it into a layout with the label beside it, and make line() the label's buddy. It grows by a line while it shows a result or a
 * problem. Say with setOwner() whose value it is and with setLabel() what people call it. On formulaChanged() send one command with
 * the formula and with create(), and give the reason to refuse() when the project does not take it.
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
    /** What is typed, while it has a value and names nothing new, for a ghost that follows the keys (R-FEAT-009 C1); else formula(). */
    QString liveFormula() const;

    /**
     * Says what the value belongs to, a parameter or a feature, which then does not count as another use of a name. The
     * field shows the formula of a parameter by itself, also after it changed or the units did.
     * @param field the field of the feature, such as `distance`; then its other fields count as other uses
     */
    void setOwner(const QString &id, const QString &field = {});
    /** Says what people call the value, such as "corner radius": for screen readers, and for a parameter that is made of it. */
    void setLabel(const QString &label);
    /** Whether it asks for the values of new names and makes parameters; a field in the question itself does not. */
    void setAsking(bool asks) { m_asks = asks; }
    /** Whether the member may take the value away, which emits formulaChanged() with an empty text; it needs one otherwise. */
    void setMayBeEmpty(bool may) { m_mayBeEmpty = may; }
    /** Shows a value that HackCAD recommends, with its one-line reason under it, until somebody uses another (UXR-SHELL-006 C2). */
    void recommend(const QString &formula, const QString &reason);
    /** Shows a size that only measures, grey and in brackets, which nobody can change here. */
    void showMeasured(const QString &size);

    /** The parameters that have to be made for the formula, with it, as one undo step: createArgument() of these. */
    const QList<NewParameter> &create() const { return m_create; }
    /**
     * Uses what was typed; false when it has no value.
     * @param asks whether it asks for the values of new names, as Enter does; leaving the field does not
     */
    bool enter(bool asks = true);
    /** Whether somebody typed a text that is not in use. */
    bool isEdited() const { return m_edited; }

    /** Why the text in the field is not in use; empty when it is. */
    const QString &problem() const { return m_problem; }
    /** Shows why the project did not take the formula of the last formulaChanged(), and uses the one before it again. */
    void refuse(const QString &reason);
    /** Gives the field the red border for a value that is one but does not work with the others, which the panel explains. */
    void showUnfit(bool unfit);

    /** Where the text is typed. */
    QLineEdit *line() const;

signals:
    /** Somebody typed another formula, and it has a value of the right kind. */
    void formulaChanged(const QString &formula);
    /** Enter was pressed, and what is in the line is in use now. */
    void entered();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    class Line;
    bool pressed(int key);
    void startEditing();
    void stopEditing();
    void typed();
    bool accept(bool entered);
    bool ask(const QString &text, const FormulaResult &result);
    bool clear();
    bool use(const QString &text, const QList<NewParameter> &create);
    void restore();
    void follow();
    void showRest();
    void showResult(const FormulaResult &result);
    void showProblem(const FormulaResult &result, bool say);
    void showHover();
    void showMenu(const QPoint &at);
    void makeParameter();
    QString onlyName() const;
    FormulaResult read(const QString &text, const QList<NewParameter> &create = {}) const;

    Project &m_project;
    QString m_kind, m_owner, m_field, m_label, m_formula, m_former, m_problem;
    QList<NewParameter> m_create;
    bool m_editing = false, m_edited = false, m_asks = true, m_mayBeEmpty = false;
    bool m_fromRest = false, m_gotFocus = false; ///< Whether the last press found the value at rest.
    Line *m_line;
    QLabel *m_below;
    QLabel *m_reason; ///< Why the value is recommended.
    NameList *m_names = nullptr;
    UsesPopup *m_hover = nullptr;
};
