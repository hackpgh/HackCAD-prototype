/**
 * @file
 * The fields of the tool Inlay in the properties panel (SCR-WOOD-07).
 */
#pragma once

#include "length_fields.h"
#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QLabel>
#include <QString>

#include <functional>

class BitPicture;
class DrawingFields;
class PlaceFields;
class Project;
class QButtonGroup;
class QComboBox;
class QFormLayout;
class QPushButton;
class QRadioButton;
class QToolButton;
class StockLibrary;
class ValueField;

/**
 * The panel of SCR-WOOD-07: where the shape comes from, how deep the pocket is (E1), the stock of the insert (E2), the fit (E3) and how
 * round the inside corners become (E4). It changes nothing in the project; whoever has it sends add_inlay with arguments(), the face and
 * the shape of a sketch.
 */
class InlayPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    /** `openShelf` shows the stock library. */
    InlayPanel(Project &project, const StockLibrary &library, std::function<void()> openShelf, QWidget *parent);

    /** Starts again: a shape of a sketch, 1/8 in deep, with the standard fit. */
    void reset();
    /** Shows the settings of a step that is opened again. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);

    bool isFromDrawing() const;
    void setFromDrawing(bool drawing);
    /** Says which shape of a sketch is picked; empty for none. */
    void showShape(const QString &name);
    /** Offers the stocks at least as thick as the pocket is deep; the one chosen stays while it is one of them (E2). */
    void offerStocks();
    /** Says which bit the preview used, in mm; 0 while there is none (E4). */
    void showBit(double millimetres);

    /** What is still needed for a step, but for the shape of a sketch; empty when there is nothing. */
    QString missing() const;
    /** Puts what was typed to use; false, with the focus on the field, when one has no value. */
    bool read();
    /** The arguments of add_inlay without the face and the shape of a sketch. */
    QJsonObject arguments() const;
    /** Puts the focus on the depth. */
    void enter();
    /** Gives the fields their names of SCR-WOOD-07 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    DrawingFields &drawing() const { return *m_drawing; }
    QComboBox &sourceBox() const { return *m_source; }
    QComboBox &stockBox() const { return *m_stock; }
    QComboBox &bitBox() const { return *m_bit; }
    /** The button of the fit `tight`, `standard` or `loose`. */
    QRadioButton &fitButton(const QString &fit) const;
    ValueField &depth() const;
    /** How much smaller the insert is on every side. */
    ValueField &gap() const;
    /** The smallest inside radius, as it stands in the panel. */
    QString radius() const;
    BitPicture &picture() const { return *m_picture; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void changed();
    void showRows();
    void chooseFit();
    QString fit() const;
    QString gapOf(const QString &fit) const;

    Project &m_project;
    const StockLibrary &m_library;
    bool m_filling = false;
    QFormLayout *m_form = nullptr;
    QComboBox *m_source, *m_stock, *m_bit;
    QLabel *m_shape, *m_radius, *m_problem, *m_warning;
    QToolButton *m_noShape;
    QWidget *m_shapeRow = nullptr, *m_shelfRow = nullptr, *m_radiusRow = nullptr;
    QPushButton *m_shelf;
    DrawingFields *m_drawing;
    PlaceFields *m_place;
    LengthFields m_depth, m_gap;
    QButtonGroup *m_fit;
    BitPicture *m_picture;
    QPushButton *m_ok = nullptr;
    QJsonObject m_kept; ///< The stock of a step that is opened again, as the step has it.
    operation_panel::NamedParts m_parts;
};
