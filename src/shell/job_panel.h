/**
 * @file
 * The panel Job setup: the machine, the blank and its zero (DLG-CAM-01, R-CAM-001 to R-CAM-003).
 */
#pragma once

#include "cam_job.h"
#include "machine_library.h"
#include "panel_status.h"
#include "tool_panel.h"
#include "widget_forwards.h"

#include <QJsonObject>
#include <QList>
#include <QString>

class LengthField;
class Project;
class WorkholdingField;
class ZeroField;

/** A stock that a blank can be cut from. */
struct BlankStock {
    QString id, name;
    QJsonObject stock; ///< What the command use_stock takes for it.
    bool operator==(const BlankStock &) const = default;
};

/**
 * What a job is made on and from: its name, the part, the machine with what it still lacks, the blank as the part with a margin, a stock
 * of the library or another body, its size beside the travel of the machine, and the place of the zero. It changes nothing in the
 * project: whoever has it sends the command, and asks the core for the answer that showPlan() takes after every edited().
 */
class JobPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    JobPanel(Project &project, QWidget *parent = nullptr);

    /** Offers these machines; one that is chosen stays so, the first that is ready is when none was. */
    void setMachines(const QList<CamMachine> &machines);
    /** Chooses this machine, as soon as it is one of those that are offered. */
    void useMachine(const QString &machine);
    /** Offers these stocks, in this order. */
    void setStocks(const QList<BlankStock> &stocks);

    /** Starts a new job with a name for a body; when they are empty, the core names it and chooses the body. */
    void begin(const QString &name = {}, const QString &body = {});
    /** Shows the settings of a job that is there, which Save changes, with what holds the blank in one of its setups. */
    void edit(const CamJob &job, const QString &setup);
    /** The ID of the job that is edited; empty for a new one. */
    const QString &job() const { return m_job; }

    /** The settings as the view `job_plan` takes them. */
    QJsonObject question() const;
    /** Shows what the core says about them. */
    void showPlan(const QJsonObject &plan);
    /** The settings as add_job takes them, or change_job with the ID of the job. */
    QJsonObject arguments() const;
    /** Whether they are other ones than those that the panel opened with. */
    bool isDifferent() const { return arguments() != m_opened; }

    /** Puts the zero somewhere else, as a click on the blank does (I2). */
    void setZero(const QJsonObject &zero);
    /** Whether the next click on the blank may be anywhere on it. */
    bool isPicking() const;

    /** What holds the blank. */
    WorkholdingField &holding() const { return *m_holding; }
    /** The body whose faces the jaws can hold: the blank when it is one, else the part. */
    QString heldBody() const;

signals:
    /** isPicking() is different. */
    void pickingChanged();
    /** The member wants to fill in or change this machine; a new one when it is empty. */
    void machineSetupWanted(const QString &machine);

private:
    enum BlankKind { Margin, Item, Body };
    void start(const QString &job, const QString &name);
    void setBlank(const QJsonObject &blank);
    void showItem();
    void addBlankRows(QFormLayout &form);
    void showBlankRows();
    void showMachine();
    const CamMachine *machine() const;
    QJsonObject blank() const;
    void change();

    Project &m_project;
    QList<CamMachine> m_machines;
    QList<BlankStock> m_stocks;
    QString m_job, m_setup, m_body;
    QString m_shownMachine, m_wantedMachine; ///< What was chosen last, and what is to be chosen once the libraries have it.
    QString m_missingMachine, m_missingName; ///< Of the job that is edited, when the libraries have no such machine.
    QJsonObject m_item, m_opened;            ///< The stock that is chosen, also when the libraries lack it, and the settings at the start.
    bool m_isFilling = false;                ///< The panel shows something itself; nobody typed.
    bool m_hasMargin = false;                ///< A margin was typed or shown, else the usual one of the core comes.
    bool m_hasPiece = false;                 ///< The same of the sides of a piece.

    QLabel *m_heading, *m_ready, *m_size, *m_problem;
    QLineEdit *m_name;
    QComboBox *m_bodies, *m_machine, *m_items, *m_blankBody;
    QButtonGroup *m_kinds;
    QPushButton *m_machineSetup;
    LengthField *m_margin, *m_alongX, *m_alongY;
    ZeroField *m_zero;
    WorkholdingField *m_holding;
    QFormLayout *m_form = nullptr;
    QPushButton *m_ok = nullptr;
};
