/**
 * @file
 * STEP files as bodies and bodies as STEP files (A-XCH-1 K3), and shapes of a project that came from a file. No Open CASCADE here.
 *
 * A STEP file comes from anywhere: every function takes any bytes, and gives a Failure for those that make no shapes. The kernel's STEP
 * modules share state between threads, so one file is read or written at a time; a second call waits.
 */
#pragma once

#include "core/kernel/motion.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace kernel {

/** Hears how much is done, from 0 to 1; true stops the work, which then fails with STEP_STOPPED as soon as the kernel looks. */
using Watch = std::function<bool(double done)>;
/** The reason of a failure that a Watch asked for. */
inline constexpr std::string_view STEP_STOPPED = "The work was stopped.";

/** Gaps up to this wide, in mm, are closed when a file is read (R-XCH-006 C7). */
inline constexpr double REPAIRED_GAP = 0.01;

/** A shape from a file that is one product of it, where the product has its own axes. */
struct StepBody {
    Shape shape;
    std::size_t product = 0; ///< Which product; one with loose surfaces beside its solids has them as a body of their own.
    bool closed = false;     ///< Whether it is made of solids; surfaces that enclose nothing otherwise.
    std::uint32_t faces = 0;
    std::string colour; ///< Such as `#1f6fd6`; empty when the file gives none.
};

/** A body at one of the places where an assembly has it. */
struct StepPlace {
    std::size_t body = 0;
    std::string name; ///< Of this occurrence; empty when the file gives none.
    Motion at;
    std::string colour; ///< Of this occurrence alone; empty when it has the body's.
};

/** What a STEP file holds, in mm. */
struct StepFile {
    std::vector<std::string> products; ///< Their names, each product once; empty where the file gives none.
    std::vector<StepBody> bodies;
    std::vector<StepPlace> places; ///< In the order of the file; every body is there at least once.
    std::uint32_t faces = 0;       ///< All that the file describes.
    std::uint32_t failed = 0;      ///< Those that could not be read.
};

/** The most bodies that a file may put into a project. */
inline constexpr std::size_t MOST_PLACES = 10000;

/** Reads the bytes of a STEP file: AP203, AP214 or AP242, in any unit of length. */
Result<StepFile> read_step(std::string_view bytes, const Watch &watch = {});

/** The form of a STEP file. */
enum class StepForm { ap242, ap214 };

/** A body for a STEP file. */
struct StepOut {
    std::string part, name; ///< The name of the part, and that of the body in it.
    std::string colour;     ///< Such as `#1f6fd6`; empty for none.
    Shape shape;            ///< Where it is in the project.
    std::string source;     ///< Bodies with the same are one part at several places; empty for one that is its own.
    Motion at;              ///< Where `source` puts it.
};

/** The bytes of a STEP file in millimetres: the same for the same bodies. Several become an assembly with the name given. */
Result<std::string> write_step(const std::vector<StepOut> &bodies, const std::string &assembly, StepForm form, const Watch &watch = {});

/** A shape that a project keeps from a file. */
struct KeptShape {
    Shape shape;
    bool closed = false;
};
/**
 * A shape from shape_text(), which need not be closed. Only for a text that is known to be as it was written, as by its SHA-256: the kernel
 * reads these without looking, and a changed one can end the program.
 */
Result<KeptShape> kept_shape(const std::string &text);

} // namespace kernel
