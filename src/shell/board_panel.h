/**
 * @file
 * The settings of a circuit board in the properties: size, the selected thing, rules, traces and the design check (SCR-ELEC-02).
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <optional>

class BoardMillBox;
class BoardRulesFields;
class LengthField;
class Project;
class ProtoFields;
class JumperFields;
class WireFields;
class WrappedLabel;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QListWidget;
class QPushButton;

/**
 * Shows what the views `board` and `board_check` say and asks for commands; it changes nothing itself. While a new board is drawn,
 * it shows only the size, with OK and Cancel (S1).
 */
class BoardPanel : public QWidget {
    Q_OBJECT
public:
    explicit BoardPanel(Project &project);

    /** Begins a new board: only its size, OK and Cancel show. The sketches are those that can be its outline, as ID and name. */
    void beginNew(const QList<QPair<QString, QString>> &sketches);
    /** Whether a new board is being drawn. */
    bool isNew() const { return m_isNew; }
    /** The outline was dragged to this size. Sizes that were typed stay. */
    void setDragged(double width, double height);
    /** Puts the keys into the field of the width with this digit. */
    void typeWidth(const QString &digit);
    /** The size of the new board: `width`, `height` and `corner`, or `sketch`, with `copper` and `thickness`. */
    QJsonObject newBoard() const;

    /** Shows a board, and in it what is selected. */
    void showBoard(const QJsonObject &board, const QString &selected, const QList<QPair<QString, QString>> &sketches);
    /** Says how the legs of the part that is held or dragged land, from `hole_preview`; empty when there is none. */
    void showHeld(const QJsonObject &preview);
    /** Shows the answer of the check; empty while it was not asked for. */
    /** `hasMore`: whether the model has electronics too, at which this check does not look. */
    void showCheck(const QJsonObject &check, bool hasMore = false);
    /** Scrolls to the result of the check, as selecting something scrolls to its fields. */
    void revealCheck();
    /** The way to a milling job for this board. */
    BoardMillBox &milling() const { return *m_milling; }
    /** Marks the connection of a board with holes that is made next; an empty one marks none. */
    void showNext(const QJsonObject &next);
    /** Shows the net that is lit, by its ID and its name, when no trace of it is selected; empty for none. */
    void showLitNet(const QString &net, const QString &shown);
    /** Turns the button of route assist into Stop while it looks for a way for this net, or for all when it is empty; nothing ends that. */
    void setSearching(const std::optional<QString> &net);
    /** Shows the section of the traces also when none is selected, for the width of those that are drawn. */
    void setRouting(bool routing);
    /** The width typed for new traces; 0 for that of the rules. */
    double routeWidth() const { return m_routeWidth; }
    /** The diameter for holes that are added: the one typed last, before that the hole for an M3 screw. */
    double holeDiameter() const;
    /** Lists the parts whose height is not known, which Board to 3D asks for (S8). */
    void setAsksHeights(bool asks);
    /** Hides everything but that list, while the board itself is not shown. */
    void showOnlyHeights(bool only);

    /** Says why parts of the circuit are not on the breadboard, as the view `breadboard_plan` tells it. */
    void showMissing(const QJsonArray &leftOut);

signals:
    /** A KiCad file shall be linked instead (R-ELEC-013 C4). */
    void linkWanted();
    /** One of the connections that are still to make was picked to be the next, by its place among them. */
    void nextWanted(int place);
    /** The next wires are flexible ones, or flat jumpers. */
    void styleWanted(bool flexible);
    /** A command for this board; `layout` is still to be added. */
    void commandWanted(const QString &type, const QJsonObject &args);
    void newSizeChanged();
    void okWanted();
    void cancelWanted();
    /** The check is asked for. */
    void checkWanted();
    /** A row of the check was chosen: a finding or an airwire. */
    void rowChosen(const QJsonObject &row);
    /** A part that is not on the board yet was chosen, by designator. */
    void placeWanted(const QString &part);
    void holeWanted();
    void areaWanted();
    void viaWanted();
    /** A trace is wanted in place of a jumper, or another part: a `wire` or a `resistor`. */
    void traceWanted(const QString &jumper);
    void jumperPartWanted(const QString &jumper, const QString &part);
    void routeWidthChanged();
    /** Route assist is asked for this net, by its ID; with an empty one, for all traces that are not locked. */
    void assistWanted(const QString &net);
    /** It must stop. */
    void stopWanted();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    LengthField *field(const QString &name, const QString &spoken);
    QWidget *makeSize();
    QWidget *makePart();
    QWidget *makeHole();
    QWidget *makeRoute();
    QWidget *makeCheck();
    QWidget *makeKicad();
    QWidget *makeUnplaced();
    QWidget *makeHeights();
    void reveal(QWidget *section);
    void showParts();
    void showSelected();
    void showRoute();
    void showAssist();
    void showTidy();
    void showKicad();
    void showUnplaced();
    void showHeights();
    void fillSketches(const QList<QPair<QString, QString>> &sketches, const QString &chosen);
    void sizeChanged(const QString &key, double length);

    Project &m_project;
    QJsonObject m_board;
    QString m_selected;
    bool m_isNew = false, m_isRouting = false, m_asksHeights = false, m_onlyHeights = false;
    QWidget *m_revealed = nullptr; // what is scrolled to when the panel gets another size; none leaves it where it is
    double m_routeWidth = 0;
    QString m_litNet, m_litName, m_assistNet;
    std::optional<QString> m_searching; ///< The net that route assist works on; empty for all.
    std::optional<double> m_holeDiameter; ///< Typed by the member.

    LengthField *m_width, *m_height, *m_corner, *m_thickness;
    bool m_widthTyped = false, m_heightTyped = false;
    QComboBox *m_outline, *m_copper;
    QWidget *m_size;
    QPushButton *m_addHole, *m_addArea;

    BoardMillBox *m_milling;
    QWidget *m_part, *m_hole, *m_route, *m_checkBox, *m_unplacedBox, *m_heightsBox, *m_kicad, *m_buttons;
    QLabel *m_partName;
    LengthField *m_x, *m_y, *m_partHeight;
    QDoubleSpinBox *m_rotation;
    QComboBox *m_side;
    LengthField *m_holeX, *m_holeY, *m_diameter;

    QLabel *m_net, *m_connections;
    LengthField *m_traceWidth;
    QComboBox *m_traceLayer;
    QPushButton *m_lock, *m_via, *m_remove, *m_deleteHole, *m_assist, *m_tidy;
    QFormLayout *m_routeForm;
    QWidget *m_connectionsRow;

    BoardRulesFields *m_rules;
    JumperFields *m_jumper = nullptr;
    WireFields *m_wires;  ///< Shown with those below.
    ProtoFields *m_proto; ///< In place of the other sections for a board with holes.
    QLabel *m_sizeHeading, *m_result;
    WrappedLabel *m_elsewhere, *m_kicadWords;
    QListWidget *m_findings;
    QListWidget *m_unplaced;
    QLabel *m_heightsWords;
    QFormLayout *m_heightsForm;
    QStringList m_heightsShown;
};
