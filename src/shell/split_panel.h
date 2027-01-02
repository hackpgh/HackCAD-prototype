/**
 * @file
 * The fields of the Split tool in the properties panel: Split, Two-part enclosure and Lip (SCR-MODEL-10).
 */
#pragma once

#include "project.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QString>
#include <QWidget>

#include <utility>

class QLineEdit;
class ValueField;

/**
 * The panel of SCR-MODEL-10, with what to make first: a split, a two-part enclosure or a lip. Split: the plane or a picked flat face
 * and the offset from it (E2), what joins the halves, None, Alignment pins, Dovetails or Screw bosses (E3), how many and the screw
 * size (E4), and the clearance, from the printer unless one is typed (E5). Two-part enclosure: the wall (E6), the height of the split
 * (E7), which half carries the lip and the clearance (E8). Lip: the split whose halves get the lip and the groove, the wall and the
 * half with the lip (E9); or, for two bodies already apart, the body with the lip and the one with the groove, clicked, whose wall is
 * measured (R-FEAT-034). Then a red line for what keeps the step from being added, and OK and Cancel. It changes nothing in the
 * project; whoever has it sends add_split, add_enclosure or add_lip with arguments().
 */
class SplitPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    SplitPanel(Project &project, QWidget *parent);

    /** What the panel makes: "split", "enclosure" or "lip". */
    QString kind() const;
    void setKind(const QString &kind);
    /** Starts again with what a new step has: a split on the right plane through the middle, 3 pins, M2 screws, a wall of 2 mm. */
    void reset();
    /** Shows the settings of a split or a lip that is opened again (R-HIST-013), with the formulas of its sizes. */
    void load(const Project &project, const QString &type, const QJsonObject &settings, const QJsonObject &formulas);
    /**
     * The splits of the part that a lip can go on, as `{id, name}`, and last "Two bodies you click" (R-FEAT-034); the first is chosen
     * when none was.
     */
    void setSplits(const QList<Project::Feature> &splits);

    /**
     * Puts the cut through the middle of the body (E2), and the height of an enclosure's split half way up (E7), where the fields
     * still show the middle put last; a size that was typed stays.
     */
    void setMiddle(const QString &offset, const QString &height);

    /** Whether the lip goes between two bodies that are clicked rather than on a split (R-FEAT-034). */
    bool betweenBodies() const;
    /** Shows the body with the lip and the one with the groove; an empty name shows what to click. */
    void setLipBodies(const QString &lip, const QString &groove);

    /** The plane of E2: "top", "front" or "right", or "face" for a picked flat face. */
    QString plane() const;
    /** Whether the next click on a face gives the face to split along. */
    bool picksFace() const;
    /** Takes the flat face to split along, `{feature, path}`. */
    void setFace(const QJsonObject &face);

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of the command of kind() without the part and the body. */
    QJsonObject arguments() const;
    /** The type of the command of kind(): add_split, add_enclosure or add_lip. */
    QString commandType() const;
    /** Puts the focus on the first field of the kind. */
    void enter();
    /** Gives the rows their names of SCR-MODEL-10 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    ValueField &offsetField() const { return *m_offset; }
    ValueField &wallField() const { return *m_wall; }
    ValueField &heightField() const { return *m_height; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showRows();
    void changed();

    Project &m_project;
    bool m_filling = false;
    QJsonObject m_face;
    std::pair<QString, QString> m_middle; ///< The offset and the height setMiddle() put last.
    ValueField *m_offset, *m_wall, *m_height;
    QComboBox *m_kind, *m_plane, *m_join, *m_screw, *m_lipOn, *m_split;
    QSpinBox *m_count;
    QDoubleSpinBox *m_clearance;
    QLabel *m_problem;
    QLineEdit *m_lipBodies; ///< E9 between two bodies
    QWidget *m_planeRow = nullptr, *m_offsetRow = nullptr, *m_whyRow = nullptr, *m_joinRow = nullptr, *m_countRow = nullptr, *m_screwRow = nullptr,
            *m_wallRow = nullptr, *m_heightRow = nullptr, *m_splitRow = nullptr, *m_lipOnRow = nullptr,
            *m_lipBodiesRow = nullptr;
    QFormLayout *m_form = nullptr;
    QPushButton *m_ok = nullptr;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
};
