/**
 * @file
 * The fields of the tool Relief in the properties panel (DLG-CAM-05).
 */
#pragma once

#include "length_fields.h"
#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QString>

#include <optional>

class PlaceFields;
class Project;
class QCheckBox;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QRadioButton;
class QSlider;
class QToolButton;
class ReliefSource;
class ValueField;
class WrappedLabel;

/**
 * The panel of DLG-CAM-05: the picture or the model (E1), width and height (E2), depth and base (E3), which end of the grey is high (E4),
 * smoothing and edge fade (E5) and where the relief lies. It changes nothing in the project; whoever has it sends add_carved_relief with
 * arguments() and the face.
 */
class ReliefPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    ReliefPanel(Project &project, QWidget *parent);

    /** Starts again without a picture, at the origin. */
    void reset();
    /** Shows the settings of a relief that is opened again. */
    void load(const QString &relief, const QJsonObject &settings, const QJsonObject &formulas);

    /** Where the relief goes. */
    enum class Ground { origin, flat, round };
    /** Says which one is picked; on a face it stands, unless the member chooses otherwise. */
    void setGround(Ground ground);

    /** What is still needed or does not go together; empty when the relief can be made. Marks the field that it is about. */
    QString missing() const;
    /** Puts what was typed to use; false, with the focus on the field, when one has no value. */
    bool read();
    /** The arguments of add_carved_relief without the face. */
    QJsonObject arguments() const;
    /** Puts the focus on what is to be filled in first. */
    void enter();
    /** Gives the parts their names of DLG-CAM-05 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);
    /** Says how well the body follows the picture: `carving_marks` of the preview, or nothing. */
    void showAccuracy(const QJsonObject &marks);

    ReliefSource &source() const { return *m_source; }
    PlaceFields &place() const { return *m_place; }
    /** The field of a setting of the command, such as `width`. */
    ValueField &field(const QString &key) const;
    QCheckBox &linked() const { return *m_linked; }
    QRadioButton &highButton(bool white) const { return white ? *m_white : *m_black; }
    QSlider &smoothing() const { return *m_smooth; }
    QSlider &fade() const { return *m_fade; }
    QComboBox &direction() const { return *m_direction; }
    /** What the panel says below its fields: about the levels, what is not carved, the accuracy and that it cannot be milled yet. */
    QString notes() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** A length that does not work, by its setting, and why. */
    struct Wrong {
        QString key, reason;
    };
    void changed();
    void showState();
    void useModelSizes();
    void startFromPicture();
    QSlider *addSlider(const QString &key, const QString &label, const QString &tip, int part);
    void setLength(const QString &key, double length);
    std::optional<double> length(const QString &key) const;
    std::optional<double> shorterSide() const;
    std::optional<double> linkedHeight() const;
    std::optional<Wrong> wrong() const;

    Project &m_project;
    bool m_filling = false, m_edits = false;
    Ground m_ground = Ground::origin;
    QJsonObject m_marks;
    QFormLayout *m_form = nullptr;
    ReliefSource *m_source;
    LengthFields m_lengths;
    QCheckBox *m_linked;
    QLabel *m_linkedHeight;
    QPushButton *m_trueScale;
    QRadioButton *m_white, *m_black;
    QSlider *m_smooth = nullptr, *m_fade = nullptr;
    QLabel *m_on;
    QToolButton *m_noFace;
    QComboBox *m_direction = nullptr;
    PlaceFields *m_place;
    WrappedLabel *m_notes;
    QLabel *m_problem, *m_warning;
    QPushButton *m_ok = nullptr;
    operation_panel::NamedParts m_parts;
};
