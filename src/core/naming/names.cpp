/**
 * @file
 * Making names and finding them again.
 */
#include "core/naming/names.h"

#include "core/eval/key.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <numeric>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace naming {
namespace {

using kernel::Part;

/** Longer lists of parts are replaced by their checksum: names of names would double with every fillet. */
constexpr std::size_t LONGEST = 256;

void tidy(std::vector<std::string> &names) {
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
}

std::string bounded(std::string list) {
    if (list.size() <= LONGEST)
        return list;
    return "~" + eval::text_of(eval::sha256(list)).substr(0, 32);
}

/** Where a part is, as whole ten-thousandths of a millimetre, so that the last digits of a system decide nothing. */
using Place = std::array<long long, 4>;

Place place_of(const kernel::Looks &looks) {
    const auto whole = [](double value) { return std::llround(value * 1e4); };
    return {whole(looks.centre.x), whole(looks.centre.y), whole(looks.centre.z), whole(looks.size)};
}

/** Whether each name belongs to another one of the faces, and no face is left over. */
bool covers(const FaceNames &all, const std::vector<std::uint32_t> &faces, const std::vector<std::string> &names,
            std::vector<bool> &used, std::size_t next = 0) {
    if (next == names.size())
        return true;
    for (std::size_t i = 0; i < faces.size(); ++i) {
        const auto &its = all[faces[i] - 1];
        if (used[i] || !std::binary_search(its.begin(), its.end(), names[next]))
            continue;
        used[i] = true;
        if (covers(all, faces, names, used, next + 1))
            return true;
        used[i] = false;
    }
    return false;
}

} // namespace

std::string region(std::vector<std::string> outline) {
    tidy(outline);
    std::string list;
    for (const auto &id : outline)
        list += (list.empty() ? "" : ",") + id;
    return "region(" + bounded(std::move(list)) + ")";
}

std::string join(std::vector<std::string> faces) {
    std::sort(faces.begin(), faces.end());
    std::string all;
    for (const auto &face : faces)
        all += (all.empty() ? "" : "+") + face;
    return all;
}

std::vector<std::string> split(std::string_view path) {
    std::vector<std::string> parts(1);
    int depth = 0;
    for (const char c : path) {
        depth += c == '(' ? 1 : c == ')' ? -1 : 0;
        if (c == '+' && depth == 0)
            parts.emplace_back();
        else
            parts.back() += c;
    }
    return parts;
}

std::string made_from(std::string_view step, const std::string &parts, std::string_view role) {
    return std::string(step) + "/(" + bounded(parts) + ")/" + std::string(role);
}

bool is_weak(std::string_view path) { return path.find('#') != std::string_view::npos; }

std::vector<std::string> ids_in(std::string_view path) {
    std::vector<std::string> ids(1);
    for (const char c : path)
        if (std::string_view("/+(),").find(c) != std::string_view::npos)
            ids.emplace_back();
        else
            ids.back() += c;
    tidy(ids);
    if (!ids.empty() && ids.front().empty())
        ids.erase(ids.begin());
    return ids;
}

FaceNames follow(const std::vector<std::vector<kernel::From>> &history, const std::vector<const FaceNames *> &operands,
                 const std::function<std::string(const kernel::From &)> &name) {
    FaceNames all(history.size());
    for (std::size_t i = 0; i < history.size(); ++i) {
        for (const auto &from : history[i]) {
            if (from.what == kernel::From::What::face) {
                if (from.operand < operands.size() && from.number >= 1 && from.number <= operands[from.operand]->size()) {
                    const auto &before = (*operands[from.operand])[from.number - 1];
                    all[i].insert(all[i].end(), before.begin(), before.end());
                }
            } else if (name) {
                if (auto made = name(from); !made.empty())
                    all[i].push_back(std::move(made));
            }
        }
        tidy(all[i]);
    }
    return all;
}

FaceNames copied(const FaceNames &names, std::string_view step, std::string_view copy) {
    auto all = names;
    const auto before = std::string(step) + "/" + std::string(copy) + "/";
    for (auto &face : all)
        for (auto &name : face)
            name.insert(0, before);
    return all;
}

