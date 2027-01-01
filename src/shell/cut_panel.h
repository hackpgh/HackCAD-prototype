/**
 * @file
 * The panel of a cut: which bit, why, and how fast (SCR-CAM-02, R-CAM-006 to R-CAM-008).
 */
#pragma once

#include "cam_job.h"
#include "panel_status.h"
#include "tool_panel.h"
#include "widget_forwards.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <optional>

class CutDepth;
class CutShape;
class LengthField;
class Project;
class RateField;

/**
 * One operation of a job: what it cuts, the bit that suits with the reason, or what is missing and what another bit would change, and the
 * numbers of Gentle, Normal and Fast, which can be typed over. A bit is only ever the one that the member chose (R-CAM-008 C6). It changes
 * nothing in the project: whoever has it sends the commands, and asks the core for the answer that showChoice() takes after every edited().
 */
class CutPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    explicit CutPanel(Project &project, QWidget *parent = nullptr);

    /** Starts a new operation of this type in a setup, for these faces of the model or for none yet. */
    void begin(const CamJob &job, const QString &setup, const QString &type, const QJsonArray &geometry);
    /** Shows an operation that is there, which OK changes. */
    void edit(const CamJob &job, const CamOperation &operation);
    /** The ID of the operation that is changed; empty for a new one. */
    const QString &operation() const { return m_operation; }
    /** What kind of cut it is, by its ID in the schema. */
    QString type() const;

    /** The machine of the job as its library has it, whose limits the numbers keep; empty when it is not there. */
    void setMachine(const QJsonObject &machine);
    /** `limits` of the commands: what a machine of the library can do, as far as it says so. */
    static QJsonObject limitsOf(const QJsonObject &machine);
    /** The rows that say what it cuts and what its toolpath says. */
    CutShape &shape() const { return *m_shape; }
    /** Takes a bit of the library for this cut, as somebody chose it. */
    void setBit(const QJsonObject &bit);

    /** The settings as the view `bit_choice` takes them, without the bits. */
    QJsonObject question() const;
    /** Shows what the core says about them. */
    void showChoice(const QJsonObject &choice);
    /** The settings as add_operation or change_operation takes them. */
    QJsonObject arguments() const;
    /** What the job is cut from when somebody chose another material than the job has; an empty text goes by its stock again. */
    std::optional<QString> material() const;
    /** Whether anything is different from when the panel opened. */
    bool isDifferent() const { return material() || isCutDifferent(); }
    /** The same for the operation alone, without the material of the job. */
    bool isCutDifferent() const { return arguments() != m_opened; }

signals:
    /** Another bit is to be chosen from the library. */
    void otherBitWanted();
    /** A bit is to be added to the library: the one that suits, as far as it is known, or what the cut needs. */
    void newBitWanted(const QJsonObject &bit);

private:
    /** A length that some kinds of cuts ask for, by its name in `cam_need`. */
    struct NeedRow {
        QString id;
        LengthField *field;
        bool isTyped = false;
    };

    void addNeeds(QFormLayout &form);
    QWidget *makeBitCard();
    QWidget *makeMissingCard();
    QWidget *makePresets();
    void addNumbers(QFormLayout &form);
    void start(const CamJob &job, const QString &operation, const QString &type);
    void showType();
    void showBit(const QJsonObject &choice);
    void showMissing(const QJsonObject &choice);
    void showNumbers(const QJsonObject &choice);
    void showOver(const QJsonObject &choice);
    void showMeasured(const QJsonObject &measured);
    void resetToModel();
    void lookForSmaller(double narrowest, double corner);
    void change();
    QString preset() const;
    QJsonObject need() const;
    QJsonObject newBit() const;

    Project &m_project;
    QString m_job, m_setup, m_operation, m_type, m_tool, m_jobMaterial;
    QJsonObject m_machine, m_bit, m_recommended, m_suggested, m_typed, m_opened; ///< `m_bit` is empty until somebody chose one here.
    QJsonObject m_kept; ///< What the operation asks of its bit, as it was when the panel opened.
    bool m_isFilling = false; ///< The panel shows something itself; nobody typed.
    bool m_hasAngle = false; ///< Somebody typed it.

    QLabel *m_heading, *m_line;
    QLineEdit *m_name;
    QComboBox *m_types, *m_materials;
    QList<NeedRow> m_needs;
    QLineEdit *m_angle;
    QString m_shownAngle; ///< The angle as the panel put it there itself.
    CutDepth *m_depth;
    QWidget *m_bitCard = nullptr, *m_missingCard = nullptr, *m_presetRow = nullptr;
    QLabel *m_picture, *m_bitName, *m_bitPlace, *m_why, *m_missing;
    QPushButton *m_use, *m_other, *m_library, *m_add;
    QVBoxLayout *m_others;
    QButtonGroup *m_presets;
    RateField *m_speed, *m_feed, *m_plunge;
    LengthField *m_perPass;
    QLabel *m_over, *m_chipLoad, *m_passes, *m_limited, *m_ask, *m_origin, *m_careful, *m_problem, *m_warning;
    QFormLayout *m_form = nullptr;
    CutShape *m_shape;
    QPushButton *m_reset;
    QPushButton *m_ok = nullptr;
};
