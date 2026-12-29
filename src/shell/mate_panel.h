/**
 * @file
 * The panel "Joint" between placed parts (DLG-ASM-01).
 */
#pragma once

#include "assembly_mates.h"
#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <array>
#include <optional>

class Project;
class QButtonGroup;
class QCheckBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QToolButton;
class ValueField;
class WrappedLabel;

/**
 * The panel of DLG-ASM-01: a row with a picture, a name and one line for each type of joint (E1); which part moves and on what, each
 * picked in the view (E2, E3); the limits of what the type leaves free (E4); Same as first while several parts are chosen (E5); and, for a
 * joint that contradicts another, which two and what helps (E6); and whether the picks come together, and how (E7). It changes nothing in
 * the project: whoever has it asks the view `mate_preview` and sends the commands.
 */
class MatePanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    /** The two parts of a joint. */
    enum End { Moving, Still };
    /** What was picked for one of them. */
    struct Pick {
        QJsonObject pick; ///< As add_mate takes it.
        QString words;    ///< Such as "Rail · straight edge".
        QString sort;     ///< `whole`, `line`, `plane` or `point`; empty when it is not known.
    };

    MatePanel(Project &project, QWidget *parent);

    /** Starts again: a slider with nothing picked and no limits. */
    void reset();
    /** Shows a joint that is changed. `words` name its two parts. */
    void load(const MateList::Mate &mate, const QString &moving, const QString &still);

    /** What a type is called in the interface, such as "Slider" for `slider`. */
    static QString nameOf(const QString &type);
    /** The type as the core calls it, such as `slider`. */
    QString type() const;
    /** Chooses a type, as a click on its row does. */
    void choose(const QString &type);
    /** Shows what was picked for one end; nothing takes it away. */
    void setPick(End end, const std::optional<Pick> &pick);
    const std::optional<Pick> &pick(End end) const { return m_picks[end]; }
    /** The end that the next click in the view is for. */
    End next() const { return m_next; }
    /** Offers Same as first for these other parts; none hides it. */
    void setOthers(const QStringList &names);
    /** Shows with which joint this one contradicts, such as "Fixed", next to Remove and Change; an empty name hides both. */
    void setConflict(const QString &other);

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of add_mate that the panel knows; both picks have to be there. */
    QJsonObject arguments() const;
    /** Whether somebody changed anything since load(). */
    bool isChanged() const { return m_isChanged; }
    /** Puts the focus on the chosen type. */
    void enter();
    /** Gives the parts of the panel their names of DLG-ASM-01 while it is open, and takes them away when it closes. */
    void nameParts(bool named);

    QToolButton *row(const QString &type) const;
    /** The field of a limit, such as `travel` and highest. */
    ValueField *limit(const QString &way, bool isHighest) const;
    QPushButton &same() const { return *m_same; }
    QPushButton &pickButton(End end) const { return *m_pickButtons[end]; }

signals:
    /** Same as first: this joint, and one like it for each of the other chosen parts. */
    void sameWanted();
    /** The new joint is not wanted because it contradicts another. */
    void removeWanted();
    /** The joint that it contradicts is to be changed. */
    void changeWanted();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** The limits of one way to move. */
    struct Way {
        QString name;
        QWidget *box = nullptr;
        QLabel *heading = nullptr;
        ValueField *lowest = nullptr, *highest = nullptr;
    };

    QWidget *types();
    QWidget *pickRow(End end, const QString &spoken);
    Way wayRow(const QString &name);
    void showRows();
    void showPicks();
    void changed();

    Project &m_project;
    bool m_filling = false, m_isChanged = false;
    QButtonGroup *m_types;
    std::array<std::optional<Pick>, 2> m_picks;
    std::array<QPushButton *, 2> m_pickButtons{};
    End m_next = Moving;
    QList<Way> m_ways;
    QCheckBox *m_together, *m_reverse;
    bool m_choseTogether = false; ///< Whether somebody said whether the picks come together.
    QLabel *m_limits;
    QPushButton *m_same;
    WrappedLabel *m_others;
    QWidget *m_conflict;
    QPushButton *m_remove, *m_change;
    QLabel *m_problem;
    QFormLayout *m_form = nullptr;
    operation_panel::NamedParts m_parts;
};
