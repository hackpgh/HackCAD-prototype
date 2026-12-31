/**
 * @file
 * The panel of a belt drive (R-MOT-006, DLG-MOTION-02).
 */
#pragma once

#include "assembly_tool.h"
#include "assembly_links.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <array>

class LengthField;
class Project;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class SentenceButton;
class WrappedLabel;

/**
 * Asks for the pulley of the motor, the idler and the part that the belt pulls, one click after the other, and shows what the core works
 * out from them: how far a turn moves, the length of the belt, and the steps for the firmware.
 */
class BeltPanel : public AssemblyToolPanel {
    Q_OBJECT
public:
    enum Pick { Pulley, Idler, Clamp };
    /** A part that was clicked. */
    struct Picked {
        QString id;   ///< The instance, in the open sub-assembly.
        QString name;
    };

    explicit BeltPanel(Project &project, QWidget *parent = nullptr);

    /** Empties the panel for a new drive. */
    void begin();
    /** Fills it for a drive that is there; `names` are those of its pulleys and then of the part that it pulls. */
    void change(const LinkList::Belt &belt, const QStringList &names);
    void enter() override;

    /** What the next click picks. */
    Pick wanted() const { return m_wanted; }
    /** Takes the part that was clicked, and goes on to the next one. */
    void take(const Picked &picked);
    const Picked &picked(Pick pick) const { return m_picked[pick]; }
    /** Whether all that the drive needs is picked. */
    bool isPlaced() const;
    /** What add_belt_drive or edit_belt_drive takes, but for the clamp of the library. */
    QJsonObject arguments() const;
    /** What to do next, for the line of hints. */
    QString hint() const;

    /** Shows the answer of belt_plan. */
    void show(const QJsonObject &plan);
    /** The results as they are read out: "40 mm per motor turn. Loop 1,370 mm. …". */
    QString sentence() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void ask(const QString &name, const QJsonValue &value);
    void read();
    void showPicks();
    void showResults(const QJsonObject &link);
    bool isClosed() const;

    QFormLayout *m_form, *m_foot = nullptr;
    std::array<SentenceButton *, 3> m_places{};
    QComboBox *m_kind, *m_microsteps;
    LengthField *m_loop, *m_slot;
    QLabel *m_ratio, *m_length, *m_buy, *m_firmware, *m_problem, *m_warning;
    WrappedLabel *m_move, *m_line;
    QWidget *m_ratioRow = nullptr, *m_loopRow = nullptr, *m_slotRow = nullptr, *m_lengths, *m_steps, *m_moveRow, *m_lineRow;
    QPushButton *m_moveIt, *m_lineUp;
    QStringList m_fixed; ///< The names of a drive that is there.
    std::array<Picked, 3> m_picked;
    Pick m_wanted = Pulley;
    QJsonObject m_asked; ///< What was chosen or typed, as the command takes it.
    bool m_isNew = true, m_isFilling = false;
};
