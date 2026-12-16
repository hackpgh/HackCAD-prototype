/**
 * @file
 * What the faces, edges and corners of a body are called (R-HIST-004). A name says how a part was made, never where it
 * is or which number the kernel gave it, so the same part has the same name after every rebuild, on every system.
 * Names are stored: a change of a rule needs a new version in scheme.h.
 */
#pragma once

#include "core/kernel/anatomy.h"
#include "core/kernel/history.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace naming {

/** The names of each face of a body, from the first, each list sorted. A face that was merged has several. */
using FaceNames = std::vector<std::vector<std::string>>;

/** The region inside an outline: `region(line-1,line-2)`, whatever the order of the IDs. */
std::string region(std::vector<std::string> outline);

/** Parts in one name, sorted: `a+b`. An edge is called after its two faces, a corner after all that meet there. */
std::string join(std::vector<std::string> faces);

/** The opposite of join(). A + inside brackets belongs to a name. */
std::vector<std::string> split(std::string_view path);

/** Something made from parts of the body before: `fillet-2/(a+b)/round`. */
std::string made_from(std::string_view step, const std::string &parts, std::string_view role);

/** Whether a name stands on a number and so may change: such a part is never found by its name alone. */
bool is_weak(std::string_view path);

/** The IDs in a path, outside and inside brackets. Those of steps say who made the part, and from what. */
std::vector<std::string> ids_in(std::string_view path);

/**
 * The names after an operation: a face that came from faces has their names, and one that was made gets its own.
 * @param operands the names before, in the order of the operands
 * @param name     what a made face is called; an empty answer leaves it without a name
 */
FaceNames follow(const std::vector<std::vector<kernel::From>> &history, const std::vector<const FaceNames *> &operands,
                 const std::function<std::string(const kernel::From &)> &name = {});

/** The names of a copy, each behind the step that copied and the copy: `pattern-9/2,1/extrude-7/line-3/side`. */
FaceNames copied(const FaceNames &names, std::string_view step, std::string_view copy);

/**
 * Gives each face without a name a weak one, `teststep-1/unnamed#1`, numbered by where the faces are.
 * @return how many there were
 */
kernel::Result<std::size_t> complete(const kernel::Shape &shape, std::string_view step, FaceNames &names);

/** All names of a body, and which part has which. */
class Index {
  public:
    static kernel::Result<Index> of(const kernel::Shape &shape, std::shared_ptr<const FaceNames> faces);

    /** The parts with a name. A merged face answers to each of its names. Seams of round faces have none. */
    std::vector<std::uint32_t> find(kernel::Part part, std::string_view path) const;

    /** The name of a part, of a merged face the first; empty for a seam or a number that is not there. */
    std::string path(kernel::Part part, std::uint32_t number) const;

    /** As path(); behind parts that their neighbours do not tell apart stands a number by place: `a+b#2`. */
    kernel::Result<std::string> full_path(kernel::Part part, std::uint32_t number) const;

    /**
     * The sorted names around a part: of a face those beside it, of an edge those of its faces and of the faces at its
     * ends, of a corner those that meet there. Weak names are left out.
     */
    std::vector<std::string> neighbours(kernel::Part part, std::uint32_t number) const;

    std::uint32_t count(kernel::Part part) const;
    bool is_seam(std::uint32_t edge) const;
    const kernel::Shape &shape() const { return shape_; }
    const FaceNames &faces() const { return *faces_; }
    const kernel::Anatomy &anatomy() const { return anatomy_; }

  private:
    Index(kernel::Shape shape, std::shared_ptr<const FaceNames> faces, kernel::Anatomy anatomy)
        : shape_(std::move(shape)), faces_(std::move(faces)), anatomy_(std::move(anatomy)) {}
    std::vector<std::uint32_t> faces_of(kernel::Part part, std::uint32_t number) const;

    kernel::Shape shape_;
    std::shared_ptr<const FaceNames> faces_;
    kernel::Anatomy anatomy_;
};

} // namespace naming
