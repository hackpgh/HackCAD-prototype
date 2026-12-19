/**
 * @file
 * The fields of Revolve, Sweep and Loft in the properties panel.
 */
#pragma once

#include "project.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <utility>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QRadioButton;
class QToolButton;
class ValueField;

/**
 * The panel of SCR-MODEL-13, for one of its three tools: the profile (E1), as a list in the order of the loft for Loft; the axis
 * (E2) and the angle (E3) of a revolve; the path (E4), how the profile goes along it (E5) and a round profile (E7) of a sweep; the
 * operation (E9); and OK and Cancel. It changes nothing in the project; whoever has it sends the command with arguments().
 */
class ShapePanel : public ToolPanel {
    Q_OBJECT
public:
    /** Which tool it is for. */
    enum class Kind { Revolve, Sweep, Loft };

    ShapePanel(Kind kind, Project &project, QWidget *parent);

    /** Starts again with what a new step has: 360°, following the path, a round profile of 10 mm, a new body, nothing picked. */
    void reset();
    /** Shows the settings of a step that is opened again (R-HIST-013), with the formula of its diameter; the picks are the mode's. */
    void load(const Project &project, const QJsonObject &settings, const QJsonObject &formulas);
    /** Says what the profile is: "1 region", or for a sweep "Circle" when none is picked. */
    void showProfile(int regions);
    /** Says which line is the axis, as "Line 3"; empty while there is none. */
    void showAxis(const QString &line);
    /** Says what the path is, "2 curves"; 0 while there is none. */
    void showPath(int curves);

    /** Adds a profile of a loft at the end of the list, with its words; `key` tells it from the others. */
    void addProfile(const QString &key, const QString &words);
    /** Takes a profile of a loft out of the list; false when it is not in it. */
    bool removeProfile(const QString &key);
    /** The profiles of a loft, in their order. */
    QStringList profiles() const;
    /** Moves the chosen profile of a loft up or down the list (A1); Alt+Up and Alt+Down in the list do it too. */
    void moveProfile(int by);
    QListWidget &list() const { return *m_list; }
    QDoubleSpinBox &angle() const { return *m_angle; }

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of the command, without what is picked. */
    QJsonObject arguments(bool roundProfile) const;
    /** Shows why the step cannot be added (S2, S3); an empty text takes it away. */
    void refuse(const QString &reason);
    /** The reason it shows; empty when none. */
    QString problem() const;
    /** Puts the focus on the first field that wants something typed. */
    void enter();
    Kind kind() const { return m_kind; }
    /**
     * Gives the rows their names of SCR-MODEL-13 while its tool is on, and takes them away when it ends: the three tools have a
     * panel each, and a clause names one control.
     */
    void nameParts(bool named);

signals:
    /** The cross of the path was clicked. */
    void clearPathWanted();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    Kind m_kind;
    QLabel *m_profile, *m_axis, *m_path, *m_problem;
    QListWidget *m_list;
    QDoubleSpinBox *m_angle;
    QRadioButton *m_follow, *m_upright;
    ValueField *m_diameter;
    QWidget *m_diameterRow;
    QComboBox *m_operation;
    QWidget *m_fields;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
};
