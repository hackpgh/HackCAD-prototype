/**
 * @file
 * The panel "Position": rules that hold whole parts in their places (SCR-ASM-04).
 */
#pragma once

#include "assembly_tool.h"
#include "placement_list.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

class PositionRows;
class QButtonGroup;
class QFormLayout;
class QLabel;
class QPushButton;
class QToolButton;
class QVBoxLayout;
class ValueField;
class WrappedLabel;

/** What the panel shows. It holds nothing itself; PositionMode does. */
struct PositionShown {
    QString part;        ///< The name of the part that is positioned; empty while none is picked.
    QStringList picks;   ///< What is picked, in words; the first is what is positioned.
    QStringList fitting; ///< The kinds of rules that fit it.
    QString kind;        ///< Of the rule that is made or changed now; empty for none.
    bool isEdit = false; ///< It is there already.
    QString along;       ///< Its direction: `x`, `y` or `straight`; empty when it has no choice of one.
    QList<const PlacementList::Placing *> rules; ///< Those about the part, or all of the sub-assembly without one.
    QString state;       ///< How firmly the part is placed, in words.
    bool isPlaced = false;
};

/** Rows of buttons for the kinds of rules, the value of one, the rules there are and how firmly the part is placed. */
class PositionPanel : public AssemblyToolPanel {
    Q_OBJECT
public:
    PositionPanel(Project &project, QWidget *parent);

    /** The kinds of rules in the order of the buttons, as the core calls them. */
    static const QStringList &kinds();
    /** What people call a kind, such as "Centre on". */
    static QString nameOf(const QString &kind);
    /** What has to be picked for a kind, in words. */
    static QString needOf(const QString &kind);
    static bool hasValue(const QString &kind);

    void enter() override;
    /** Shows all of it. */
    void show(const PositionShown &shown);
    /** Shows a value, and marks it for typing over when it is `begun`. */
    void setFormula(const QString &formula, bool begun);
    /** The value as it is used now, with what is being typed. */
    QString liveFormula() const;
    /** Uses what was typed; false when that has no value. */
    bool readValue();
    /** The names of its rows of rules, in words. */
    PositionRows &rows() const { return *m_rows; }

signals:
    /** A kind of rule was chosen. */
    void kindWanted(const QString &kind);
    /** The cross of a pick was clicked, by its number. */
    void pickDropped(int pick);
    /** Another direction was chosen. */
    void alongWanted(const QString &along);
    /** Back from the rule that is made or changed, which stays as it was. */
    void backWanted();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *makeKinds();
    QWidget *makeWays();
    void showPicks(const QStringList &picks);
    void showKinds();
    ValueField *field() const;

    PositionShown m_now;
    QLabel *m_title, *m_nothing, *m_problem, *m_warning;
    QWidget *m_picks, *m_kinds, *m_waysRow, *m_value, *m_list;
    QVBoxLayout *m_pickRows;
    QHash<QString, QPushButton *> m_buttons, m_ways;
    QButtonGroup *m_wayGroup;
    QPushButton *m_all, *m_ok, *m_cancel;
    WrappedLabel *m_needs, *m_state;
    ValueField *m_length, *m_angle;
    PositionRows *m_rows;
    QLabel *m_rules;
    QFormLayout *m_form, *m_values, *m_foot;
    bool m_showsAll = false;
};
