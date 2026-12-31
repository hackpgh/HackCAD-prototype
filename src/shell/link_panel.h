/**
 * @file
 * The panel of a link between joints, and of the motor of a joint (SCR-MOTION-02).
 */
#pragma once

#include "assembly_links.h"
#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"
#include "widget_forwards.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>

class DriveBox;
class GearLinkBox;
class LengthField;
class Project;
class QMenu;
class WrappedLabel;

/**
 * Which joint moves which, what the ratio is worked out from, and the other direction (E2); what the firmware of a machine needs (E3); the
 * joints that turn together (E5); and the motor and the Turn handle of the joint that drives (E4). It shows what it is given and says
 * what somebody changed: a new link is made with OK, of one that is there each change counts at once.
 */
class LinkPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    /** A joint that can be chosen. */
    struct Joint {
        QString id, name, type;
    };

    LinkPanel(Project &project, QWidget *parent);

    /** Shows a link; `isNew` while it is not in the project. The joints are those of its sub-assembly. */
    void load(const LinkList::Link &link, const QList<Joint> &joints, bool isNew);
    /** Shows the motor of a joint alone, with a list of the joints that can have one. */
    void loadMotor(const QString &mate, const QList<Joint> &joints);
    /** Whether the part Drive shows. */
    void showDrive(bool isShown);
    /** Opens the list of the joint that is missing. */
    void repair();
    /** Puts the focus where somebody starts. */
    void enter();
    /** Gives the parts their names of SCR-MOTION-02 while the panel is open. */
    void nameParts(bool isNamed);

    DriveBox &drive() const { return *m_drive; }
    /** The check of a pair of printed gears (E6), and the way to its panel. */
    GearLinkBox &gears() const { return *m_gears; }
    QComboBox &driver() const { return *m_driver; }
    QComboBox &driven() const { return *m_driven; }
    QComboBox &microsteps() const { return *m_microsteps; }
    QCheckBox &reverse() const { return *m_reverse; }
    /** The field of a size, such as `teeth`: a QSpinBox, or a LengthField for lengths. */
    QWidget *size(const QString &name) const;
    QPushButton &together() const { return *m_together; }
    QString ratio() const;
    QString firmware() const;

signals:
    /** The belt of a link shall be changed. */
    void beltWanted(const QString &link);
    /** Somebody changed something of the link: arguments as edit_link takes them. */
    void given(const QJsonObject &changes);
    /** The link is to be deleted. */
    void removeWanted();
    /** Another joint is to be driven. */
    void jointWanted(const QString &mate);

private:
    /** A size with its field and whether it comes from the part. */
    struct SizeRow {
        QWidget *row = nullptr, *field = nullptr;
        QLabel *fromPart = nullptr;
        QToolButton *follow = nullptr;
    };

    void addSize(const QString &name, const QString &label, const QString &tip);
    void showSize(const SizeRow &row, const LinkList::Size &size);
    void fill(QComboBox &list, const QString &chosen, bool isDriver) const;
    void giveDrivers(QStringList drivers);

    Project &m_project;
    bool m_isShowing = false;
    LinkList::Link m_link;
    QList<Joint> m_joints;
    QWidget *m_broken, *m_details, *m_motorSteps;
    WrappedLabel *m_why;
    QComboBox *m_driver, *m_driven, *m_microsteps, *m_joint;
    QHash<QString, SizeRow> m_sizes;
    QLabel *m_ratio, *m_firmware, *m_others, *m_problem;
    QCheckBox *m_reverse;
    QPushButton *m_together, *m_delete, *m_ok, *m_cancel;
    QMenu *m_choices;
    QSpinBox *m_steps;
    QFormLayout *m_form = nullptr, *m_detailRows = nullptr;
    DriveBox *m_drive;
    GearLinkBox *m_gears;
    QWidget *m_belt;
    WrappedLabel *m_beltSaid;
    operation_panel::NamedParts m_parts;
};
