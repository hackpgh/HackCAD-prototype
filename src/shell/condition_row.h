/**
 * @file
 * The Condition row of the panels of the features, SCR-PARAM-04 (R-PRM-013): "Only when" with Always and each yes/no parameter.
 */
#pragma once

#include <QComboBox>
#include <QString>
#include <QWidget>

#include <functional>
#include <optional>
#include <utility>

class Project;
class QLabel;

/** A condition as a feature has it: built only while the yes/no parameter has this value. */
struct ConditionChoice {
    QString parameter; ///< The ID of the parameter.
    bool value = true;
    bool operator==(const ConditionChoice &) const = default;
};

/** The list of the row, which is filled again with the parameters of the moment each time it opens. */
class ConditionList : public QComboBox {
public:
    explicit ConditionList(std::function<void()> fill) : m_fill(std::move(fill)) {}
    void showPopup() override;

private:
    std::function<void()> m_fill;
};

/**
 * The last row of a feature's panel (E1): Always, then "magnets = yes" and "magnets = no" for each yes/no parameter of the project and
 * of the part, then New yes/no parameter (E2), which asks for a name with DLG-PARAM-01 and makes one with Yes. Above it "Off at the
 * moment" while the chosen parameter does not have the chosen value (S2).
 */
class ConditionRow : public QWidget {
    Q_OBJECT
public:
    explicit ConditionRow(Project &project, QWidget *parent = nullptr);

    /** Shows this condition, or Always; the yes/no parameters are those of the project and of this part. */
    void showCondition(const std::optional<ConditionChoice> &condition, const QString &part);
    /** The part of the step, whose yes/no parameters count too; the list shows them the next time it opens. */
    void setPart(const QString &part) { m_part = part; }
    /** The condition that is chosen; none for Always. */
    const std::optional<ConditionChoice> &chosen() const { return m_chosen; }
    /** Whether the feature would be built with the chosen condition, with the values of the moment. */
    bool isMet() const;
    QComboBox &list() const { return *m_list; }

signals:
    /** Somebody chose another condition. */
    void changed();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void fill();
    void picked(int index);
    void showOff();

    Project &m_project;
    ConditionList *m_list;
    QLabel *m_off;
    QWidget *m_row;
    QString m_part;
    std::optional<ConditionChoice> m_chosen;
};
