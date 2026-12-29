#include "core/marks/commands.h"

#include "core/attach/body.h"
#include "core/drawing/change_sheet.h"
#include "core/drawing/dimensions.h"
#include "core/drawing/hole_table.h"
#include "core/kernel/anatomy.h"
#include "core/marks/face_marks.h"
#include "core/project_commands.h"
#include "core/session.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::marks {
namespace {

using drawing::text_in;
using Outcome = std::variant<Applied, Refusal>;
using Stop = std::function<bool()>;

/** The finishes to choose from, in micrometres (R-MACH-006 C1). */
constexpr std::array<double, 4> FINISHES{0.8, 1.6, 3.2, 6.3};

/** The marks of a model while a command changes them, with where their faces are. */
class Changing {
public:
    explicit Changing(const Model &before) : m_model(before), m_bodies(drawing::Evaluated::of(before, {})) {
        m_all = marks_now(before, m_bodies->plan, m_bodies->bodies);
    }

    std::vector<MarkNow> &all() { return m_all; }

    /** The mark of the face with a number, a new one when it has none; why not when the face cannot have one. */
    std::variant<std::size_t, Refusal> at(const json::Value &picked) {
        const auto body = text_in(picked, "body");
        const auto number = drawing::number_in(picked, "face").value_or(0);
        auto clicked = attach::clicked_face(m_model, body, number);
        if (const auto *problem = std::get_if<std::string>(&clicked))
            return Refusal{*problem};
        const auto &face = std::get<attach::ClickedFace>(clicked);
        const auto has = [&](const MarkNow &one) { return one.has(body, face.face); };
        auto found = std::find_if(m_all.begin(), m_all.end(), [&](const MarkNow &one) { return one.stands() && has(one); });
        if (found == m_all.end())
            found = std::find_if(m_all.begin(), m_all.end(), has); // only something like it was found: this says that it is the one
        if (found == m_all.end())
            found = m_all.insert(m_all.end(), MarkNow{.mark = {.id = {}, .face = {}}, .body = {}, .numbers = {}});
        if (!found->stands())
            put(*found, face, body);
        return static_cast<std::size_t>(found - m_all.begin());
    }

    /** Puts a mark on a face. */
    void put(MarkNow &one, const attach::ClickedFace &face, const std::string &body) {
        one.mark.face = face.name;
        one.state = naming::Outcome::State::found;
        one.body = body;
        one.numbers = {face.face};
        one.mark.face.seen = nullptr;
        note(one.mark.face, one, m_bodies->bodies);
    }

