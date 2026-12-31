/**
 * @file
 * The last results of a slow function, so that a view that is asked again for a model that is the same costs nothing.
 */
#pragma once

#include <cstddef>
#include <deque>
#include <memory>
#include <mutex>
#include <utility>

namespace core::electronics {

/** Keeps a few results by key, the oldest goes first. It may be used from several threads. */
template <typename Key, typename Result> class Remembered {
public:
    explicit Remembered(std::size_t most) : m_most(most) {}

    /** Null when it does not have the key. */
    std::shared_ptr<const Result> find(const Key &key) const {
        const std::lock_guard lock(m_guard);
        for (const auto &[known, result] : m_kept)
            if (known == key)
                return result;
        return nullptr;
    }

    void keep(Key key, std::shared_ptr<const Result> result) {
        const std::lock_guard lock(m_guard);
        m_kept.emplace_back(std::move(key), std::move(result));
        if (m_kept.size() > m_most)
            m_kept.pop_front();
    }

private:
    std::size_t m_most;
    mutable std::mutex m_guard;
    std::deque<std::pair<Key, std::shared_ptr<const Result>>> m_kept;
};

} // namespace core::electronics
