/**
 * @file
 * The tree of bodies of the joint solver and the steps that close its loops. Only the files of the solver use it.
 */
#pragma once

#include "core/assembly/solver_pose.h"

#include <Eigen/Core>
#include <Eigen/SparseCore>

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace assembly::solver::detail {

constexpr double CLOSED = 1e-10;     ///< mm: a loop is closed, no more steps.
constexpr double HELD = 2e-4;        ///< mm: a loop that no step brings closer counts as closed; R-ASM-004 C2 asks for 0.001.
constexpr double LARGEST_TURN = 0.1; ///< Radians in one step, so that a mechanism stays on its side.
constexpr int MOST_STEPS = 400;

/** One free movement of the tree. */
struct Freedom {
    std::size_t link = 0, number = 0;
    bool turns = false;
};

struct Row {
    std::vector<std::pair<Index, double>> entries;
    double wanted = 0; ///< What the entries times the step should be.
};

class System {
  public:
    explicit System(const Assembly &assembly);

    const std::vector<std::size_t> &closing() const { return closing_; }
    std::size_t root(std::size_t body) const { return root_[body]; }

    /** Closes the loops within the limits, with the drives held at their values. False, and nothing changed, when that fails. */
    bool close(const std::vector<Drive> &held = {});

    /** The same, trying again from a little beside where it stands: a mechanism that is stretched out has no step of its own. */
    bool close_from_beside();

    void pull(const std::vector<Pull> &pulls);

    /** False when a drive did not get to its value. */
    bool drive(const std::vector<Drive> &drives);

    /** The limit that the first of the drives that cannot get to its value ends at; nothing when no limit is before one. */
    std::optional<Stop> end(const std::vector<Drive> &drives) const;

    Solved result();

    /** The rows of the loops, for each closing link those that it holds, one below the other; without those of the ratios. */
    Eigen::MatrixXd loops(const std::vector<std::size_t> &links) const;
    /** The rows of all closing links, of the ratios and of the rules. */
    std::vector<Row> held_rows() const;
    /** The free movements between a body and its root, with what each does to the body. */
    std::vector<std::pair<Index, Twist>> before(std::size_t body) const;
    const Pose &at(std::size_t body) const { return at_[body]; }
    double size() const { return size_; }
    std::size_t count() const { return free_.size(); }

  private:
    /** Makes the tree: fastened joints first, so that a joint beside one is what closes a loop, then the others as they are listed. */
    void grow();

    std::size_t other(std::size_t link, std::size_t body) const;

    /** Puts every body where the values have it, and measures the values of the links that close loops. */
    void place(bool measure = true);

    /** From the frame of the moving body to that of the still one. */
    Pose between(std::size_t i) const;

    /** How the moving body of a link moves against the still one with each free movement, in the project. */
    std::array<Twist, 3> twists(std::size_t i) const;

    /** Every free movement between a body and the one that its tree starts with, with what the body does; turns as mm at size_. */
    template <typename Visit> void for_each_before(std::size_t body, const Visit &visit) const;

    /** How the moving body of a link that closes a loop moves against the still one. What both do with a movement cancels out. */
    std::vector<std::pair<Index, Twist>> against(std::size_t i) const;

    void add_loop(std::size_t i, std::vector<Row> &rows) const;

    /** How far a ratio is off, in the mm of its row, and the row that brings it back. */
    double off(const Ratio &ratio) const;
    Row row_of(const Ratio &ratio) const;
    /** What the row of a ratio is divided by, so that neither side counts more than its way in mm. */
    double weight(const Ratio &ratio) const;
    /** The change of the driven side for one of the driver, both as mm. */
    double per(const Ratio &ratio) const;

    /** How far an equation of a rule is off, turns as mm at size_, and the row that brings it back. */
    double off(const Equation &equation) const;
    Row row_of(const Equation &equation) const;

    Eigen::MatrixXd matrix(const std::vector<Row> &rows) const;

    /** How a value of a link changes, turns as mm at size_. */
    Row row_of(std::size_t i, std::size_t number) const;

    double scale(std::size_t link, std::size_t number) const { return turns(assembly_.links[link].type, number) ? size_ : 1; }
    double unit(std::size_t link, std::size_t number) const { return turns(assembly_.links[link].type, number) ? DEGREE : 1; }
    double value(const Way &way) const { return values_[way.link][static_cast<Index>(way.freedom)] / unit(way.link, way.freedom); }
    double value(const Drive &drive) const { return value(Way{drive.link, drive.freedom}); }

    /** What a drive aims at: its value, or the first limit before it of all that goes with it. */
    struct Aim {
        double value = 0;
        std::optional<Stop> stop = {};
    };
    Aim aim(const Drive &drive) const;
    /** The largest step of a drive in which nothing in a loop goes too far, in its own unit. */
    double longest(const Drive &drive) const;

    /** How far the loops are open, values are outside their limits, and drives are from theirs, in mm: the largest. */
    double error(const std::vector<Drive> &held) const;

    /** What takes a value back into its limits after a change, in mm; 0 when it is within them. */
    double outside(std::size_t i, std::size_t number, double change) const;

    double distance(const std::vector<Pull> &pulls) const;

    /** Whether a turn went further than a few steps would: then the loops closed on another side. */
    bool leapt(const std::vector<Inner> &before) const;

    /** Changes the values of the tree, no turn that swings a pulled body or a loop round by more than one step. True when that cut it short. */
    bool move(const VectorXd &change);

    /**
     * The least change that closes the loops to first order and keeps the limits and the drives, and draws the pulled points as far
     * as it may. A limit that would be passed counts as an equation, until its force would draw instead of hold.
     */
    std::optional<VectorXd> solve(const std::vector<Drive> &held, const std::vector<Pull> &pulls, double damping) const;

    void add_pull(const Pull &pull, Index first, std::vector<Eigen::Triplet<double>> &matrix, VectorXd &force, std::vector<Row> &rows) const;

    /** The minimum of half d A d - force d with rows d = wanted, and after d the multipliers of the rows. */
    static std::optional<VectorXd> least(const std::vector<Eigen::Triplet<double>> &matrix, const VectorXd &force, const std::vector<Row> &rows);

    const Assembly &assembly_;
    std::vector<Pose> at_, still_, moving_; ///< moving_ from the body to its frame.
    std::vector<Inner> values_;
    std::vector<std::size_t> order_, before_, root_; ///< Of bodies: from the roots on; the link to the one before; the root.
    std::vector<std::size_t> closing_, first_free_;  ///< Links that close a loop; the first free movement of each link.
    std::vector<Freedom> free_;
    std::vector<bool> in_loop_, swings_; ///< Of each of free_: whether a loop depends on it; the same, or a pulled body.
    double size_ = 10; ///< mm: how much way a turn of one radian counts as.
};

} // namespace assembly::solver::detail
