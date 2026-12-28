/**
 * @file
 * The fields of the tools Text and Engrave in the properties panel (SCR-MODEL-14).
 */
#pragma once

#include "length_fields.h"
#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <utility>

class DrawingFields;
class PlaceFields;
class Project;
class QAbstractButton;
class QButtonGroup;
class QCheckBox;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QToolButton;
class Settings;
class TextFields;
class ValueField;

/**
 * The panel of SCR-MODEL-14: words, a drawing file, a sketch or a measuring scale (E1) with the fields of the one chosen (E2, E3, E6 to
 * E9), raised or sunk and how far (E4), and where it lies (E5). It changes nothing in the project; whoever has it sends add_artwork with
 * arguments() and the face.
 */
class ArtworkPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    ArtworkPanel(Project &project, Settings &settings, QWidget *parent);

    /** Starts again: words, raised 0.6 mm or, to `engrave`, sunk 0.5 mm. */
    void reset(bool engrave);
    /** The sketches of the project with closed shapes, as ID and name; the one chosen stays while it is one of them. */
    void setSketches(const QList<std::pair<QString, QString>> &sketches);
    /** Shows the settings of a step that is opened again; `report` is that of its drawing. */
    void load(const QJsonObject &settings, const QJsonObject &formulas, const QJsonObject &report);

    /** `text`, `drawing`, `sketch` or `scale` (E1). */
    QString source() const;
    void setSource(const QString &source);
    /** Puts all closed shapes of a sketch on the face. */
    void useSketch(const QString &sketch);
    /** Whether the scale is a pair of rules for the fence of a router table (E7). */
    bool isFence() const;
    /** The round edge whose centre is zero of a scale (E6); empty when it starts in the middle of the face. */
    const QJsonObject &opening() const { return m_opening; }
    void setOpening(const QJsonObject &edge);
    bool isRaised() const;
    /** Whether it lies on a flat face, on which it has a position; on another it lies where the face was clicked. */
    void setOnFlat(bool flat);

    /** What is still needed for a step; empty when there is one. */
    QString missing() const;
    /** Puts what was typed to use; false, with the focus on the field, when one has no value. */
    bool read();
    /** The arguments of add_artwork without the face. */
    QJsonObject arguments() const;
    /** Puts the focus on what to fill in first. */
    void enter();
    /** Gives the fields their names of SCR-MODEL-14 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    TextFields &text() const { return *m_text; }
    DrawingFields &drawing() const { return *m_drawing; }
    PlaceFields &place() const { return *m_place; }
    QComboBox &sourceBox() const { return *m_source; }
    QComboBox &sketchBox() const { return *m_sketch; }
    QComboBox &presetBox() const { return *m_preset; }
    QComboBox &directionBox() const { return *m_direction; }
    QCheckBox &leftRight() const { return *m_leftRight; }
    QCheckBox &through() const { return *m_through; }
    /** The button of Emboss (true) or Engrave. */
    QAbstractButton &resultButton(bool raise) const;
    /** The field of `height`, `length`, `tick`, `numberEvery`, `span`, `depth` or `bit`. */
    ValueField &field(const QString &key) const;
    QString zeroText() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void changed();
    void choosePreset();
    void chooseResult();
    void startDepth();
    void showRows();
    QList<const LengthFields *> shownLengths() const;

    Project &m_project;
    bool m_filling = false, m_onFlat = true;
    QFormLayout *m_form = nullptr;
    QComboBox *m_source, *m_sketch, *m_preset, *m_direction;
    TextFields *m_text;
    DrawingFields *m_drawing;
    PlaceFields *m_place;
    LengthFields m_height, m_scale, m_span, m_depth, m_bit;
    QWidget *m_sketchRow = nullptr, *m_presetRow = nullptr, *m_zeroRow = nullptr, *m_directionRow = nullptr;
    QLabel *m_zero, *m_depthName = nullptr, *m_problem, *m_warning;
    QToolButton *m_noZero;
    QCheckBox *m_leftRight, *m_through;
    QButtonGroup *m_result;
    QPushButton *m_ok = nullptr;
    QJsonObject m_opening;
    QString m_keptSketch;      ///< Of a step that is opened again, whose shapes stay while its sketch does.
    QStringList m_keptRegions;
    QStringList m_regions;     ///< The closed shapes of the sketch that is chosen.
    operation_panel::NamedParts m_parts;
};
