/**
 * @file
 * What was computed once, kept under the key of all that it depends on (R-HIST-001 C3, C7).
 */
#pragma once

#include "core/eval/key.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/naming/names.h"

#include <cstddef>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace eval {

/** One copy of a library part in a body: the part itself, or one that a pattern or a mirror made (R-LIB-015). */
struct Copy {
    kernel::Motion at; ///< From the part's own frame to where the copy stands (R-LIB-012 C2).
    std::string by;    ///< The ID of the step that put it there.
    std::string label; ///< Its number in patterns, such as `2,1`, or `2,1.3` for the third copy of that one; empty for the part itself.
};

/** What a step makes. */
struct Solid {
    kernel::Shape shape;
    naming::FaceNames faces = {}; ///< The naming map (R-HIST-004 C9). run() gives a weak name to what a step leaves out.
    double tolerance = 0;         ///< The one the kernel needed, in mm; 0 for its standard one (R-HIST-003 C3).
    std::string check = {};       ///< Why someone should look at it, in plain words; empty when all is certain.
    std::size_t unnamed = 0;      ///< Faces that the step gave no name: a fault of HackCAD, which the log has.
    std::shared_ptr<const kernel::Mesh> mesh = {}; ///< The body itself, of a reference that has only triangles; its shape is then empty.
    /** Of a library part, or a mirror of one: every copy of it. Null for any other body. */
    std::shared_ptr<const std::vector<Copy>> copies = {};
    std::string about = {};       ///< What a panel shows of the step, in JSON (`preview` in the schema has it); empty for most.
};

/** A result: a solid, the triangles of one, or why there is none. Nothing in it changes. */
struct Kept {
    std::shared_ptr<const Solid> solid;
    std::shared_ptr<const kernel::Mesh> mesh;
    std::shared_ptr<const kernel::Failure> failure;
};

/** Results by key, up to a number of bytes; then those go that were not used for the longest time. For any thread. */
class Cache {
  public:
    static constexpr std::size_t LIMIT = std::size_t{512} * 1024 * 1024;

    explicit Cache(std::size_t limit = LIMIT) : limit_(limit) {}

    /** The result with a key, which counts as used now; one with three null pointers when it is not here. */
    Kept find(const Key &key);

    /** Keeps a result. One that is larger than the limit alone is not kept. */
    void keep(const Key &key, Kept result);

    /** About how many bytes the results take: that of meshes is exact, that of shapes an estimate from their parts. */
    std::size_t size() const;
    std::size_t limit() const { return limit_; }
    std::size_t count() const;
    void clear();

  private:
    struct Entry {
        Key key;
        Kept result;
        std::size_t bytes;
    };
    const std::size_t limit_;
    mutable std::mutex lock_;
    std::list<Entry> entries_; ///< The one used last is the first.
    std::map<Key, std::list<Entry>::iterator> places_;
    std::size_t size_ = 0;
};

/** The one of the app. Every project in it shares it: a key says all, whoever asks. */
Cache &shared_cache();

} // namespace eval
