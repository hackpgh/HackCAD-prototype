/**
 * @file
 * The fields of the tool Enclosure in the properties (DLG-ELEC-03), and the boards that can have one.
 */
#pragma once

#include "stocked_panel.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>

class PortRows;
class QCheckBox;
class QComboBox;

/** A board or a mounting plate that a case can go around. */
struct CaseBoard {
    QString feature, name;
    bool operator==(const CaseBoard &) const = default;
};
/** The boards that the answer of a view offers. */
QList<CaseBoard> boardsIn(const QJsonObject &preview);
/** All of them in a project; none while it is rebuilt. */
QList<CaseBoard> caseBoards(const Project &project);
/** The one among them with this ID, or in the part with this ID or with this step; empty for none. */
QString boardNear(const Project &project, const QList<CaseBoard> &boards, const QString &id);

/** The panel of a case around a board: the board, the walls, the standoffs, the lid, the openings and the vents. */
class EnclosurePanel : public StockedPanel {
    Q_OBJECT
public:
    EnclosurePanel(Project &project, QWidget *parent);

    /** Starts again, with no board. */
    void reset();
    /** Shows the settings of a case that is there. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);
    /** The step of the board; empty while none is picked. */
    QString chosenBoard() const;
    void setBoard(const QString &feature);
    /** What the panel says, as the command takes it. */
    QJsonObject arguments() const;
    /** Shows what the view `board_enclosure_preview` says. */
    void showPreview(const QJsonObject &preview);

    QComboBox &boards() const { return *m_board; }
    QComboBox &fixing() const { return *m_fixing; }
    QComboBox &screw() const { return *m_screw; }
    QComboBox &lid() const { return *m_lid; }
    QComboBox &fan() const { return *m_fan; }
    QCheckBox &vents() const { return *m_vents; }
    PortRows &ports() const { return *m_ports; }

private:
    void showBoards(const QList<CaseBoard> &boards);
    void showScrews(const QJsonArray &sizes);
    void showFacts(const QJsonObject &preview);

    QComboBox *m_board, *m_fixing, *m_screw, *m_lid, *m_fan;
    PortRows *m_ports;
    QCheckBox *m_vents;
    WrappedLabel *m_rests, *m_noPorts, *m_warm, *m_size, *m_checked;
    QString m_usualClearance; ///< What stands in the field until somebody types another; the command leaves it to the kind of board.
};
