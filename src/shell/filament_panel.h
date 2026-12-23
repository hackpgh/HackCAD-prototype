/**
 * @file
 * The filaments of the printer's slots and the bodies with their slots, in the properties of the Print tab (SCR-PRINT-01.E2, E3, S5).
 */
#pragma once

#include <QColor>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QPixmap>
#include <QPoint>
#include <QPointer>
#include <QString>
#include <QToolButton>
#include <QWidget>

#include <optional>
#include <vector>

class QComboBox;
class QGridLayout;
class QLabel;
class QListWidget;
class QMenu;
class QMimeData;
class QMouseEvent;

/** A colour as a small square with a border, for a filament or a body. */
QPixmap swatchOf(const QColor &colour, int side);

/** The swatch of a filament: a click opens the colour picker, a drag carries the filament to a body or a face in the view (I2). */
class FilamentSwatch : public QToolButton {
    Q_OBJECT
public:
    explicit FilamentSwatch(int slot, QWidget *parent = nullptr);
    int slot() const { return m_slot; }

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int m_slot;
    std::optional<QPoint> m_pressed;
};

/**
 * What the core's view `slot_map` says, for people: one row per slot with its number, its material, its colour and "about 34 g" (E2);
 * the amber message when the printer has one slot and the bodies use more (S5); the bodies with their colour and slot (E3), where 1 to 9
 * put the marked body on that slot (A2); and what a rebuild dropped. It changes nothing itself: it says what was chosen, and
 * PrintColours sends the commands.
 */
class FilamentPanel : public QWidget {
    Q_OBJECT
public:
    explicit FilamentPanel(QWidget *parent = nullptr);

    /** Shows the view `slot_map` of the core, and whether each body fits the bed as the view `bed_check` says (E3). */
    void showMap(const QJsonObject &map, const QJsonObject &bed = {});
    /** Marks the row of a body, or none, without saying so. */
    void markBody(const QString &id);
    /** The body of the marked row; empty for none. */
    QString markedBody() const;
    /** Opens the menu of the slots as swatches with their numbers and materials, for a body (I3); it says what was picked. */
    QMenu *popupSlotMenu(const QString &body, const QPoint &global, QWidget *parent);

    /** What a drag of the filament of a slot carries. */
    static QMimeData *dragData(int slot);
    /** The slot that a drag carries, if it is a filament. */
    static std::optional<int> slotIn(const QMimeData &data);

    /** What the last map said. */
    const QJsonObject &map() const { return m_map; }
    /** The colour of a slot, as the map says. */
    QColor colourOf(int slot) const;
    QListWidget *bodies() const { return m_bodies; }
    QLabel *oneColour() const { return m_oneColour; }
    /** The weight in the row of a slot, such as "about 5 g"; empty without such a row. */
    QString gramsOf(int slot) const;

signals:
    /** A material or a colour was chosen for a slot. */
    void filamentChosen(int slot, const QString &material, const QString &colour);
    /** A slot was chosen for a body, with the keys of the list or in its menu. */
    void slotChosen(const QString &body, int slot);
    /** Somebody marked a row of the list. */
    void bodyMarked(const QString &body);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Row {
        int slot;
        FilamentSwatch *swatch;
        QComboBox *material;
        QLabel *grams;
    };
    void buildRows();
    void showRows();
    void showBodies();
    void pickColour(int slot);
    QJsonObject filamentOf(int slot) const;

    QJsonObject m_map;
    QHash<QString, bool> m_fits; ///< Of the bodies the bed check knows, by ID.
    int m_rowsFor = -1; ///< The number of slots that the rows were built for.
    QGridLayout *m_grid;
    std::vector<Row> m_rows;
    QLabel *m_oneColour, *m_notes;
    QListWidget *m_bodies;
    bool m_showing = false; ///< Shows the map: changes of the controls are no choices then.
};
