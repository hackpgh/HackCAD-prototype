/**
 * @file
 * The 3MF side of mesh_file.h: a zip archive with a model as XML. Only what gives the triangles is read.
 */
#include "core/exchange/mesh_file.h"

#include "core/zip.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::exchange {
namespace {

/** Rows of a matrix and a shift, as the format has them: a point is a row in front of it. */
using Matrix = std::array<double, 12>;
constexpr Matrix UNCHANGED{1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};

/** First one, then the other. */
Matrix then(const Matrix &first, const Matrix &second) {
    Matrix result{};
    for (std::size_t row = 0; row < 4; ++row)
        for (std::size_t column = 0; column < 3; ++column) {
            double sum = row == 3 ? second[9 + column] : 0;
            for (std::size_t k = 0; k < 3; ++k)
                sum += first[3 * row + k] * second[3 * k + column];
            result[3 * row + column] = sum;
        }
    return result;
}

/** An object at a place. */
struct Use {
    std::string file; ///< The model file it is in, with a slash in front.
    std::string object;
    Matrix at = UNCHANGED;
};

struct Object {
    std::vector<std::array<float, 3>> points;
    std::vector<std::array<std::uint32_t, 3>> triangles;
    std::vector<Use> parts;
};

/** A model file of the archive. */
struct Model {
    double unit = 1;
    std::map<std::string, Object, std::less<>> objects;
    std::vector<Use> build;
};

constexpr const char *DAMAGED = "Its text is damaged.";

/** Goes through the tags of an XML text. Entities stay as they are, and nothing outside the text is ever read. */
class Tags {
  public:
    explicit Tags(std::string_view text) : rest_(text), size_(text.size()) {}

    /** Steps to the next tag that opens or closes an element; false at the end, or at damage. */
    bool next() {
        while (true) {
            const auto start = rest_.find('<');
            if (start == std::string_view::npos)
                return false;
            rest_.remove_prefix(start);
            const auto over = [&](std::string_view from, std::string_view to) {
                if (!rest_.starts_with(from))
                    return false;
                const auto end = rest_.find(to, from.size());
                rest_.remove_prefix(end == std::string_view::npos ? rest_.size() : end + to.size());
                return true;
            };
            if (!over("<!--", "-->") && !over("<![CDATA[", "]]>") && !over("<?", "?>") && !over("<!", ">"))
                break;
        }
        std::size_t end = 1;
        for (char quote = 0; end < rest_.size() && (quote || rest_[end] != '>'); ++end)
            if (quote)
                quote = rest_[end] == quote ? '\0' : quote;
            else if (rest_[end] == '"' || rest_[end] == '\'')
                quote = rest_[end];
        if (end >= rest_.size()) {
            damaged_ = true;
            return false;
        }
        tag_ = rest_.substr(1, end - 1);
        rest_.remove_prefix(end + 1);
        closes_ = tag_.starts_with('/');
        if (closes_)
            tag_.remove_prefix(1);
        const auto length = tag_.find_first_of(" \t\r\n/");
        name_ = without_prefix(tag_.substr(0, length));
        tag_.remove_prefix(length == std::string_view::npos ? tag_.size() : length);
        return true;
    }
    /** Without the prefix of its namespace. */
    std::string_view name() const { return name_; }
    bool closes() const { return closes_; }
    bool damaged() const { return damaged_; }
    double done() const { return 1 - static_cast<double>(rest_.size()) / static_cast<double>(std::max<std::size_t>(size_, 1)); }

    /** The value of an attribute, whatever its prefix; empty when it is not there. */
    std::string_view value(std::string_view wanted) const {
        auto rest = tag_;
        while (true) {
            const auto start = rest.find_first_not_of(" \t\r\n/");
            const auto equals = rest.find('=');
            if (start == std::string_view::npos || equals == std::string_view::npos || equals < start)
                return {};
            auto name = rest.substr(start, equals - start);
            name = without_prefix(name.substr(0, name.find_first_of(" \t\r\n")));
            rest.remove_prefix(equals + 1);
            const auto open = rest.find_first_of("\"'");
            const auto close = open == std::string_view::npos ? open : rest.find(rest[open], open + 1);
            if (close == std::string_view::npos)
                return {};
            if (name == wanted)
                return rest.substr(open + 1, close - open - 1);
            rest.remove_prefix(close + 1);
        }
    }

