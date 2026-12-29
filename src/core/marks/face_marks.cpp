#include "core/marks/face_marks.h"

#include "core/attach/attachment.h"
#include "core/json_fields.h"
#include "core/naming/words.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::marks {

using json_fields::number_of;
using json_fields::text_of;

std::string part_of(const Model &model, const attach::PartName &face) {
    const auto *part = attach::part_of(model, face.feature);
    return part ? part->id : std::string();
}

std::vector<FaceMark> marks_of(const Model &model) {
    std::vector<FaceMark> marks;
    if (!model.face_marks)
        return marks;
    for (const auto &one : *model.face_marks)
        if (auto face = attach::part_name_from(one.member("face")))
            marks.push_back({.id = text_of(one, "id"),
                             .face = std::move(*face),
                             .finish = number_of(one, "finish", 0),
                             .datum = text_of(one, "datum"),
                             .unknown = json_fields::others(one, {"id", "face", "finish", "datum"})});
    return marks;
}

void store(Model &model, const std::vector<FaceMark> &marks) {
    json::Array all;
    for (const auto &mark : marks) {
        if (!mark.machined() && mark.datum.empty())
            continue;
        json::Object known{{"id", {mark.id}}, {"face", attach::to_json(mark.face)}};
        if (mark.machined())
            known.emplace("finish", json::Value{mark.finish});
        if (!mark.datum.empty())
            known.emplace("datum", json::Value{mark.datum});
        all.push_back(json_fields::joined(mark.unknown, std::move(known)));
    }
    model.face_marks = all.empty() ? nullptr : std::make_shared<const json::Array>(std::move(all));
}

bool MarkNow::has(std::string_view in, std::uint32_t number) const {
    return body == in && std::find(numbers.begin(), numbers.end(), number) != numbers.end();
}

MarkNow face_now(const eval::Plan &plan, const attach::Bodies &bodies, const attach::PartName &face) {
    MarkNow now{.mark = {.id = {}, .face = face}, .body = eval::holder(plan, face.feature), .numbers = {}};
    const auto body = bodies(now.body);
    if (!body)
        return now;
    auto outcome = body->find(kernel::Part::face, face, naming::Takes::several);
    now.reason = std::move(outcome.reason);
    if (!outcome.numbers.empty()) {
        now.state = outcome.state;
        now.numbers = std::move(outcome.numbers);
    }
    return now;
}

std::vector<MarkNow> marks_now(const Model &model, const eval::Plan &plan, const attach::Bodies &bodies) {
    std::vector<MarkNow> all;
    for (auto &mark : marks_of(model)) {
        all.push_back(face_now(plan, bodies, mark.face));
        all.back().mark = std::move(mark);
    }
    return all;
}

std::string face_words(const Model &model, const attach::PartName &face) {
    const auto step = face.path.substr(0, face.path.find('/')); // which made the face, maybe later than the body
    const auto feature = attach::feature_of(model, step);
    const auto maker = feature ? feature->name : naming::words_for_step(step);
    return maker + " \xC2\xB7 " + naming::words(kernel::Part::face, face.path);
}

std::string finish_text(double finish) { return "Ra " + json::write(json::Value{std::round(finish * 1000) / 1000}); }

bool note(attach::PartName &face, const MarkNow &now, const attach::Bodies &bodies) {
    const auto body = now.stands() ? bodies(now.body) : nullptr;
    const auto seen = body ? body->looks(kernel::Part::face, now.numbers, face.path) : nullptr;
    if (!seen || (face.seen && *face.seen == *seen))
        return false;
    face.seen = seen;
    return true;
}

void settle(const Model &before, Model &after, const eval::Plan &plan, const attach::Bodies &bodies) {
    auto marks = marks_of(after);
    const auto deleted = [&](const FaceMark &mark) {
        const auto part = part_of(before, mark.face);
        return !part.empty() && std::none_of(after.parts.begin(), after.parts.end(), [&](const auto &one) { return one->id == part; });
    };
    bool changed = std::erase_if(marks, deleted) > 0;
    for (auto &mark : marks)
        changed = note(mark.face, face_now(plan, bodies, mark.face), bodies) || changed;
    if (changed)
        store(after, marks);
}

} // namespace core::marks
