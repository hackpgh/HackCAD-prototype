/**
 * @file
 * The fields of the Shell and Draft tools in the properties panel (SCR-MODEL-07).
 */
#pragma once

#include "project.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QString>
#include <QWidget>

#include <cstdint>
#include <utility>

class QAbstractButton;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QSpinBox;
class QToolButton;
class SectionView;
class ValueField;

namespace render {
class Body;
}

/** A face that is picked: its name as the commands take it, and its number in the mesh of the shown body, 0 when it is not shown. */
struct PickedFace {
    QJsonObject name;
    std::uint32_t number = 0;
};

/**
 * The panel of SCR-MODEL-07. Shell: the wall, which takes =name (E1), the faces to leave open (E2), the side (E3), one layer or two
 * with gap, liner and ribs (E4), and the section through the middle of the body with the sizes, also as text under it (E5, A1).
 * Draft: the faces that lean (E6), the angle, 2° at first (E7), and the pull direction, a plane or a picked face, with a button that
 * turns it round as the arrow in the view does (E8). Then a red line for what keeps the step from being added, an amber one for what is
 * worth a look, and OK and Cancel. It changes nothing in the project; whoever has it sends add_shell or add_draft with arguments().
 */
class ShellPanel : public ToolPanel {
    Q_OBJECT
public:
    ShellPanel(Project &project, QWidget *parent);

    /** Starts again with what a new step has: a wall of 2 mm inside, one layer, no face; a draft of 2° pulled up. */
    void reset();
    /** Shows the fields of Draft, or those of Shell; the picked faces stay with each. */
    void setDraft(bool draft);
    bool isDraft() const { return m_draft; }
    /** Shows the settings of a step that is opened again (R-HIST-013), with the formulas of its sizes. */
    void load(const Project &project, bool draft, const QJsonObject &settings, const QJsonObject &formulas);

    /** The faces of the tool that is shown: to leave open (E2) or to lean (E6). */
    const QList<PickedFace> &faces() const { return m_draft ? m_leaning : m_open; }
    /** Picks a face, or takes it out when it is picked. */
    void toggleFace(const PickedFace &face);
    /** Takes all faces of the tool that is shown away. */
    void clearFaces();

    /** The pull direction (E8): "top", "front" or "right" for a plane, "face" for a picked face. */
    QString pull() const;
    /** Whether the next click on a face gives the pull direction. */
    bool picksPull() const;
    /** Takes a face for the pull direction. */
    void setPullFace(const PickedFace &face);
    const PickedFace &pullFace() const { return m_pullFace; }
    /** Whether the arrow is turned round (R-FEAT-015 C3). */
    bool isFlipped() const { return m_flipped; }
    /** Turns the arrow round. */
    void flip();

    /** The section of E5. */
    SectionView &section() const { return *m_section; }
    /** Shows the section of the shell: the body before it without the faces to open, and the faces it makes (the ghost); the layers named as the panel sets them. */
    void cut(const render::Body *before, const render::Body *made);
    /** The sizes as text under the section (A1), as "Wall 2 mm · Gap 1.5 mm · Liner 1.2 mm · 4 ribs". */
    QString sizesText() const;

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of add_shell or add_draft without the part and the body. */
    QJsonObject arguments() const;
    /** Shows why the step cannot be added; an empty text takes it away. */
    void refuse(const QString &reason);
    QString problem() const;
    /** Shows in amber what is worth a look though the step can be added; empty takes it away. */
    void warn(const QString &words);
    QString warning() const;
    /** Turns OK on or off: off while the ghost is red. */
    void setAcceptable(bool acceptable);
    bool isAcceptable() const;
    /** Puts the focus on the wall, or on the angle. */
    void enter();
    /** Gives the rows their names of SCR-MODEL-07 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    ValueField &wallField() const { return *m_wall; }
    ValueField &gapField() const { return *m_gap; }
    ValueField &linerField() const { return *m_liner; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showLayers();
    void showFaces();
    void showPull();
    void showSizes();
    void changed();

    Project &m_project;
    bool m_draft = false, m_flipped = false, m_filling = false;
    QList<PickedFace> m_open, m_leaning;
    PickedFace m_pullFace;
    ValueField *m_wall, *m_gap, *m_liner;
    QComboBox *m_side, *m_layers, *m_pull;
    QSpinBox *m_ribs;
    QDoubleSpinBox *m_angle;
    QToolButton *m_flip;
    QLabel *m_openCount, *m_leanCount, *m_sizes, *m_problem, *m_warning;
    SectionView *m_section;
    QWidget *m_shellFields, *m_draftFields, *m_gapRow, *m_linerRow, *m_ribsRow;
    QFormLayout *m_shellForm = nullptr, *m_draftForm = nullptr, *m_endForm = nullptr;
    QPushButton *m_ok = nullptr;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
};