  private:
    static std::string_view without_prefix(std::string_view name) {
        const auto colon = name.find(':');
        return colon == std::string_view::npos ? name : name.substr(colon + 1);
    }
    std::string_view rest_, tag_, name_;
    std::size_t size_;
    bool closes_ = false, damaged_ = false;
};

std::optional<double> unit_named(std::string_view name) {
    static const std::map<std::string_view, double> ALL{{"", 1},      {"millimeter", 1}, {"micron", 0.001}, {"centimeter", 10},
                                                        {"inch", 25.4}, {"foot", 304.8},   {"meter", 1000}};
    const auto found = ALL.find(name);
    return found == ALL.end() ? std::nullopt : std::optional(found->second);
}

class Reader {
  public:
    Reader(std::vector<zip::Entry> entries, const kernel::Watch &watch) : entries_(std::move(entries)), watch_(watch) {}

    MeshRead read() {
        const auto start = first_model();
        const auto *model = start.empty() ? nullptr : load(start);
        if (!model)
            return why_.value_or(Refusal{"It isn't a 3MF file."});
        MeshFile result;
        result.unit = model->unit;
        for (const auto &item : model->build)
            if (!add(item, UNCHANGED, 0, result))
                return *why_;
        if (triangles_ > MOST_TRIANGLES)
            return too_many_triangles(triangles_);
        return checked_mesh(std::move(result));
    }

  private:
    static constexpr int DEEPEST = 20;
    static constexpr std::size_t MOST_USES = 100000;
    static constexpr std::size_t LOOK = std::size_t{1} << 15;

    bool refuse(std::string reason) {
        if (!why_)
            why_ = Refusal{std::move(reason)};
        return false;
    }

    std::optional<std::string> content(std::string_view name) {
        const auto found = std::find_if(entries_.begin(), entries_.end(), [&](const zip::Entry &one) { return "/" + one.name == name; });
        if (found == entries_.end())
            return {};
        auto text = zip::unpack(*found, room_);
        if (auto *refusal = std::get_if<Refusal>(&text)) {
            refuse("A file in it is damaged: " + refusal->reason + ".");
            return {};
        }
        auto &bytes = std::get<std::string>(text);
        room_ -= std::min(room_, bytes.size());
        return std::move(bytes);
    }

    /** Where the archive says that its model is. */
    std::string first_model() {
        const auto links = content("/_rels/.rels");
        for (Tags tags(links ? *links : std::string_view()); tags.next();)
            if (tags.name() == "Relationship" && tags.value("Type").ends_with("/3dmodel")) {
                const std::string target(tags.value("Target"));
                return target.starts_with('/') ? target : "/" + target;
            }
        return why_ ? std::string() : "/3D/3dmodel.model";
    }

    std::optional<Matrix> matrix(std::string_view text) {
        if (text.empty())
            return UNCHANGED;
        Matrix result{};
        for (double &part : result) {
            const auto number = take_number(text);
            if (!number)
                return {};
            part = *number;
        }
        return result;
    }

    std::optional<Use> use_of(const Tags &tag, const std::string &file) {
        const auto at = matrix(tag.value("transform"));
        if (!at)
            return {};
        const std::string other(tag.value("path"));
        return Use{other.empty() ? file : other, std::string(tag.value("objectid")), *at};
    }

