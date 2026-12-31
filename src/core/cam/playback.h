/**
 * @file
 * The blank at every moment of a job, for the picture (R-CAM-021): larger cells than those that the moves are checked with, and the
 * whole state again every so often, so that any moment is there at once.
 */
#pragma once

#include "core/cam/run_time.h"
#include "core/cam/stock_field.h"

#include <cstddef>
#include <vector>

namespace core::cam {

/** The blank before anything is cut, in cells of a size. */
Stock blank_of(const Program &program, double cell);

/** A job at a moment. */
struct Moment {
    std::size_t step = 0;     ///< The move that is under way, or was the last one.
    double part = 0;          ///< How much of it is done, from 0 to 1.
    cutting::Point at = {};   ///< The tip of the bit in the coordinates of its setup,
    double z = 0;
    kernel::Vec3 tip = {};    ///< and in the model.
    bool changing = false;    ///< The machine stands still for another bit.
    Stock stock = {};
};

class Playback {
  public:
    /** @param cells how many of them there may be at the most */
    Playback(const Program &program, const std::vector<Step> &steps, std::size_t cells = 600'000);

    /** Takes in the next step; every one has to come, in turn. */
    void add(std::size_t step);
    /** No step comes any more. */
    void finish();
    /** The job so many seconds after its start; only one thread may ask. */
    Moment at(double seconds);
    /** How long all of it takes, in seconds. */
    double length() const { return steps_.empty() ? 0 : steps_.back().end; }
    const std::vector<Step> &steps() const { return steps_; }
    /** About how many bytes it takes. */
    std::size_t room() const { return room_; }

  private:
    struct Kept {
        std::size_t next = 0; ///< The first step that is not in it.
        Stock stock;
    };
    struct Tool {
        std::size_t setup = 0, operation = 0;
        Lying lying;
        BitShape bit;
    };
    const Tool &tool(const Step &step) const;
    /** Cuts a part of a step, and says about how many cells it looked at. */
    double cut(Stock &stock, const Step &step, double part) const;

    std::vector<Step> steps_;
    std::vector<Tool> tools_;
    std::vector<Kept> kept_;
    Stock now_;
    Kept last_; ///< What was asked for last, for the next moment is most often right after it.
    double looked_ = 0;
    std::size_t room_ = 0;
};

} // namespace core::cam
