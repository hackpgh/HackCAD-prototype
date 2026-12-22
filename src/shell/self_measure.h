/**
 * @file
 * The app measuring itself: `HackCAD --measure-startup` (R-APP-911 C2) and `HackCAD --measure-orbit` (R-APP-912 TC-M1,
 * R-APP-024 TC-M1). Each opens an empty document of its own, with settings and recovery data in a temporary folder, prints
 * one line of JSON and quits.
 */
#pragma once

#include <optional>
#include <string_view>

namespace self_measure {

inline constexpr std::string_view STARTUP = "--measure-startup";
inline constexpr std::string_view ORBIT = "--measure-orbit";

/** How long ago this process started, in milliseconds, as the system recorded it; nothing when it does not say. */
std::optional<double> processAge();

/**
 * Runs a measurement when the first argument asks for one; nothing otherwise. `--measure-orbit` may be followed by the
 * number of triangles, 500,000 when it is not.
 * @return the exit code: 0 when it measured, 1 when it could not (no graphics, or no frame within a minute).
 */
std::optional<int> run(int argc, char *argv[]);

} // namespace self_measure
