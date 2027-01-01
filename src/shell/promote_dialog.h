/**
 * @file
 * The dialog Promote (DLG-ELEC-02): what a tested breadboard is turned into.
 */
#pragma once

#include "apart_reader.h"

#include <QDialog>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>

#include <functional>

class Project;
class QButtonGroup;
class QComboBox;
class QFormLayout;
class QPushButton;
class QSpinBox;
class WrappedLabel;
struct CamMachine;
struct LibraryStock;

/**
 * Asks for the size, the copper, the bit, the side of the parts and the priority of a milled board, or for the holes of a perfboard, and
 * for the names of the power rails that nobody named. What the board would become is read from the core after every change, beside the
 * window, and told in the dialog. Who opens it makes the board and closes the dialog once that has worked.
 */
class PromoteDialog : public QDialog {
    Q_OBJECT
public:
    /** @param type `milled` or `perfboard`; the project must live longer */
    PromoteDialog(Project &project, const QString &layout, const QString &type, QWidget *parent = nullptr);

    /** The arguments of `promote_board` as they are chosen now. */
    QJsonObject wanted() const;

    /** Offers the blanks for circuit boards among these stocks. */
    void showBlanks(const QList<LibraryStock> &stocks);
    /** Offers these machines; the one that is marked for circuit boards is chosen. */
    void showMachines(const QList<CamMachine> &machines);
    /** Offers the pointed bits that somebody has, the finest chosen, and a usual one. */
    void showBits(const QJsonArray &bits);
    /** The board could not be made, for a reason that the core gives. */
    void showRefusal(const QString &problem);
    /** Whether it still waits for what the board would become. */
    bool isReading() const { return m_reader.isRunning(); }

signals:
    /** "Promote" was clicked. */
    void promoteWanted();

private:
    bool isMilled() const { return m_type == QLatin1StringView("milled"); }
    void addMilled();
    void addHoles();
    QWidget *pair(QLatin1StringView id, const QString &spoken, QButtonGroup *&group, const QStringList &names, const QStringList &words, bool isColumn);
    void read();
    void take(const QJsonObject &plan);
    void addRails(const QJsonArray &nameless);
    void showReach();

    Project &m_project;
    const QString m_layout, m_type;
    QJsonObject m_plan; ///< What the core said last.
    QFormLayout *m_form, *m_rails = nullptr;
    QComboBox *m_size = nullptr, *m_machine = nullptr, *m_bit = nullptr;
    QButtonGroup *m_copper = nullptr, *m_side = nullptr, *m_priority = nullptr;
    QWidget *m_sideBox = nullptr, *m_railBox = nullptr;
    QSpinBox *m_columns = nullptr, *m_rows = nullptr;
    QMap<QString, QComboBox *> m_names; ///< The fields of the rails, by rail.
    WrappedLabel *m_tooSmall = nullptr, *m_rules = nullptr, *m_reach = nullptr, *m_beside = nullptr, *m_off = nullptr, *m_unwired = nullptr, *m_problem = nullptr;
    QPushButton *m_promote = nullptr;
    std::function<void()> m_grow; ///< Gives the dialog the room that it needs by now.
    ApartReader m_reader;         ///< Last, as it delivers to what is above.
};
