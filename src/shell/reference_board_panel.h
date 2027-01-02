/**
 * @file
 * The fields of the tool Reference board in the properties (DLG-ELEC-07).
 */
#pragma once

#include "stocked_panel.h"

#include <QJsonObject>

class MeasureTable;
class QComboBox;
class QPushButton;

/** The panel of a board that people have and measured: its size, its holes, its ports and its tallest parts. */
class ReferenceBoardPanel : public StockedPanel {
    Q_OBJECT
public:
    /** How the holes are given. */
    enum class Holes { none, rectangle, measured };

    ReferenceBoardPanel(Project &project, QWidget *parent);

    /** Starts again with the size of a small board. */
    void reset();
    /** Shows the settings of a board that is there. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);
    /** Adds a port on an edge, `distance` mm from its left or front end. */
    void addPort(const QString &edge, double distance);
    /** Shows what was traced on a photo: `board` of `traced_board_answer`. */
    void fill(const QJsonObject &board);
    /** What the panel says, as the command takes it; empty while a field or a cell cannot be read. */
    QJsonObject arguments() const;
    /** Shows what the view `reference_board_preview` says. */
    void showPreview(const QJsonObject &preview);

    QComboBox &pattern() const { return *m_pattern; }
    MeasureTable &holes() const { return *m_holes; }
    MeasureTable &ports() const { return *m_ports; }

signals:
    /** Somebody wants to trace the board on a photo. */
    void photoWanted();

private:
    void showPattern();

    QComboBox *m_pattern;
    MeasureTable *m_holes, *m_ports;
    QPushButton *m_photo;
    QWidget *m_diameter = nullptr, *m_spacing = nullptr;
};
