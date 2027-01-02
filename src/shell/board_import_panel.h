/**
 * @file
 * The panel that takes a circuit board from the files of its layers (DLG-CAM-07, R-CAM-035 C1, C2).
 */
#pragma once

#include "panel_status.h"
#include "tool_panel.h"
#include "widget_forwards.h"

#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QString>

#include <functional>
#include <utility>
#include <vector>

class DrawingPicture;
class LengthField;
class Project;
class WrappedLabel;
struct CamMachine;

/**
 * One row for the file of each layer, SVG or DXF, what the board and its copper measure, and the machine; and what the files hold as
 * the core's view `board_import` read them, which whoever has the panel asks after every edited(). It changes nothing in the project.
 */
class BoardImportPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    explicit BoardImportPanel(Project &project, QWidget *parent = nullptr);

    /** Empties the panel for another board. @param machine the ID of the one that is chosen, if it is there */
    void begin(const QList<CamMachine> &machines, const QString &machine);
    /** Asks this for a file of a layer; empty for none. */
    void setAskFile(std::function<QString()> ask) { m_askFile = std::move(ask); }

    /** The files and the board as the view `board_import` takes them. */
    QJsonObject question() const;
    /** Shows what the core read. */
    void showRead(const QJsonObject &read);
    /** As the command `import_board` takes it. @param bits of the library, for the core to choose from */
    QJsonObject arguments(const QJsonArray &bits) const;

private:
    struct Layer {
        QString id;    ///< In the command: `outline`, `top`, `bottom` or `holes`.
        QString file;  ///< Its name; empty without one.
        QString text;  ///< One character for each byte of it.
        QString tip;   ///< What the layer is for.
        bool isWithoutUnit = false;
        QToolButton *choose = nullptr, *clear = nullptr;
        QComboBox *lines = nullptr; ///< What its lines stand for; none for the outline.
        QString answer = {};        ///< What the member chose there; empty while nobody did.
        bool isAmbiguous = false;   ///< Its lines can be meant in two ways.
    };
    void addLayer(QFormLayout &form, const QString &id, const QString &label, const QString &tip);
    /** A list below the file of the newest layer that says what its lines stand for, hidden while that is clear. @param choices their words and IDs */
    void addLines(QFormLayout &form, const QString &label, const QString &tip, const QList<std::pair<QString, QString>> &choices);
    void showLines(const QJsonObject &read);
    void choose(Layer &layer);
    void change();
    void forget(Layer &layer);
    void showLayers();
    const Layer *layerOf(const QString &id) const;

    std::function<QString()> m_askFile;
    std::vector<Layer> m_layers; ///< Never grows after the panel is built: its buttons know their entry.
    QList<CamMachine> m_machines;
    QString m_unreadable;        ///< Why a file could not be read.
    bool m_isFilling = false;

    QComboBox *m_units, *m_machine;
    QCheckBox *m_isFromBelow;
    LengthField *m_thickness, *m_copper;
    QLabel *m_empty;
    WrappedLabel *m_found;
    QLabel *m_notes, *m_problem;
    DrawingPicture *m_picture; ///< One side as it lies under the eye, to compare with the board.
    QLabel *m_side; ///< Which side that is, and from where it is seen.
    QFormLayout *m_form = nullptr, *m_foot = nullptr;
};
