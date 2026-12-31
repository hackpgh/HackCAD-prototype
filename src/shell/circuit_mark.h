/**
 * @file
 * What is chosen of a circuit, which every view of it lights (UXR-ELEC-001), and which views there are (R-ELEC-014).
 */
#pragma once

#include <QString>
#include <QStringList>

/** The three views of the one circuit. */
enum class CircuitView { Board, Breadboard, Schematic };

/** A part, a net or a connection that is chosen in one of the views, or nothing. */
struct CircuitMark {
    QString part = {};     ///< Its designator, "R1"; empty when a net or a connection is chosen.
    QString net = {};      ///< The ID of the net; empty when a part is chosen.
    QStringList pins = {}; ///< The ends of a chosen connection, "R1.1".
    QStringList parts = {}; ///< What the views light: the part, or every part with a pin on the net.

    bool isEmpty() const { return part.isEmpty() && net.isEmpty(); }
    bool operator==(const CircuitMark &) const = default;
};
