/**
 * @file
 * The fields of the tool Cutout in the properties (DLG-ELEC-04): openings in a shell for the controls, the ports or the displays of a board.
 */
#pragma once

#include "cap_section.h"
#include "stocked_panel.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QStringList>

#include <optional>

class LengthField;
class PortRows;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;

/** The panel of openings for a board: the board, the shell, what gets an opening, the caps, and a section of the one that is chosen. */
class CutoutPanel : public StockedPanel {
    Q_OBJECT
public:
    CutoutPanel(Project &project, QWidget *parent);

    /** Starts again, with nothing picked. */
    void reset();
    /** Shows the settings of openings that are there. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);
    /** The step of the board; empty while none is picked. */
    QString chosenBoard() const;
    void setBoard(const QString &feature);
    /** The body that the openings go into; empty while none is picked. */
    const QString &shell() const { return m_shell; }
    void setShell(const QString &body);
    bool isForPorts() const;
    /** Whether the openings are windows for displays (R-ELEC-038 C2). */
    bool isForDisplays() const;
    /** What the panel says, as the command takes it; without the part. */
    QJsonObject arguments() const;
    /** Shows what the view `board_cutouts_preview` says. */
    void showPreview(const QJsonObject &preview);

    /** The control whose cap and section are shown; empty for none. */
    QString current() const;
    QComboBox &from() const { return *m_from; }
    QComboBox &boards() const { return *m_board; }
    QListWidget &controls() const { return *m_controls; }
    /** Opens Measure my display; shown when the openings are for displays. */
    QPushButton &measure() const { return *m_measure; }
    QCheckBox &cross() const { return *m_cross; }
    /** The field of a size of the cap, by its name in the command: `size`, `arm`, `height`, `neck`, `thick` or `pivot`. */
    LengthField *capField(const QString &key) const;
    QDoubleSpinBox &tilt() const { return *m_tilt; }
    CapSection &section() const { return *m_section; }
    PortRows &ports() const { return *m_ports; }

signals:
    /** Another control, or another port, is shown or pointed at. */
    void currentChanged();
    /** A member wants to measure a display that the library does not know. */
    void measureWanted();

private:
    struct CapField {
        QString key;
        LengthField *field;
    };
    void addCapFields();
    void showBoards(const QJsonArray &boards);
    void showControls(const QJsonArray &rows);
    void showCap();
    void showSection();
    void showKind();
    void changeKind();
    void suitKind();
    bool hasNoDisplay() const;
    void showNotes(bool isAnswer);
    void showShell();
    void tick(const QString &id, bool on);
    void setCap(const QString &key, const QJsonValue &value);
    void useForAll();
    void setCross(bool one);
    QString words(const QJsonObject &row) const;
    /** What the core said of the current control; empty for none. */
    QJsonObject row() const;
    /** Where the cap of a control is in m_caps; -1 for none. */
    qsizetype capOf(const QString &control) const;
    /** A length as it is being typed in a field of the panel, or else the one that the core worked out. */
    double live(const QString &key) const;

    QComboBox *m_from, *m_board, *m_shape;
    QListWidget *m_controls;
    QCheckBox *m_cross;
    QDoubleSpinBox *m_tilt;
    QPushButton *m_all, *m_measure;
    CapSection *m_section;
    PortRows *m_ports;
    WrappedLabel *m_into, *m_none, *m_about, *m_sizes, *m_above, *m_travel, *m_checked;
    QFormLayout *m_controlGroup = nullptr, *m_capGroup = nullptr, *m_portGroup = nullptr, *m_stackGroup = nullptr, *m_travelGroup = nullptr;
    QLabel *m_clearanceName = nullptr;
    QList<QWidget *> m_ofControls;
    QList<CapField> m_capFields;
    QString m_shell;
    QJsonArray m_caps, m_rows, m_boards;
    QStringList m_off, m_pad;
    QJsonObject m_preview;
    bool m_isNew = true; ///< Nobody has said yet whether one cap sits on the D-pad.
    bool m_loads = false;
};
