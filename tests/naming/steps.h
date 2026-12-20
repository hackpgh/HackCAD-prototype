// Steps that HackCAD does not have yet, for the tests of names: each does what the feature of a later issue will do with
// the same functions of the kernel, and names its faces by the table of R-HIST-004. When a feature comes, its step
// takes the place of the one here, and the tests and the corpus stay.
#pragma once

#include "core/eval/evaluator.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace steps {

/** The steps of HackCAD, and these:
 *  - `outline` (#29): an outline drawn at a height `z` and extruded by `height`; `how` is new, join or cut
 *  - `hole` (#42): a round hole from a point down
 *  - `fillet` and `chamfer` (#40): on the edges that it picks
 *  - `pattern` (#43): `nx` by `ny` copies; the body itself is copy 1,1 and keeps its names
 *  - `user`: changes nothing and stands for whatever picks faces, edges or corners, as a sketch on a face
 *  - `teststep`: cuts a corner off and gives the new face no name, as a faulty step would
 *  The revolve, sweep and loft of HackCAD are made here as their read functions make them from a sketch. */
const eval::Registry &types();

/** The types above that stand for a feature, so that the corpus must cover them. */
std::vector<std::string> features();

/** A point of an outline, and the ID of the piece that begins there. `bulge` is where an arc passes through. */
struct Corner {
    std::string id;
    double x, y;
    std::vector<double> bulge = {};
};

/** An outline as the text that the step reads. A circle has one corner, its centre, and its radius as the bulge. */
std::string drawn(const std::vector<Corner> &corners);

/** line-1 to line-4 round a rectangle, from its lower left corner. */
std::vector<Corner> rectangle(double x, double y, double width, double depth);
/** The same with corners of a radius: line-1, arc-1, line-2, arc-2 and so on. */
std::vector<Corner> rounded(double x, double y, double width, double depth, double radius);
std::vector<Corner> circle(double x, double y, double radius);

/** An outline step. The region keeps the name that it has here when an outline is drawn anew in part. */
eval::Step outline(int number, const std::vector<Corner> &corners, double z, double height, const std::string &how = "new",
                   const std::vector<std::vector<Corner>> &holes = {});
eval::Step hole(int number, double x, double y, double top, double radius, double depth);
eval::Step pattern(int number, double nx, double ny, double dx, double dy);
eval::Step picking(const std::string &type, int number, std::vector<naming::Reference> picks, double size = 0);

/** HackCAD's revolve (#30) of a closed outline on the front plane, whose Y axis is the Z axis of the model, about that axis. */
eval::Step revolve(int number, const std::vector<Corner> &corners, double angle, const std::string &how = "new_body");
/** HackCAD's sweep (#30) of a circle along an open path on the top plane at `z`: the last corner is where it ends. */
eval::Step sweep(int number, double diameter, const std::vector<Corner> &path, double z, const std::string &how = "new_body");
/** HackCAD's loft (#30) through closed outlines, each on the top plane at its height. */
eval::Step loft(int number, const std::vector<std::pair<std::vector<Corner>, double>> &profiles, const std::string &how = "new_body");

/** HackCAD's edge profile (#47) of a closed outline run round edges of `extrude-1`, named by their paths. */
eval::Step edge_profile(int number, const std::vector<Corner> &corners, const std::vector<std::string> &edges, const std::string &how = "cut");

naming::Reference face(const std::string &path, naming::Takes takes = naming::Takes::plane);
naming::Reference edge(const std::string &a, const std::string &b, naming::Takes takes = naming::Takes::several);
naming::Reference corner(const std::string &a, const std::string &b, const std::string &c);

/** `extrude-1/region(line-1,...)` of a rectangle. */
std::string cap(const std::string &step, const char *end);

/** Computes steps as one body. */
eval::BodyReport build(const std::vector<eval::Step> &all, eval::Cache &cache, bool renew = false,
                       const naming::Resolver &resolve = &naming::resolve);
/** The names of the parts of a body. */
naming::Index index_of(const eval::BodyReport &body);

/** Stores what the picks look like now, as a document does after a complete rebuild (R-HIST-005 C11). */
void note(std::vector<eval::Step> &all, const eval::BodyReport &rebuilt);

/** Numbers parts in another order as long as it lives. */
class Reordered {
  public:
    explicit Reordered(kernel::Order order) { kernel::set_order(order); }
    ~Reordered() { kernel::set_order(kernel::Order::kernel); }
    Reordered(const Reordered &) = delete;
    Reordered &operator=(const Reordered &) = delete;
};

} // namespace steps
