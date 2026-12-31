// Jobs on their way to files, and what a controller would make of those files, compared with the paths (R-CAM-023 to R-CAM-027).
#pragma once

#include "interpreter.h"
#include "simulated.h"

#include "core/cam/grip.h"
#include "core/cam/job_key.h"
#include "core/cam/post.h"
#include "core/cam/run_time.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace cam_work {

/** A machine whose spindle the file starts, and whose bits a sensor measures. */
inline cam::Machine started() {
    auto machine = known_machine();
    machine.control = "gcode";
    machine.z_remeasure = "bitsetter";
    machine.bitsetter = true;
    machine.bitsetter_start = "controller";
    machine.dialect.blocks["bit_change"] = "M0 (TEST CHANGE T{tool_number})";
    return machine;
}

/** What a simulation of the job as it is now proves. */
inline cam::Proof prove(const core::Model &model, const cam::Job &job, const cam::Machine &machine, double cell = 0.5) {
    const auto planned = cam::program_of(model, job, &machine);
    if (!planned.program)
        return {};
    cam::Proof proof;
    proof.key = cam::key_of(model, job, &machine, &cam::never_stop);
    proof.fingerprint = cam::fingerprint_of(proof.key, *planned.program);
    const auto result = cam::simulate(*planned.program, {.cell = cell});
    proof.outcome = result.outcome;
    proof.findings = result.findings;
    proof.unknown = result.unknown;
    if (result.playback)
        proof.playback = *result.playback;
    return proof;
}

/** A job that somebody posts. */
struct Post : Simulated {
    cam::Machine machine = known_machine();
    cam::Proof proof;

    explicit Post(const std::vector<std::string> &steps, Lies lies = {}) : Simulated(steps, lies) {}

    /** Confirms what holds the blank in every setup, and simulates. */
    void ready(double cell = 0.5) {
        work.machine = {machine.id, machine.name};
        hold();
        proof = prove(*document().snapshot(), work, machine, cell);
    }
    void hold() {
        const auto model = document().snapshot();
        const auto left = cam::blanks_of(*model, work, cam::place(*model, work.body, work.blank), &cam::never_stop);
        for (std::size_t i = 0; i < work.setups.size(); ++i)
            work.setups[i].holding.confirmed = cam::grip_of(*model, work, i, left[i]).key;
    }
    cam::Posting post(bool dry_run = false, const std::function<void(std::string &)> &damage = {}) {
        return cam::post(*document().snapshot(), work, {machine}, &proof, {.written = {.project = "Router table", .date = "2026-12-31", .version = "0.1"}, .dry_run = dry_run}, &cam::never_stop, damage);
    }
};

inline std::string reasons_of(const cam::Posting &posting) {
    std::string all;
    for (const auto &one : posting.reasons)
        all += one.code + ": " + one.text + "\n";
    return all;
}
inline bool has(const cam::Posting &posting, const std::string &code, const std::string &words = {}) {
    return std::ranges::any_of(posting.reasons, [&](const cam::Reason &one) { return one.code == code && one.text.find(words) != std::string::npos; });
}
/** Refused, with a reason, and without anything that could be run. */
inline void expect_refused(const cam::Posting &posting, const std::string &code, const std::string &words = {}) {
    EXPECT_TRUE(has(posting, code, words)) << "wanted " << code << ": " << words << "\ngot " << reasons_of(posting);
    EXPECT_TRUE(posting.files.empty());
}

/** The heights of a setup, worked out here and not by the program under test. */
struct Heights {
    double top = -1e300, safe = 0, lowest = 1e300, raise = 0;
};
inline Heights heights_of(const cam::Program &program, std::size_t setup, bool dry_run) {
    Heights result;
    const auto &one = program.setups[setup];
    for (const auto &corner : {program.blank.low, program.blank.high})
        result.top = std::max(result.top, one.frame.in_machine(corner).z);
    result.safe = result.top;
    for (const auto &obstacle : one.obstacles)
        result.safe = std::max(result.safe, obstacle.box.high.z);
    result.safe += 10;
    for (const auto &operation : one.operations)
        for (const auto &path : operation.path.paths)
            for (const auto &move : path->moves)
                result.lowest = std::min(result.lowest, move.z);
    result.raise = dry_run ? result.safe - result.lowest : 0;
    return result;
}

/** A straight or round way that a path wants, in the coordinates of the setup. */
struct Way {
    interpreter::Motion motion;
    bool cuts = true;       ///< Otherwise a rapid straight down, whose last part the file does at a feed.
    double feed = 0, plunge = 0, speed = 0;
    std::size_t operation = 0;
};

