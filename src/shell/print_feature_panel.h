/**
 * @file
 * The fields of the Print features tool in the properties panel: Snap fit, Living hinge, Spring and Diffuser (SCR-MODEL-15).
 */
#pragma once

#include "operation_panel_parts.h"
#include "panel_status.h"
#include "project.h"
#include "tool_panel.h"
#include "wrapped_label.h"

#include <QJsonObject>
#include <QString>
#include <QWidget>

#include <array>
#include <functional>

class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class ValueField;

/**
 * The panel of SCR-MODEL-15, with what to make first: a snap fit, a living hinge, a spring or a diffuser. The first three have the two
 * bodies they join, in the order they are clicked (E1 to E3): the body with the hooks and the one with the catches, the two halves of
 * a hinge, the moving body and the fixed one. A snap fit has the number, the width, the arm's thickness and the overlap of its hooks
 * (E1); a hinge the thickness of its strip and the gap that it spans, measured (E2); a spring its type, turns, travel, the way it
 * moves and whether it is shown released or compressed (E3). Snap fit and spring have a clearance from the printer with Test fit
 * beside it (E6), and one line under the suggested value says where it comes from (E5). A diffuser has the edge of the opening it
 * fills, its thickness, its inset and its material instead (E4). Then a red line for what keeps the step from being added, and OK
 * and Cancel. It changes nothing in the project; whoever has it sends add_snap_fit, add_living_hinge, add_spring or add_diffuser with
 * arguments().
 */
class PrintFeaturePanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    PrintFeaturePanel(Project &project, QWidget *parent);

    /** What the panel makes: "snap_fit", "living_hinge", "spring" or "diffuser". */
    QString kind() const;
    void setKind(const QString &kind);
    /**
     * Starts again with what a new step has: 2 hooks of 8 mm, a strip of 0.5 mm, a spring of 4 turns and 10 mm of travel, a diffuser
     * 1.2 mm thick with an inset of 0.2 mm in Translucent white.
     */
    void reset();
    /** Shows the settings of a step that is opened again (R-HIST-013), with the formulas of its sizes. */
    void load(const Project &project, const QString &type, const QJsonObject &settings, const QJsonObject &formulas);
    /**
     * The sizes that the printer suggests, the view print_feature_sizes: the clearance of a snap fit and of a spring, and the thinnest
     * strip of a hinge. A field that shows the former suggestion takes the new one; a size that was typed stays.
     */
    void suggest(const QJsonObject &sizes);
    /** Shows the names of the two bodies picked, in the rows of every kind; an empty name shows what to click. */
    void setBodies(const QString &first, const QString &second);
    /** Shows the edge picked round the opening of a diffuser (E4); empty shows what to click. */
    void setEdge(const QString &edge);
    /** Shows the gap between the two halves of a hinge (E2); empty while there is none to measure. */
    void setGap(const QString &gap);

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of the command of kind() without the part and the bodies. */
    QJsonObject arguments() const;
    /** The type of the command: add_ and kind(). */
    QString commandType() const;
    /** The names of the two bodies in the command of kind(), in the order they are clicked. */
    std::array<QString, 2> bodyKeys() const;
    /** Puts the focus on the first size of the kind. */
    void enter();
    /** Gives the rows their names of SCR-MODEL-15 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    ValueField &clearanceField() const { return *m_clearance; }
    ValueField &travelField() const { return *m_travel; }
    ValueField &stripField() const { return *m_stripThickness; }
    ValueField &diffuserThicknessField() const { return *m_diffuserThickness; }
    ValueField &insetField() const { return *m_inset; }
    /** The gap of a hinge as shown (E2). */
    QString gap() const;
    /** The line under a suggested value (E5); hidden while the field has another. */
    const QLabel &why() const { return *m_why; }

signals:
    /** Test fit was clicked (E6): the pieces of SCR-MODEL-09 for the first body. */
    void testFitWanted();
    /** The cross beside a body was clicked: 0 for the first, 1 for the second. */
    void bodyCleared(int which);
    /** The cross beside the edge of a diffuser was clicked. */
    void edgeCleared();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showRows();
    void changed();
    void showWhy();
    QWidget *kindBox(QFormLayout *&form, const QString &first, const QString &second, int index);
    void diffuserBox(QFormLayout *&form, const std::function<void(QComboBox *, const QString &)> &combo);

    Project &m_project;
    bool m_filling = false;
    QJsonObject m_sizes;
    ValueField *m_width, *m_hookThickness, *m_overlap, *m_stripThickness, *m_travel, *m_clearance, *m_diffuserThickness, *m_inset;
    QString m_suggestedClearance, m_suggestedStrip;
    QComboBox *m_kind, *m_type, *m_direction, *m_shown, *m_material;
    QSpinBox *m_number, *m_turns;
    QLabel *m_gap;
    WrappedLabel *m_why; ///< E5: its lines are its height, also in a form within a scroll area
    QLabel *m_problem;
    QPushButton *m_testFit = nullptr, *m_ok = nullptr;
    std::array<QWidget *, 4> m_boxes{};
    QLineEdit *m_edge = nullptr; ///< E4: the edge round the opening
    std::array<std::array<QLineEdit *, 2>, 3> m_picks{};
    QWidget *m_clearanceRow = nullptr;
    QWidget *m_whyRow = nullptr; ///< E5, in a row of its own
    QWidget *m_lastingRow = nullptr; ///< E2: which materials last in a hinge
    QFormLayout *m_form = nullptr;
    operation_panel::NamedParts m_parts;
};
