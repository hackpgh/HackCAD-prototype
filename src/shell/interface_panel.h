/**
 * @file
 * The panel of the interface sketch of a joint (SCR-SKETCH-08): which part gains the shape, which one loses it, and how much room is left.
 */
#pragma once

#include "length_fields.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QString>

class GapSection;
class Project;
class QComboBox;
class QFormLayout;
class QLabel;
class QToolButton;

/**
 * Stands beside the open interface sketch: "Adds it" with the two parts of the joint (E2), "Cuts it" with the other one and the arrows that
 * swap them (E3), the fit with its number per side and a magnified section of the gap (E4), and one depth for both (E5). It changes
 * nothing in the project: whoever has it sends arguments().
 */
class InterfacePanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    /** The project must live longer. */
    InterfacePanel(Project &project, QWidget *parent);

    /** Starts for a joint, as the view `interface` has it: with the settings of its step, or with those of a new one. */
    void start(const QJsonObject &joint);
    /** Takes the names and the clearances of the two parts anew, and leaves what was chosen or typed. */
    void follow(const QJsonObject &joint);
    /** The settings for add_interface or edit_interface. */
    QJsonObject arguments() const;
    /** Uses what was typed; false, with the focus on the field, when a value is missing. */
    bool enter() const { return m_lengths.enter(); }
    /** The section of the gap. */
    const GapSection &section() const { return *m_section; }

private:
    void swap();
    void choose();
    void showSides();
    void showGap();
    QString fit() const;
    /** The clearance of the chosen fit in the part that is cut. */
    QJsonObject clearance() const;

    Project &m_project;
    LengthFields m_lengths;
    QJsonObject m_joint;
    bool m_isFilling = false, m_isTyped = false; ///< The gap was typed rather than taken from the fit.
    QFormLayout *m_form;
    QComboBox *m_adds, *m_fit;
    QLabel *m_cuts, *m_source;
    QToolButton *m_swap;
    GapSection *m_section;
    QWidget *m_sectionRow;
};