inline std::vector<Way> ways_of(const cam::PlannedSetup &setup) {
    std::vector<Way> result;
    for (std::size_t i = 0; i < setup.operations.size(); ++i) {
        const auto &operation = setup.operations[i];
        for (const auto &path : operation.path.paths) {
            std::optional<interpreter::Place> from;
            for (const auto &move : path->moves) {
                const interpreter::Place to{move.to.x, move.to.y, move.z};
                if (from) {
                    const bool rapid = move.motion == cam::Motion::rapid;
                    const auto kind = rapid ? interpreter::Motion::Kind::rapid : move.sweep == 0 ? interpreter::Motion::Kind::line : interpreter::Motion::Kind::arc;
                    const bool down = std::hypot(to.x - from->x, to.y - from->y) < 1e-9 && to.z < from->z;
                    const auto &numbers = operation.path.numbers;
                    if (!rapid || down)
                        result.push_back({.motion = {.kind = kind, .from = *from, .to = to, .centre_x = move.centre.x, .centre_y = move.centre.y, .counterclockwise = move.sweep > 0}, .cuts = !rapid, .feed = numbers.feed.value_or(0), .plunge = numbers.plunge.value_or(0), .speed = std::round(numbers.speed), .operation = i});
                }
                from = to;
            }
        }
    }
    return result;
}

/** How far a place is from a straight line between two others. */
inline double beside(const interpreter::Place &a, const interpreter::Place &b, const interpreter::Place &at) {
    const double x = b.x - a.x, y = b.y - a.y, z = b.z - a.z, square = x * x + y * y + z * z;
    const double part = square > 0 ? std::clamp(((at.x - a.x) * x + (at.y - a.y) * y + (at.z - a.z) * z) / square, 0.0, 1.0) : 0;
    return std::hypot(at.x - a.x - x * part, at.y - a.y - y * part, at.z - a.z - z * part);
}

/** Short straight pieces of ways, each with the number of its way. */
struct Pieces {
    std::vector<std::pair<interpreter::Place, interpreter::Place>> all;
    std::vector<std::size_t> way;
    void add(const interpreter::Motion &motion, std::size_t number) {
        int count = 1;
        if (motion.kind == interpreter::Motion::Kind::arc) {
            // So short that no piece is more than 0.001 mm beside its arc.
            const double radius = std::hypot(motion.from.x - motion.centre_x, motion.from.y - motion.centre_y);
            count = 8 + static_cast<int>(std::ceil(2 * std::numbers::pi / (2 * std::acos(1 - std::min(1.0, 0.001 / std::max(radius, 0.001))))));
        }
        for (int i = 0; i < count; ++i) {
            all.emplace_back(motion.at(static_cast<double>(i) / count), motion.at(static_cast<double>(i + 1) / count));
            way.push_back(number);
        }
    }
};

/**
 * Whether one line of ways runs along another one, in the same order; says where it does not.
 * @param matched gets for each piece of the first the way of the second that it was found on
 */
inline std::string along(const Pieces &one, const Pieces &other, double off, std::vector<std::size_t> *matched = nullptr) {
    std::size_t at = 0;
    for (std::size_t i = 0; i < one.all.size(); ++i) {
        const auto &[a, b] = one.all[i];
        const double length = std::hypot(b.x - a.x, b.y - a.y, b.z - a.z);
        const int count = std::max(1, static_cast<int>(length / 0.5));
        // The middle of each part: at an end two ways meet, and either is right.
        for (int j = 0; j < count && length > 2 * off; ++j) {
            const double part = (j + 0.5) / count;
            const interpreter::Place here{a.x + (b.x - a.x) * part, a.y + (b.y - a.y) * part, a.z + (b.z - a.z) * part};
            auto next = at;
            while (next < other.all.size() && beside(other.all[next].first, other.all[next].second, here) > off)
                ++next;
            if (next == other.all.size())
                return "nothing at " + std::to_string(here.x) + ", " + std::to_string(here.y) + ", " + std::to_string(here.z) + " after piece " + std::to_string(at) + " of " + std::to_string(other.all.size());
            at = next;
        }
        if (matched)
            matched->push_back(other.way[std::min(at, other.way.size() - 1)]);
    }
    return {};
}

/** What the files of a posting were compared with, and how much. */
struct Compared {
    int files = 0, cuts = 0, arcs = 0, changes = 0;
};

/** Reads one file as a controller does; what is wrong with it is a failure of the test. */
inline interpreter::Reading run_file(const cam::PostFile &file, const cam::Program &program, const cam::Machine &machine, std::size_t setup, bool dry_run) {
    const auto heights = heights_of(program, setup, dry_run);
    interpreter::Rules rules{.safe = heights.safe + heights.raise, .over = heights.top + 2 + heights.raise, .turns = !dry_run, .by_hand = machine.control != "gcode", .low = heights.lowest + heights.raise, .high = heights.safe + heights.raise};
    for (std::size_t i = 0; i < 3; ++i)
        rules.factors[i] = machine.axes[i].direction * machine.axes[i].scale;
    auto result = interpreter::read(file.text, rules);
    EXPECT_TRUE(result.faults.empty()) << file.name << "\n" << result.all();
    EXPECT_FALSE(result.motions.empty());
    if (result.first)
        EXPECT_NEAR(result.first->z, rules.safe, 0.003) << "the first movement is up to the safe height";
    return result;
}

