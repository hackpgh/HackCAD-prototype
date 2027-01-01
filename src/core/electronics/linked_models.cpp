#include "core/electronics/linked_models.h"

#include "core/eval/evaluator.h"
#include "core/eval/key.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

/** A part is at least this high, so that it has a body to choose. */
constexpr double LOWEST = 0.1;

/** All solids and surfaces of a STEP file in one shape. */
std::optional<kernel::Shape> whole(const kernel::StepFile &file) {
    std::vector<kernel::Shape> shapes;
    for (const auto &place : file.places) {
        auto moved = kernel::placed(file.bodies.at(place.body).shape, place.at);
        if (!moved)
            return std::nullopt;
        shapes.push_back(moved->shape);
    }
    if (shapes.empty())
        return std::nullopt;
    auto all = kernel::gathered(shapes);
    return all ? std::optional(all->shape) : std::nullopt;
}

/** What tells one set of placed models from another. */
std::string key_of(const std::vector<ModelWish> &models) {
    json::Array all;
    for (const auto &one : models)
        all.push_back({json::Array{{one.path}, {one.offset.x}, {one.offset.y}, {one.offset.z}, {one.turn.x}, {one.turn.y}, {one.turn.z}}});
    return json::write({std::move(all)});
}

/** KiCad turns clockwise about x, then y, then z, and shifts then, all with y up (#117: only so the feet of a connector meet its pads). */
kernel::Motion motion_of(const ModelWish &model) {
    auto motion = kernel::turned({{0, 0, 0}, {1, 0, 0}}, -model.turn.x);
    motion = kernel::then(motion, kernel::turned({{0, 0, 0}, {0, 1, 0}}, -model.turn.y));
    motion = kernel::then(motion, kernel::turned({{0, 0, 0}, {0, 0, 1}}, -model.turn.z));
    return kernel::then(motion, kernel::shifted(model.offset));
}

} // namespace

LinkedModels::LinkedModels(FindModel find, kernel::Watch watch) : find_(std::move(find)), watch_(std::move(watch)) {}

const LinkedModels::File &LinkedModels::file(const std::string &path) {
    if (const auto known = files_.find(path); known != files_.end())
        return known->second;
    File made;
    if (files_.size() >= MOST_MODELS)
        made.problem = "model_many";
    else if (const auto bytes = find_ ? find_(path) : std::variant<std::string, Refusal>(Refusal{"model_missing"}); const auto *refused = std::get_if<Refusal>(&bytes))
        made.problem = refused->reason;
    else {
        const auto read = kernel::read_step(std::get<std::string>(bytes), [&](double) { return watch_ && watch_(0.5); });
        if (read)
            made.shape = whole(*read);
        if (!made.shape)
            made.problem = "model_damaged";
    }
    return files_.emplace(path, std::move(made)).first->second;
}

std::optional<LinkedModels::Body> LinkedModels::body_of(const std::vector<ModelWish> &models, const std::string &part, std::vector<LeftOut> &left_out) {
    std::vector<ModelWish> read;
    for (const auto &model : models) {
        const auto &found = file(model.path);
        if (!found.problem.empty()) {
            left_out.push_back({found.problem, part, std::nullopt, model.line});
            continue;
        }
        const auto is_one = [](double scale) { return std::abs(scale - 1) < 1e-6; };
        if (!is_one(model.scale.x) || !is_one(model.scale.y) || !is_one(model.scale.z))
            left_out.push_back({"model_scaled", part, std::nullopt, model.line});
        read.push_back(model);
    }
    if (read.empty())
        return std::nullopt;
    const auto key = key_of(read);
    if (const auto known = bodies_.find(key); known != bodies_.end())
        return known->second;
    std::vector<kernel::Shape> moved_ones;
    for (const auto &model : read)
        if (const auto moved = kernel::placed(*file(model.path).shape, motion_of(model)))
            moved_ones.push_back(moved->shape);
    std::optional<Body> body;
    if (moved_ones.size() == read.size())
        if (const auto all = kernel::gathered(moved_ones))
            body = keep(all->shape);
    if (!body) {
        left_out.push_back({"model_damaged", part, std::nullopt, read.front().line});
        return std::nullopt;
    }
    return bodies_.emplace(key, *body).first->second;
}

std::optional<LinkedModels::Body> LinkedModels::keep(const kernel::Shape &shape) {
    auto text = kernel::shape_text(shape);
    if (!text)
        return std::nullopt;
    const auto kept = kernel::kept_shape(*text);
    const auto box = kept ? kernel::bounding_box(kept->shape) : kernel::Result<kernel::Measures>(kept.failure());
    if (!box)
        return std::nullopt;
    auto hash = eval::text_of(eval::sha256(*text));
    if (!shapes.contains(hash) && (bytes_ += text->size()) > MOST_SHAPE_BYTES)
        return std::nullopt;
    shapes.insert_or_assign(hash, *std::move(text));
    return Body{std::move(hash), std::max(box->high.z, LOWEST)};
}

} // namespace core::electronics
