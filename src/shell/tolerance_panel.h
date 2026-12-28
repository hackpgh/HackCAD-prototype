/**
 * @file
 * The fields of the tolerance of one size: how it is given, its values, the fits, and what they come to (SCR-MACH-02).
 */
#pragma once

#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <array>

class ChoiceButton;
class FitList;
class FitPicture;
class Project;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class ValueField;
class WrappedLabel;

/**
 * The panel for the tolerance of a size of the model, or of a dimension that is only on a sheet. It asks the core at every key what the
 * typed values come to (the view `tolerance`) and shows it; it changes nothing in the project. Whoever has it sends `set_tolerance` or
 * `set_sheet_tolerance` with arguments() when it says accepted().
 */
class TolerancePanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    /** @param prefix the beginning of the object names of its controls, as a window has two of them */
    TolerancePanel(Project &project, QLatin1StringView prefix, QWidget *parent = nullptr);

    /**
     * Shows a size with the tolerance that it has.
     * @param target what the view `tolerance` is asked for: `feature` and `field`, or `measured`
     * @param side `hole` or `shaft` where that is known
     */
    void open(const QJsonObject &target, const QString &side);
    /** Reads the size again after the project changed; what is typed stays. The side is empty where it is still not known. */
    void refresh(const QString &side = {});
    /** Goes back to the tolerance that the size has (I3). */
    void restore();

    /** Whether something is typed or chosen that the size does not have yet. */
    /** Whether a fit is chosen, and not values. */
    bool isFit() const { return m_type == u"fit"; }
    bool isEdited() const { return m_isEdited; }
    /** Puts what was typed to use; false when a value is missing or wrong. */
    bool read();
    /** The tolerance as the commands take it. */
    QJsonObject arguments() const;
    /** The size as it would read, such as "Ø22 H7"; empty while the values are refused. */
    const QString &label() const { return m_label; }
    /** The names of the clauses of SCR-MACH-02, while its tool is on. */
    void nameParts(bool named);
    /** Puts the focus on what is chosen in E1. */
    void enter() const;

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    /** The two values, once for lengths and once for angles. */
    struct Values {
        ValueField *upper, *lower;
    };

    void build(QLatin1StringView prefix);
    ValueField *value(const QString &kind, const QString &name);
    void load(const QJsonObject &now);
    void completePair(const QJsonArray &fits);
    void choose(const QString &type);
    void takeCode(const QString &hole, const QString &shaft);
    void takeSide(const QString &side);
    void changed();
    void ask();
    void show(const QJsonObject &answer);
    void showFit(const QJsonObject &answer);
    void showValues();
    bool isComplete() const;
    bool isHole() const;
    QString source() const;
    const Values &values() const { return m_isAngle ? m_angles : m_lengths; }

    Project &m_project;
    QJsonObject m_target, m_answer;
    QString m_side;                ///< Of the size, where it is known; empty while the member has to say.
    QString m_ownSide;             ///< What the member said.
    QString m_type, m_code;        ///< What is chosen in E1, and the fit; it stays when its values are typed over.
    QString m_hole, m_shaft;       ///< The pair whose gap is shown: one is the size's own, the other is what it goes with.
    QString m_label;
    QJsonObject m_former; ///< The tolerance that the size has, as arguments() gives it.
    bool m_isEdited = false, m_isAngle = false;

    QWidget *m_types = nullptr, *m_valueBox = nullptr, *m_sides = nullptr, *m_codes = nullptr, *m_results = nullptr;
    QList<ChoiceButton *> m_typeButtons;
    ChoiceButton *m_isForHole = nullptr, *m_isForShaft = nullptr;
    WrappedLabel *m_note = nullptr, *m_span = nullptr, *m_overtyped = nullptr;
    std::array<WrappedLabel *, 3> m_result = {};
    QPushButton *m_back = nullptr;
    Values m_lengths = {}, m_angles = {};
    QLabel *m_upperName = nullptr, *m_lowerName = nullptr, *m_problem = nullptr;
    FitList *m_fits = nullptr;
    QComboBox *m_holes = nullptr, *m_shafts = nullptr;
    FitPicture *m_picture = nullptr;
    QFormLayout *m_form = nullptr;
};
