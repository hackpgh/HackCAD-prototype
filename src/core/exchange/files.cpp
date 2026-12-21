#include "core/exchange/files.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace core::exchange {
namespace {

namespace fs = std::filesystem;

/** So much is written between two looks at the progress. */
constexpr std::size_t PIECE = std::size_t{256} * 1024;

/** The files beside their places, which go with it unless they took them. */
class Beside {
  public:
    Beside() = default;
    Beside(const Beside &) = delete;
    Beside &operator=(const Beside &) = delete;
    ~Beside() {
        for (auto place = places_.rbegin(); place != places_.rend(); ++place)
            place->undo();
    }

    /** Writes one beside its place, until it is all there or the progress says stop. */
    std::error_code write(const OutFile &file, disk::Disk &disk, const std::function<bool(double)> &progress, bool &stopped) {
        std::error_code error;
        auto &place = places_.emplace_back();
        place.target = disk::native(file.path);
        // Over a link it is written to where that leads, or the link would become a file.
        if (fs::is_symlink(place.target, error))
            if (const auto there = fs::canonical(place.target, error); !error)
                place.target = there;
        if (fs::exists(place.target, error) && !disk::open(place.target, "r+b", error))
            return error;
        const auto made = beside(place.target);
        auto out = disk::open(made, "wbx", error);
        if (!out)
            return error;
        place.made = made;
        const auto bytes = file.bytes();
        for (std::size_t at = 0; !stopped && !error && at < bytes.size(); at += PIECE) {
            error = disk.write(out.get(), std::string_view(bytes).substr(at, PIECE));
            stopped = !error && progress(static_cast<double>(std::min(at + PIECE, bytes.size())) / static_cast<double>(bytes.size()));
        }
        const auto closed = disk::finish(out);
        return error ? error : closed;
    }

    /** Puts one in its place, and what was there aside. */
    std::error_code put(std::size_t number) {
        auto &place = places_[number];
        std::error_code error;
        if (fs::exists(place.target, error)) {
            const auto aside = beside(place.target);
#ifndef _WIN32
            fs::permissions(place.made, fs::status(place.target).permissions(), error);
#endif
            if (const auto moved = disk::move(place.target, aside))
                return moved;
            place.old = aside;
        }
        if (const auto moved = disk::move(place.made, place.target))
            return moved;
        place.is_there = true;
        return {};
    }

    /** All are in their places: what was there goes. */
    void keep() {
        std::error_code ignored;
        for (const auto &place : places_)
            if (!place.old.empty())
                fs::remove(place.old, ignored);
        places_.clear();
    }

  private:
    struct Place {
        fs::path target, made, old; ///< `old` is what was there, once it is aside.
        bool is_there = false;

        void undo() const {
            std::error_code ignored;
            if (is_there)
                fs::remove(target, ignored);
            else if (!made.empty())
                fs::remove(made, ignored);
            if (!old.empty())
                disk::move(old, target);
        }
    };

    static fs::path beside(const fs::path &target) {
        return target.parent_path() / disk::native("." + disk::utf8(target.filename()) + "." + disk::unique_name() + ".tmp");
    }

    std::vector<Place> places_;
};

} // namespace

WriteEnd write_files(const std::vector<OutFile> &files, disk::Disk &disk, const Progress &progress) {
    Beside beside;
    bool stopped = false;
    for (std::size_t i = 0; i < files.size(); ++i) {
        const auto tell = [&](double done) { return progress && progress(i, done); };
        if (tell(0))
            return {.stopped = true, .refusal = {}, .file = i};
        if (const auto error = beside.write(files[i], disk, tell, stopped))
            return {.stopped = false, .refusal = Refusal{disk::reason(error)}, .file = i};
        if (stopped)
            return {.stopped = true, .refusal = {}, .file = i};
    }
    for (std::size_t i = 0; i < files.size(); ++i)
        if (const auto error = beside.put(i))
            return {.stopped = false, .refusal = Refusal{disk::reason(error)}, .file = i};
    beside.keep();
    return {};
}

} // namespace core::exchange
