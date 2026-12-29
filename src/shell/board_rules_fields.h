/**
 * @file
 * The rules of a circuit board: the smallest width and gap, and the bit they come from (SCR-ELEC-02.E6, S2).
 */
#pragma once

#include <QJsonObject>
#include <QString>
#include <QWidget>

class LengthField;
class Project;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QPushButton;

/** Shows `rules` of the view `board` and asks for `set_board_rules`. */
class BoardRulesFields : public QWidget {
    Q_OBJECT
public:
    explicit BoardRulesFields(Project &project, QWidget *parent = nullptr);
    /** Shows the rules, also after a value was refused. */
    void showRules(const QJsonObject &rules);

signals:
    /** The arguments of `set_board_rules` without `layout`. */
    void rulesWanted(const QJsonObject &args);

private:
    void showKind();

    Project &m_project;
    LengthField *m_width, *m_clearance;
    QLabel *m_from;
    QPushButton *m_choose;
    QWidget *m_bit;
    QFormLayout *m_bitForm;
    QComboBox *m_kind;
    QDoubleSpinBox *m_angle;
    LengthField *m_tip, *m_diameter, *m_depth;
    QPushButton *m_none;
};