/** Reads every file and compares it with the paths of the job, both ways, and with the moves that the simulation shows. */
inline Compared expect_same_moves(const cam::Posting &posting, const cam::Program &program, const cam::Machine &machine, bool dry_run) {
    Compared done;
    EXPECT_EQ(reasons_of(posting), "");
    const auto shown = cam::simulate(program, {.cell = 1});
    // In a file each number is rounded, and a circle is pieces when the scales differ.
    const double off = (machine.units == "in" ? 0.006 : 0.004) + (machine.axes[0].scale != machine.axes[1].scale ? 0.005 : 0);
    for (std::size_t i = 0; i < program.setups.size(); ++i) {
        const auto &setup = program.setups[i];
        const auto heights = heights_of(program, i, dry_run);
        const auto ways = ways_of(setup);
        Pieces wanted, wanted_cuts, cut, simulated, all;
        for (std::size_t j = 0; j < ways.size(); ++j) {
            wanted.add(ways[j].motion, j);
            if (ways[j].cuts)
                wanted_cuts.add(ways[j].motion, j);
        }
        std::vector<interpreter::Motion> cuts;
        for (const auto &file : posting.files) {
            if (file.setup != setup.id)
                continue;
            ++done.files;
            auto read = run_file(file, program, machine, i, dry_run);
            done.changes += read.motions.empty() ? 0 : read.motions.back().bit;
            for (auto motion : read.motions) {
                motion.from.z -= heights.raise;
                motion.to.z -= heights.raise;
                all.add(motion, 0);
                if (motion.kind == interpreter::Motion::Kind::rapid)
                    continue;
                cut.add(motion, cuts.size());
                cuts.push_back(motion);
                done.arcs += motion.kind == interpreter::Motion::Kind::arc;
            }
        }
        // The free space that the setup sheet asks for holds every move and the blank (R-CAM-028 C2).
        const auto &room = posting.room.at(i);
        EXPECT_EQ(room.setup, setup.id);
        const auto expect_inside = [&](const interpreter::Place &at) {
            EXPECT_TRUE(at.x <= room.right + 0.01 && -at.x <= room.left + 0.01 && at.y <= room.back + 0.01 && -at.y <= room.front + 0.01) << at.x << ", " << at.y << " is not in the free space";
            EXPECT_TRUE(at.z + heights.raise <= room.up + 0.01 && -(at.z + heights.raise) <= room.down + 0.01) << at.z << " is not in the free space";
        };
        for (const auto &[from, to] : all.all) {
            expect_inside(from);
            expect_inside(to);
        }
        for (const auto &corner : {program.blank.low, program.blank.high}) {
            const auto at = setup.frame.in_machine(corner);
            EXPECT_TRUE(at.x <= room.right + 0.01 && -at.x <= room.left + 0.01 && at.y <= room.back + 0.01 && -at.y <= room.front + 0.01);
        }
        done.cuts += static_cast<int>(cuts.size());
        std::vector<std::size_t> found;
        EXPECT_EQ(along(cut, wanted, off, &found), "") << "the file cuts where no path goes, in setup " << setup.name;
        EXPECT_EQ(along(wanted_cuts, cut, off), "") << "the file leaves out something of a path, in setup " << setup.name;
        for (const auto &step : shown.steps) {
            if (step.setup != i)
                continue;
            const auto &move = step.move;
            simulated.add({.kind = move.motion == cam::Motion::rapid ? interpreter::Motion::Kind::rapid : move.sweep == 0 ? interpreter::Motion::Kind::line : interpreter::Motion::Kind::arc, .from = {step.from.x, step.from.y, step.from_z}, .to = {move.to.x, move.to.y, move.z}, .centre_x = move.centre.x, .centre_y = move.centre.y, .counterclockwise = move.sweep > 0}, 0);
        }
        EXPECT_FALSE(simulated.all.empty());
        // Between two setups, files or bits the simulation goes straight on in the safe height, where the file comes from somewhere else.
        Pieces low;
        for (std::size_t j = 0; j < all.all.size(); ++j)
            if (std::min(all.all[j].first.z, all.all[j].second.z) < heights.safe - 0.01) {
                low.all.push_back(all.all[j]);
                low.way.push_back(0);
            }
        EXPECT_EQ(along(low, simulated, off), "") << "the file goes where the simulation did not, in setup " << setup.name;
        if (found.size() != cut.all.size())
            continue;
        for (std::size_t j = 0; j < found.size(); ++j) {
            const auto &way = ways[found[j]];
            const auto &motion = cuts[cut.way[j]];
            const double sideways = std::hypot(motion.to.x - motion.from.x, motion.to.y - motion.from.y);
            const double most = sideways < 1e-3 && motion.to.z < motion.from.z ? way.plunge : std::max(way.feed, way.plunge);
            EXPECT_LE(motion.feed, most + 1e-6) << "faster than planned";
            EXPECT_GT(motion.feed, 0);
            if (!dry_run)
                EXPECT_EQ(motion.speed, way.speed) << "the spindle turns at another speed";
        }
    }
    return done;
}

} // namespace cam_work