    const Model *load(const std::string &file) {
        if (const auto known = models_.find(file); known != models_.end())
            return &known->second;
        const auto text = content(file);
        if (!text) {
            refuse("A part of it is missing: " + file + ".");
            return nullptr;
        }
        auto &model = models_[file];
        Object *object = nullptr;
        std::size_t tags_read = 0;
        bool found = false, bad = false;
        Tags tags(*text);
        while (!bad && tags.next()) {
            if (++tags_read % LOOK == 0 && watch_ && watch_(0.9 * tags.done())) {
                refuse(std::string(kernel::STEP_STOPPED));
                return nullptr;
            }
            const auto name = tags.name();
            if (tags.closes()) {
                if (name == "object")
                    object = nullptr;
                ended_ = name == "model";
            } else if (name == "vertex" && object) {
                bad = !add_point(tags, *object);
            } else if (name == "triangle" && object) {
                bad = !add_triangle(tags, *object);
            } else if (name == "object") {
                object = &model.objects[std::string(tags.value("id"))];
            } else if (name == "component" && object) {
                const auto use = use_of(tags, file);
                bad = !use;
                if (use)
                    object->parts.push_back(*use);
            } else if (name == "item") {
                const auto use = use_of(tags, file);
                bad = !use;
                if (use)
                    model.build.push_back(*use);
            } else if (name == "model") {
                const auto unit = unit_named(tags.value("unit"));
                found = true;
                bad = !unit;
                model.unit = unit.value_or(1);
            }
        }
        if (bad || !found || !ended_ || tags.damaged()) {
            refuse(DAMAGED);
            return nullptr;
        }
        return &model;
    }

    static bool add_point(const Tags &tag, Object &object) {
        std::array<float, 3> point{};
        for (std::size_t axis = 0; axis < 3; ++axis) {
            auto text = tag.value(std::array{"x", "y", "z"}.at(axis));
            const auto number = take_number(text);
            if (!number)
                return false;
            point.at(axis) = static_cast<float>(*number);
        }
        object.points.push_back(point);
        return true;
    }

    static bool add_triangle(const Tags &tag, Object &object) {
        std::array<std::uint32_t, 3> corners{};
        for (std::size_t i = 0; i < 3; ++i) {
            auto text = tag.value(std::array{"v1", "v2", "v3"}.at(i));
            const auto number = take_number(text);
            if (!number || !(*number >= 0 && *number < 4e9))
                return false;
            corners.at(i) = static_cast<std::uint32_t>(*number);
        }
        object.triangles.push_back(corners);
        return true;
    }

    /** Adds an object and what it is made of. */
    bool add(const Use &use, const Matrix &around, int depth, MeshFile &result) {
        if (depth > DEEPEST || ++uses_ > MOST_USES)
            return refuse("Its parts refer to each other in a circle.");
        if (watch_ && watch_(0.95))
            return refuse(std::string(kernel::STEP_STOPPED));
        const auto *model = load(use.file);
        if (!model)
            return false;
        const auto found = model->objects.find(use.object);
        if (found == model->objects.end())
            return refuse("A part of it is missing.");
        const auto &object = found->second;
        const auto at = then(use.at, around);
        triangles_ += object.triangles.size();
        if (triangles_ <= MOST_TRIANGLES && !object.triangles.empty()) {
            if (result.points.size() + object.points.size() > 3 * MOST_TRIANGLES)
                return refuse("It has too many corners.");
            const auto first = static_cast<std::uint32_t>(result.points.size());
            for (const auto &p : object.points) {
                std::array<float, 3> placed{};
                for (std::size_t c = 0; c < 3; ++c)
                    placed.at(c) = static_cast<float>(p[0] * at.at(c) + p[1] * at.at(3 + c) + p[2] * at.at(6 + c) + at.at(9 + c));
                result.points.push_back(placed);
            }
            for (const auto &t : object.triangles) {
                if (std::max({t[0], t[1], t[2]}) >= object.points.size())
                    return refuse("One of its triangles has a corner that isn't there.");
                result.triangles.push_back({t[0] + first, t[1] + first, t[2] + first});
            }
        }
        return std::all_of(object.parts.begin(), object.parts.end(), [&](const Use &part) { return add(part, at, depth + 1, result); });
    }

    std::vector<zip::Entry> entries_;
    const kernel::Watch &watch_;
    std::map<std::string, Model, std::less<>> models_;
    std::optional<Refusal> why_;
    std::size_t room_ = MOST_UNPACKED, triangles_ = 0, uses_ = 0;
    bool ended_ = false;
};

} // namespace

MeshRead read_3mf(std::string_view bytes, const kernel::Watch &watch) {
    auto archive = zip::read(bytes);
    if (const auto *refusal = std::get_if<Refusal>(&archive))
        return Refusal{bytes.starts_with("PK") ? "It is damaged: " + refusal->reason + "." : "It isn't a 3MF file."};
    return Reader(std::move(std::get<std::vector<zip::Entry>>(archive)), watch).read();
}

} // namespace core::exchange