kernel::Result<std::size_t> complete(const kernel::Shape &shape, std::string_view step, FaceNames &names) {
    const auto count = kernel::face_count(shape);
    names.resize(count);
    std::vector<std::uint32_t> without;
    for (std::uint32_t i = 1; i <= count; ++i) {
        auto &its = names[i - 1];
        its.erase(std::remove(its.begin(), its.end(), std::string()), its.end());
        tidy(its);
        if (its.empty())
            without.push_back(i);
    }
    if (without.empty())
        return std::size_t{0};
    const auto looks = kernel::looks(shape, Part::face, without);
    if (!looks)
        return looks.failure();
    std::vector<std::size_t> order(without.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(),
              [&](std::size_t a, std::size_t b) { return place_of((*looks)[a]) < place_of((*looks)[b]); });
    for (std::size_t i = 0; i < order.size(); ++i)
        names[without[order[i]] - 1] = {std::string(step) + "/unnamed#" + std::to_string(i + 1)};
    return without.size();
}

kernel::Result<Index> Index::of(const kernel::Shape &shape, std::shared_ptr<const FaceNames> faces) {
    auto anatomy = kernel::anatomy(shape);
    if (!anatomy)
        return anatomy.failure();
    if (anatomy->faces.size() != faces->size())
        return kernel::Failure{kernel::Error::bad_input, "The names belong to another shape."};
    return Index(shape, std::move(faces), std::move(*anatomy));
}

std::uint32_t Index::count(Part part) const {
    return static_cast<std::uint32_t>(part == Part::face   ? anatomy_.faces.size()
                                      : part == Part::edge ? anatomy_.edges.size()
                                                           : anatomy_.corners.size());
}

bool Index::is_seam(std::uint32_t edge) const {
    const auto &is = anatomy_.edges[edge - 1];
    return is.first == is.second || is.second == 0 || is.tip;
}

std::vector<std::uint32_t> Index::faces_of(Part part, std::uint32_t number) const {
    if (number < 1 || number > count(part))
        return {};
    if (part == Part::face)
        return {number};
    if (part == Part::corner)
        return anatomy_.corners[number - 1];
    const auto &edge = anatomy_.edges[number - 1];
    return is_seam(number) ? std::vector<std::uint32_t>{} : std::vector<std::uint32_t>{edge.first, edge.second};
}

std::vector<std::uint32_t> Index::find(Part part, std::string_view path) const {
    const auto names = split(path);
    std::vector<std::uint32_t> found;
    for (std::uint32_t i = 1; i <= count(part); ++i) {
        const auto faces = faces_of(part, i);
        std::vector<bool> used(faces.size());
        if (faces.size() == names.size() && covers(*faces_, faces, names, used))
            found.push_back(i);
    }
    return found;
}

std::string Index::path(Part part, std::uint32_t number) const {
    std::vector<std::string> names;
    for (const auto face : faces_of(part, number))
        names.push_back((*faces_)[face - 1].empty() ? std::string("?#") : (*faces_)[face - 1].front());
    return join(std::move(names));
}

kernel::Result<std::string> Index::full_path(Part part, std::uint32_t number) const {
    auto own = path(part, number);
    if (own.empty())
        return own;
    const auto around = neighbours(part, number);
    std::vector<std::uint32_t> same;
    for (const auto other : find(part, own))
        if (neighbours(part, other) == around)
            same.push_back(other);
    if (same.size() < 2)
        return own;
    const auto looks = kernel::looks(shape_, part, same);
    if (!looks)
        return looks.failure();
    const auto place = std::find(same.begin(), same.end(), number) - same.begin();
    const auto mine = place_of((*looks)[static_cast<std::size_t>(place)]);
    const auto before = std::count_if(looks->begin(), looks->end(), [&](const auto &one) { return place_of(one) < mine; });
    return own + "#" + std::to_string(before + 1);
}

std::vector<std::string> Index::neighbours(Part part, std::uint32_t number) const {
    std::vector<std::uint32_t> faces;
    if (part == Part::corner) {
        faces = faces_of(part, number);
    } else if (part == Part::edge) {
        faces = faces_of(part, number);
        if (!faces.empty())
            for (const auto end : {anatomy_.edges[number - 1].from, anatomy_.edges[number - 1].to})
                if (end != 0)
                    faces.insert(faces.end(), anatomy_.corners[end - 1].begin(), anatomy_.corners[end - 1].end());
    } else if (number >= 1 && number <= anatomy_.faces.size()) {
        for (const auto edge : anatomy_.faces[number - 1])
            for (const auto face : {anatomy_.edges[edge - 1].first, anatomy_.edges[edge - 1].second})
                if (face != 0 && face != number)
                    faces.push_back(face);
    }
    std::vector<std::string> names;
    for (const auto face : faces)
        for (const auto &name : (*faces_)[face - 1])
            if (!is_weak(name))
                names.push_back(name);
    tidy(names);
    return names;
}

} // namespace naming
