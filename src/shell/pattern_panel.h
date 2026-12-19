/**
 * @file
 * The fields of Pattern, Mirror, Combine and of making a mirrored motor mount an idler end, in the properties panel
 * (SCR-MODEL-11).
 */
#pragma once

#include "project.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QString>
#include <QWidget>

#include <utility>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QGroupBox;
class QLabel;
class QPushButton;
class ValueField;

/**
 * The panel of SCR-MODEL-11, for one of its tools at a time: what is repeated or mirrored (E1); the kind of pattern (E2), its two
 * directions (E3) with spacing or Fit evenly (E6), its axis, count and angle around a circle (E4), Merge (E7) and the total (A1);
 * the mirror plane (E8) and Keep linked (E9); the bodies of Combine and how (E10); the slot length of an idler end (E11); and OK
 * and Cancel. It changes nothing in the project; whoever has it sends the command with arguments().
 */
class PatternPanel : public ToolPanel {
    Q_OBJECT
public:
    /** Which tool it is for. */
    enum class Tool { Pattern, Mirror, Combine, Idler };

    PatternPanel(Project &project, QWidget *parent);

    /** Starts again with what a new step of the tool has: a linear pattern of 3 by 20 mm, the right plane, Join, a slot of 10 mm. */
    void reset(Tool tool);
    Tool tool() const { return m_tool; }
    /**
     * Shows the settings of a step of the tool that is opened again (R-HIST-013), with the formulas that the numbers came from; false
     * when the panel cannot show them all: an idler end, a pattern of steps or a mirror that no longer follows its original.
     */
    bool load(const Project &project, const QJsonObject &settings, const QJsonObject &formulas);

    /** Says what is repeated or mirrored, as "Cell (body)"; empty while nothing is picked (E1). Of Combine, body A. */
    void showItems(const QString &words);
    /** Says the other bodies of Combine, as "Lid, Clip"; empty while there are none (E10). */
    void showOthers(const QString &words);
    /** Says which flat face the mirror plane is, as "Face of Plate"; empty while none is clicked (E8). */
    void showFace(const QString &words);

    /** The kind of pattern: `linear`, `circular` or `path`. */
    QString kind() const;
    /** Makes the pattern of a kind, as the list does. */
    void setKind(const QString &kind);
    /** The mirror plane: `top`, `front`, `right`, `mid-x`, `mid-y`, `mid-z` or `face`. */
    QString plane() const;
    /** Whether a mirror keeps following its original (E9). */
    bool keepLinked() const;

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of the command, without the part and what is picked. */
    QJsonObject arguments() const;
    /** The number of copies with the original as they are typed, "3 by 2, 6 copies" (A1); empty when a count is a formula. */
    QString total() const;

    /** Shows why the step cannot be added; an empty text takes it away. */
    void refuse(const QString &reason);
    /** The reason it shows; empty when none. */
    QString problem() const;
    /** Shows in amber what is worth a look (S3, S4); an empty text takes it away. */
    void warn(const QString &words);
    QString warning() const;
    /** Whether OK adds the step: not while the ghost is red. */
    void setAcceptable(bool acceptable);
    bool isAcceptable() const;
    /** Puts the focus on the first field. */
    void enter();
    /** Gives the parts their names of SCR-MODEL-11 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    // The fields, for the tests.
    ValueField &count(int direction) const;
    ValueField &spacing(int direction) const;
    QComboBox &kinds() const { return *m_kind; }
    QCheckBox &secondDirection() const { return *m_second; }
    QCheckBox &fit(int direction) const;
    QCheckBox &merge() const { return *m_merge; }
    QCheckBox &linked() const { return *m_linked; }
    QComboBox &planes() const { return *m_plane; }
    QComboBox &operation() const { return *m_operation; }
    QCheckBox &keep() const { return *m_keep; }
    ValueField &slotLength() const { return *m_slot; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** The fields of one direction of a linear pattern. */
    struct Direction {
        QComboBox *way;
        ValueField *count, *spacing;
        QCheckBox *fit;
        QLabel *spacingName;
        QWidget *spacingRow;
    };
    QWidget *directionBox(Direction &direction, int number);
    void showTool();
    void showTotal();
    QFormLayout &form() const;

    Tool m_tool = Tool::Pattern;
    QLabel *m_items, *m_others, *m_face, *m_total, *m_problem, *m_warning;
    QComboBox *m_kind, *m_axis, *m_plane, *m_operation;
    Direction m_directions[2];
    QCheckBox *m_second, *m_merge, *m_linked, *m_keep;
    QGroupBox *m_secondBox;
    ValueField *m_circleCount, *m_slot;
    QDoubleSpinBox *m_angle, *m_offset;
    QWidget *m_itemsRow, *m_kindRow, *m_linear, *m_circular, *m_mergeRow, *m_planeRow, *m_linkedRow, *m_combine, *m_slotRow, *m_fields;
    QPushButton *m_ok;
    bool m_filling = false;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
};