    /** The model with the marks as they are now; new ones get their IDs. */
    Applied done(const std::string &name) {
        Applied result{m_model, name};
        std::vector<FaceMark> marks;
        for (const auto &one : m_all) {
            marks.push_back(one.mark);
            if (one.mark.id.empty() && (one.mark.machined() || !one.mark.datum.empty()))
                marks.back().id = "face-mark-" + project_commands::next_number(result.model, "face-mark");
        }
        store(result.model, marks);
        return result;
    }

private:
    const Model &m_model;
    const std::shared_ptr<const drawing::Evaluated> m_bodies;
    std::vector<MarkNow> m_all;
};

/** The faces and marks that some arguments name, as places in the list; why not when one of them cannot be. */
std::variant<std::vector<std::size_t>, Refusal> picked_in(Changing &changing, const json::Value &args) {
    std::vector<std::size_t> picked;
    if (const auto *faces = args.member("faces"))
        for (const auto &one : *faces->as<json::Array>()) {
            const auto at = changing.at(one);
            if (const auto *refused = std::get_if<Refusal>(&at))
                return *refused;
            picked.push_back(std::get<std::size_t>(at));
        }
    if (const auto *marks = args.member("marks"))
        for (const auto &one : *marks->as<json::Array>()) {
            const auto &id = *one.as<std::string>();
            const auto &all = changing.all();
            const auto found = std::find_if(all.begin(), all.end(), [&](const MarkNow &mark) { return mark.mark.id == id; });
            if (found == all.end())
                return project_commands::unknown("marks", id);
            picked.push_back(static_cast<std::size_t>(found - all.begin()));
        }
    if (picked.empty())
        return Refusal{"Pick the faces that will be machined"};
    return picked;
}

Outcome set_finish(const Model &before, const json::Value &args, double finish) {
    Changing changing(before);
    const auto picked = picked_in(changing, args);
    if (const auto *refused = std::get_if<Refusal>(&picked))
        return *refused;
    for (const auto one : std::get<0>(picked))
        changing.all()[one].mark.finish = finish;
    return changing.done(finish_text(finish));
}

Outcome mark_machined(const Model &before, const json::Value &args) {
    const auto finish = drawing::number_in(args, "finish").value_or(USUAL_FINISH);
    if (finish <= 0)
        return Refusal{"The finish Ra must be more than 0"};
    return set_finish(before, args, finish);
}

Outcome unmark_machined(const Model &before, const json::Value &args) { return set_finish(before, args, 0); }

/** Whether a letter can name a datum: capital letters without I, O and Q, which look like numbers (R-DRW-011 C1). */
bool is_letter(const std::string &letter) {
    return !letter.empty() && letter.size() <= 2 &&
           std::all_of(letter.begin(), letter.end(), [](char c) { return c >= 'A' && c <= 'Z' && c != 'I' && c != 'O' && c != 'Q'; });
}

/** Whether a tolerance on a sheet still asks for a datum with this letter of a part. */
bool asked_for(const Model &model, const std::string &part, const std::string &letter) {
    return std::any_of(model.sheets.begin(), model.sheets.end(), [&](const auto &sheet) {
        return std::any_of(sheet->frames.begin(), sheet->frames.end(), [&](const auto &frame) {
            return part_of(model, frame.face) == part && std::find(frame.datums.begin(), frame.datums.end(), letter) != frame.datums.end();
        });
    });
}

/** The mark that has a letter in a part, other than the one at `but`. */
std::vector<MarkNow>::iterator holder_of(std::vector<MarkNow> &all, const Model &model, const std::string &part, const std::string &letter, std::size_t but) {
    return std::find_if(all.begin(), all.end(), [&](const MarkNow &one) {
        return &one != &all[but] && one.mark.datum == letter && part_of(model, one.mark.face) == part;
    });
}

Outcome set_datum(const Model &before, const json::Value &args) {
    Changing changing(before);
    const auto &picked = *args.member("face");
    const auto at = changing.at(picked);
    if (const auto *refused = std::get_if<Refusal>(&at))
        return *refused;
    const auto place = std::get<std::size_t>(at);
    auto &all = changing.all();
    const auto face = std::get<attach::ClickedFace>(attach::clicked_face(before, text_in(picked, "body"), *drawing::number_in(picked, "face")));
    const auto looks = kernel::looks(face.shape, kernel::Part::face, {face.face});
    if (!looks || (looks->front().form != kernel::Form::flat && looks->front().form != kernel::Form::cylinder))
        return Refusal{"A datum is a flat face, or a round one that stands for its axis"};
    const auto part = part_of(before, all[place].mark.face);
    auto letter = text_in(args, "letter");
    if (letter.empty()) {
        if (!all[place].mark.datum.empty())
            return Refusal{"This face is datum " + all[place].mark.datum + " already"};
        for (std::size_t i = 0; letter.empty() || holder_of(all, before, part, letter, place) != all.end() || asked_for(before, part, letter); ++i)
            letter = drawing::letter_at(i);
    } else if (!is_letter(letter)) {
        return Refusal{"The name of a datum is a letter from A to Z, but not I, O or Q"};
    }
    if (const auto other = holder_of(all, before, part, letter, place); other != all.end()) { // each letter once: it moves here
        if (other->stands() && !drawing::flag_in(args, "move").value_or(false))
            return Refusal{"Another face is datum " + letter + " already"};
        other->mark.datum.clear();
    }
    all[place].mark.datum = letter;
    return changing.done("Datum " + letter);
}

Outcome remove_datum(const Model &before, const json::Value &args) {
    auto marks = marks_of(before);
    const auto id = text_in(args, "mark");
    const auto found = std::find_if(marks.begin(), marks.end(), [&](const FaceMark &one) { return one.id == id && !one.datum.empty(); });
    if (found == marks.end())
        return project_commands::unknown("mark", id);
    Applied result{before, "Datum " + found->datum};
    found->datum.clear();
    store(result.model, marks);
    return result;
}

bool names_faces(const json::Value &args) { return args.member("faces") != nullptr; }

std::string state_name(naming::Outcome::State state) {
    switch (state) {
    case naming::Outcome::State::found:
        return "ok";
    case naming::Outcome::State::likely:
        return "likely";
    case naming::Outcome::State::lost:
        break;
    }
    return "lost";
}

/** What the rebuild notes of a mark whose face is not there any more (R-MACH-006 C3); empty when it is. */
std::string note_of(const Model &model, const MarkNow &one) {
    if (one.stands())
        return {};
    const auto what = (one.mark.machined() ? finish_text(one.mark.finish) : std::string()) +
                      (one.mark.machined() && !one.mark.datum.empty() ? ", " : "") + (one.mark.datum.empty() ? std::string() : "datum " + one.mark.datum);
    const auto why = one.state == naming::Outcome::State::likely ? std::string(" has changed too much to be sure")
                                                                 : " is gone" + (one.reason.empty() ? std::string() : " (" + one.reason + ")");
    return face_words(model, one.mark.face) + why + " · It was marked " + what;
}

json::Value read_machined_faces(const Model &model, const json::Value &args, const Stop &stop) {
    std::vector<MarkNow> marks;
    if (model.face_marks) { // without any, no shape is worked out
        const auto bodies = drawing::Evaluated::of(model, stop);
        if (!bodies)
            return {json::Object{{"stopped", {true}}}};
        marks = marks_now(model, bodies->plan, bodies->bodies);
    }
    json::Array faces, notes, finishes;
    for (const auto &one : marks) {
        const auto note = note_of(model, one);
        json::Object face{{"id", {one.mark.id}},
                          {"part", {part_of(model, one.mark.face)}},
                          {"name", {face_words(model, one.mark.face)}},
                          {"finish", {one.mark.finish}},
                          {"text", {one.mark.machined() ? finish_text(one.mark.finish) : std::string()}},
                          {"datum", {one.mark.datum}},
                          {"state", {state_name(one.state)}},
                          {"note", {note}}};
        json::Array numbers;
        if (one.stands())
            for (const auto number : one.numbers)
                numbers.push_back({static_cast<double>(number)});
        face.emplace("body", json::Value{one.stands() ? one.body : std::string()});
        face.emplace("faces", json::Value{std::move(numbers)});
        faces.push_back({std::move(face)});
        if (!note.empty())
            notes.push_back({note});
    }
    for (const auto finish : FINISHES)
        finishes.push_back({json::Object{{"finish", {finish}}, {"text", {finish_text(finish)}}}});
    json::Array picked; // the names of faces that are not marked yet
    if (const auto *asked = args.member("picked"); asked && asked->as<json::Array>())
        for (const auto &one : *asked->as<json::Array>()) {
            const auto body = text_in(one, "body");
            const auto clicked = attach::clicked_face(model, body, drawing::number_in(one, "face").value_or(0));
            if (const auto *face = std::get_if<attach::ClickedFace>(&clicked))
                picked.push_back({json::Object{{"body", {body}}, {"face", {static_cast<double>(face->face)}}, {"name", {face_words(model, face->name)}}}});
        }
    return {json::Object{{"faces", {std::move(faces)}}, {"picked", {std::move(picked)}}, {"notes", {std::move(notes)}}, {"finishes", {std::move(finishes)}}, {"usual", {USUAL_FINISH}}}};
}

json::Value read_machined_faces_now(const Session &session, const json::Value &args) {
    return read_machined_faces(*session.document().snapshot(), args, {});
}

} // namespace

std::vector<Command> commands() {
    return {{"mark_machined", &mark_machined, &names_faces},
            {"unmark_machined", &unmark_machined, &names_faces},
            {"set_datum", &set_datum, &always_needs_bodies},
            {"remove_datum", &remove_datum}};
}

std::vector<NamedView> views() { return {{"machined_faces", &read_machined_faces_now, true}}; }

std::vector<ApartView> apart_views() { return {{"machined_faces", &read_machined_faces}}; }

} // namespace core::marks
