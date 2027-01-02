/**
 * @file
 * The blocks of G-code around the cuts, which a machine profile brings along (R-CAM-025): what may be in them, and how they are filled in.
 * Nothing here comes from memory: a command is known when the maker of the controller names it, or when the member says so in the profile.
 */
#pragma once

#include "core/cam/machine.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {

/** The longest line of a file: Grbl takes 80 characters, others less (R-CAM-025 C9). */
inline constexpr std::size_t LONGEST_LINE = 70;

/** A letter and its number, as `G38.2`. */
struct GWord {
    char letter = 0;
    double value = 0;
    std::string text = {}; ///< Without zeros in front: `G1` for `G01`.
};

/** A line of G-code taken apart. */
struct GLine {
    std::vector<GWord> words = {};
    std::string comment = {};
    std::string problem = {}; ///< Why it cannot be read, such as `has a ( without a )`.

    /** The number after a letter; nothing when the line has none. */
    std::optional<double> number(char letter) const;
    /** Whether a command such as `M0` is in it. */
    bool has(std::string_view command) const;
};
GLine read_line(std::string_view line);

/** The lines of a text, without the ends of lines. */
std::vector<std::string> lines_of(std::string_view text);

/** What a block is filled in with; all of it is text that is ready to be written. */
struct Places {
    std::string tool_number = {}, tool_name = {}, spindle_speed = {}, safe_height = {}, program_name = {}, units = {}, wait_time = {};
    std::string probe_depth = {}, probe_feed = {}; ///< Of the block `probe` (probe_file.h): as low as a probing move may go, and how fast.
};

/** The lines of a block, filled in: exactly what the profile says (R-CAM-026 C3). Names are shortened where a line would get too long. */
std::vector<std::string> filled(const Template &dialect, std::string_view block, const Places &places);

/** Whether a block has anything in it. */
bool has_block(const Template &dialect, std::string_view block);

/** The work offset that the start block chooses: `G54` when it says nothing. */
std::string offset_of(const Template &dialect);

/** Whether the controller of a machine knows a command, such as `G2`: by its maker, or because the profile says so. */
bool knows(const Template &dialect, std::string_view command);

/**
 * Whether HackCAD knows what a command does, whoever takes it, so that it can say that it starts no spindle; M3 and M4, which do, are among
 * them and have blocks of their own (R-CAM-025 C11). M13 and M14 start one too, and a command of a member's own may do anything.
 */
bool understands(std::string_view command);

/** Whether a command moves the machine or its zero away from the job, so that only a bit change may have it (R-CAM-024 C14). */
bool only_at_a_change(std::string_view command);

/** Why the template of a machine cannot be used, with its block and line (R-CAM-025 C2 to C4); nothing when it can. */
std::optional<std::string> template_problem(const Machine &machine);

/** The text of a member in plain letters: no line ends, and nothing that starts or ends a comment or that a controller obeys at once (R-CAM-025 C8). */
std::string plain(std::string_view text);

} // namespace core::cam
