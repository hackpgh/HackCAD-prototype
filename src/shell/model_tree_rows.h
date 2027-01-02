/**
 * @file
 * What the rows of the model tree carry, and its columns: for the files that ModelTree is written in.
 */
#pragma once

#include <QLatin1String>
#include <Qt>

namespace tree_rows {

inline constexpr int FEATURE = Qt::UserRole;  ///< The ID of the feature in its row.
inline constexpr int TYPE = Qt::UserRole + 1; ///< What it is.
inline constexpr int PART = Qt::UserRole + 2; ///< The part that it is in.
inline constexpr int CHIP = 1;                ///< The column of the mode chip, beside the names.
inline constexpr int PROCESS = 2;             ///< The column of the chip with the process, at the end.
inline constexpr QLatin1String NETLIST{"netlist"}; ///< The row of the circuit.
inline constexpr QLatin1String LAYOUT{"layout"};   ///< The row of one of its boards.
inline constexpr QLatin1String CIRCUIT_CABLE{"circuit_cable"}; ///< The row of a cable, or of the cable chain that it is in.
inline constexpr QLatin1String CIRCUIT_PART{"circuit_part"}; ///< The row of one of its parts.
inline constexpr int NAME = Qt::UserRole + 3; ///< The name of a step, without what the tree adds to it.

} // namespace tree_rows
