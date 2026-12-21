/**
 * @file
 * The cache of results.
 */
#include "core/eval/cache.h"

#include <cstddef>
#include <iterator>
#include <list>
#include <mutex>
#include <utility>

namespace eval {
namespace {

/** About how much memory a result takes. */
std::size_t bytes_of(const Kept &result) {
    std::size_t bytes = 512; // the entry, its key and its place
    const auto add_mesh = [&bytes](const kernel::Mesh &mesh) {
        bytes += mesh.points.capacity() * sizeof(kernel::MeshPoint) + mesh.triangles.capacity() * sizeof(kernel::Triangle);
        for (const auto &line : mesh.edges)
            bytes += sizeof line + line.points.capacity() * sizeof(kernel::Vec3);
    };
    if (result.solid) {
        bytes += kernel::bytes_of(result.solid->shape);
        for (const auto &face : result.solid->faces) {
            bytes += sizeof face;
            for (const auto &name : face)
                bytes += sizeof name + name.capacity();
        }
        if (result.solid->mesh)
            add_mesh(*result.solid->mesh);
    }
    if (result.mesh)
        add_mesh(*result.mesh);
    if (result.failure)
        bytes += result.failure->reason.capacity();
    return bytes;
}

} // namespace

Kept Cache::find(const Key &key) {
    const std::scoped_lock guard(lock_);
    const auto found = places_.find(key);
    if (found == places_.end())
        return {};
    entries_.splice(entries_.begin(), entries_, found->second);
    return found->second->result;
}

void Cache::keep(const Key &key, Kept result) {
    const auto bytes = bytes_of(result);
    std::list<Entry> gone; // freed after the lock: the shapes of a large part take a while
    const std::scoped_lock guard(lock_);
    if (bytes > limit_ || places_.contains(key)) // the same key is the same result
        return;
    entries_.push_front({key, std::move(result), bytes});
    places_.emplace(key, entries_.begin());
    size_ += bytes;
    while (size_ > limit_) {
        size_ -= entries_.back().bytes;
        places_.erase(entries_.back().key);
        gone.splice(gone.end(), entries_, std::prev(entries_.end()));
    }
}

std::size_t Cache::size() const {
    const std::scoped_lock guard(lock_);
    return size_;
}

std::size_t Cache::count() const {
    const std::scoped_lock guard(lock_);
    return entries_.size();
}

void Cache::clear() {
    const std::scoped_lock guard(lock_);
    places_.clear();
    entries_.clear();
    size_ = 0;
}

Cache &shared_cache() {
    static Cache cache;
    return cache;
}

} // namespace eval
