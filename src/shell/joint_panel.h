/**
 * @file
 * The fields of the tool Joinery in the properties panel (SCR-WOOD-03).
 */
#pragma once

#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

class Project;
class QButtonGroup;
class QCheckBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QSpinBox;
class QToolButton;
class ValueField;
class WrappedLabel;

/**
 * The panel of SCR-WOOD-03: a picture for each kind of joint, grey with a reason when the two parts cannot have it (E1); which part
 * gets the groove and which goes in, with Swap (E2); the sizes of the kind (E3), which show what the joint gets by itself until
 * somebody types another; whether every place like this one gets it too (E4). Then what the joint would change, what to look at, a red
 * line for what keeps it from being made, and OK and Cancel. It changes nothing in the project: whoever has it asks the view
 * `joint_preview`, gives the answer to showPreview() and sends add_joint with arguments().
 */
class JointPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    JointPanel(Project &project, QWidget *parent);

    /** The kind that somebody chose, `dado`, `rabbet`, `tenon`, `dowel`, `pocket` or `box`; empty while the parts decide it. */
    const QString &chosen() const { return m_chosen; }
    /** The kind that is shown; empty while there is none. */
    QString kind() const;
    /** Chooses a kind, as a click on its picture does. */
    void choose(const QString &kind);

    /** Starts again with no kind, and every size as the joint gets it by itself. */
    void reset();
    /** Shows the settings of a joint that is opened again (R-HIST-013), with the formulas of its sizes. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);
    /** Shows an answer of the view `joint_preview`; an empty one while there are no two parts. */
    void showPreview(const QJsonObject &preview);

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of add_joint without the two parts: only the sizes that somebody gave, so that the others follow the parts. */
    QJsonObject arguments() const;
    /** The two sizes that stand beside the joint in the view, such as "Tenon thickness 1/4 in". */
    QStringList viewSizes() const;
    /** Puts the focus on the first size of the kind, or on the pictures while there is none. */
    void enter();
    /** Gives the parts of the panel their names of SCR-WOOD-03 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    ValueField *field(const QString &key) const { return m_fields.value(key); }
    QToolButton *picture(const QString &kind) const;
    QCheckBox &all() const { return *m_all; }
    QPushButton &swapButton() const { return *m_swap; }
    /** Which part gets the groove and which goes in. */
    QString who() const;
    /** What the joint would change. */
    QString outcome() const;

signals:
    /** The two parts are to change places. */
    void swapWanted();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Size;
    static const QList<Size> &sizes();
    bool isShown(const Size &size) const;
    bool isOwn(const QString &key) const;
    void forgetSizes();
    void showRows();
    void showKinds(const QJsonObject &preview);
    void showParts(const QJsonObject &preview);
    void suggest(const QJsonObject &sizes);
    void changed();
    QWidget *pictures();
    QWidget *partsRow();

    Project &m_project;
    bool m_filling = false;
    QString m_chosen;
    QButtonGroup *m_kinds;
    QHash<QString, ValueField *> m_fields; ///< By the name of the size in add_joint.
    QHash<QString, QLabel *> m_names;
    QHash<QString, QWidget *> m_rows;
    QHash<QString, QString> m_suggested; ///< What the joint gets by itself, as the field shows it.
    QSpinBox *m_fingers;
    int m_suggestedFingers = 0;
    QCheckBox *m_otherFace, *m_all;
    WrappedLabel *m_who, *m_outcome;
    QPushButton *m_swap;
    QToolButton *m_clear = nullptr;
    QLabel *m_warning, *m_problem;
    QWidget *m_sizeBox = nullptr;
    QFormLayout *m_form = nullptr, *m_sizeForm = nullptr;
    operation_panel::NamedParts m_parts;
};
