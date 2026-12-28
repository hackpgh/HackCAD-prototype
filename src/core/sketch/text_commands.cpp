#include "core/sketch/text_commands.h"

#include "core/artwork/words.h"
#include "core/sketch/args.h"
#include "core/sketch/commands.h"
#include "core/sketch/curves.h"
#include "core/sketch/sizes.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::sketch_commands {
namespace {

using sketch_args::Changed;

constexpr double DEGREE = std::numbers::pi / 180;
constexpr double TALLEST = 10'000; // mm

const std::string *given(const json::Value &args, const char *name) {
    const auto *value = args.member(name);
    return value ? value->as<std::string>() : nullptr;
}

/** Whether a rule is about the line alone. */
bool is_of(const sketch::Constraint &rule, const std::string &line) {
    return rule.driving && rule.refs.size() == 1 && rule.refs.front() == sketch::Ref{line, sketch::Spot::whole};
}

/** From 0 to less than 360. */
double within_turn(double degrees) {
    const double rest = std::fmod(degrees, 360);
    return rest < 0 ? rest + 360 : rest;
}

/** The rule that keeps a text running the way it does, so that a drag moves it and does not turn it. */
sketch::Constraint direction_rule(std::string id, const std::string &line, double degrees) {
    const sketch::Ref whole{line, sketch::Spot::whole};
    if (degrees == 0 || degrees == 180)
        return {std::move(id), "horizontal", {whole}, {}, {}, true};
    if (degrees == 90 || degrees == 270)
        return {std::move(id), "vertical", {whole}, {}, {}, true};
    return {std::move(id), "angle", {whole}, degrees * DEGREE, {}, true};
}

/** Puts the end of the line where the height and the turn have it, with the anchor where it is. */
void lay(sketch::Sketch &sketch, const std::string &line, double height, double angle) {
    auto &numbers = std::find_if(sketch.entities.begin(), sketch.entities.end(), [&](const sketch::Entity &one) { return one.id == line; })->numbers;
    numbers[2] = numbers[0] + height * std::cos(angle);
    numbers[3] = numbers[1] + height * std::sin(angle);
}

/** The height that is asked for; why it cannot be. */
std::variant<double, Refusal> height_of(const json::Value &args) {
    const double height = *args.member("height")->as<double>();
    if (!(height > 0))
        return Refusal{"This size must be more than 0"};
    if (height > TALLEST)
        return Refusal{"A text is at most 10 m high."};
    return height;
}

/** Sets the rule for the height, or adds it anew when the member took it out. The rule's ID. */
std::string set_height(sketch::Sketch &sketch, const std::string &line, double height) {
    for (auto &rule : sketch.constraints)
        if (rule.type == "length" && is_of(rule, line)) {
            rule.value = height;
            return rule.id;
        }
    auto id = sketch::new_rule(sketch);
    sketch::Constraint rule{id, "length", {{line, sketch::Spot::whole}}, height, {}, true};
    rule.hidden = true; // the panel of the text has it
    sketch.constraints.push_back(std::move(rule));
    return id;
}

/** The outlines with another part of the text at the anchor. Needs no font. */
artwork::Shapes aligned(const artwork::Shapes &shapes, artwork::Align align) {
    const auto box = artwork::box_of(shapes);
    const double at = align == artwork::Align::left ? box.low.x : align == artwork::Align::right ? box.high.x : box.middle().x;
    return artwork::moved(shapes, {1, 0, 0, 1, -at, 0});
}

/** Keeps the formula that the height was typed as; none after a plain number. */
void keep_height(const Worked &work, const std::string &rule, Kept &kept) {
    const auto formula = work.taken.find("height");
    kept.insert_or_assign(rule, formula == work.taken.end() ? std::nullopt : std::optional(formula->second));
}

} // namespace

// trace: R-SKT-042.C1, C2, C3, C4, C10
std::variant<Applied, Refusal> add_sketch_text(const Model &before, const json::Value &args) {
    return with_work(before, args, [](const Worked &work, const sketch::Sketch &was, Kept &kept) -> Changed {
        const auto &plain = work.args;
        const auto *align = given(plain, "align");
        const auto *font = given(plain, "font");
        const auto side = artwork::align_from(align ? *align : "left").value_or(artwork::Align::left);
        auto text = artwork::worded(plain, font ? *font : std::string(artwork::BUILT_IN_FONT), side);
        if (auto *refused = std::get_if<Refusal>(&text))
            return std::move(*refused);
        const auto height = height_of(plain);
        if (const auto *refused = std::get_if<Refusal>(&height))
            return *refused;
        const auto at = sketch_args::point_of(*plain.member("at"));
        if (!at)
            return Refusal{"`args.at` must be two numbers, x and y"};
        const auto *turn = plain.member("turn");
        const double degrees = turn ? within_turn(*turn->as<double>()) : 0;
        auto made = was;
        const auto line = sketch::new_entity(made, sketch::Kind::line);
        made.entities.push_back({line, sketch::Kind::line, {at->x, at->y, at->x, at->y}, true});
        lay(made, line, std::get<double>(height), degrees * DEGREE);
        keep_height(work, set_height(made, line, std::get<double>(height)), kept);
        auto rule = sketch::new_rule(made);
        made.constraints.push_back(direction_rule(std::move(rule), line, degrees));
        auto &all = std::get<artwork::Worded>(text);
        made.texts.push_back({line, std::move(all.words), std::move(all.font), artwork::word_of(side), std::move(all.missing),
                              std::make_shared<const artwork::Shapes>(std::move(all.shapes))});
        return made;
    });
}

// trace: R-SKT-042.C4, C5, C6, C10
std::variant<Applied, Refusal> edit_sketch_text(const Model &before, const json::Value &args) {
    return with_work(before, args, [](const Worked &work, const sketch::Sketch &was, Kept &kept) -> Changed {
        const auto &plain = work.args;
        auto made = was;
        const auto &line = *given(plain, "text");
        const auto text = std::find_if(made.texts.begin(), made.texts.end(), [&](const sketch::Text &one) { return one.line == line; });
        if (text == made.texts.end() || !made.find(line))
            return Refusal{"There is no text there."};
        const auto *words = given(plain, "words"), *font = given(plain, "font"), *align = given(plain, "align");
        const auto side = artwork::align_from(align ? *align : text->align).value_or(artwork::Align::left);
        if ((words && *words != text->words) || (font && *font != text->font)) {
            auto wish = *plain.as<json::Object>();
            wish.try_emplace("words", json::Value{text->words});
            auto written = artwork::worded({std::move(wish)}, font ? *font : text->font, side);
            if (auto *refused = std::get_if<Refusal>(&written))
                return std::move(*refused);
            auto &all = std::get<artwork::Worded>(written);
            text->words = std::move(all.words);
            text->font = std::move(all.font);
            text->missing = std::move(all.missing);
            text->shapes = std::make_shared<const artwork::Shapes>(std::move(all.shapes));
        } else if (align && *align != text->align) {
            text->shapes = std::make_shared<const artwork::Shapes>(aligned(*text->shapes, side));
        }
        text->align = artwork::word_of(side);

        const auto *turn = plain.member("turn");
        if (!turn && !plain.member("height"))
            return made;
        const auto &numbers = made.find(line)->numbers;
        double height = std::hypot(numbers[2] - numbers[0], numbers[3] - numbers[1]), angle = std::atan2(numbers[3] - numbers[1], numbers[2] - numbers[0]);
        if (plain.member("height")) {
            const auto asked = height_of(plain);
            if (const auto *refused = std::get_if<Refusal>(&asked))
                return *refused;
            height = std::get<double>(asked);
            keep_height(work, set_height(made, line, height), kept);
        }
        if (turn) {
            const double degrees = within_turn(*turn->as<double>());
            angle = degrees * DEGREE;
            std::erase_if(made.constraints, [&](const sketch::Constraint &rule) {
                return is_of(rule, line) && (rule.type == "horizontal" || rule.type == "vertical" || rule.type == "angle");
            });
            auto rule = sketch::new_rule(made);
            made.constraints.push_back(direction_rule(std::move(rule), line, degrees));
        }
        lay(made, line, height, angle);
        auto solved = sketch::solve(made);
        if (solved.status != sketch::Status::solved)
            solved = sketch::solve_patiently(made);
        if (solved.status != sketch::Status::solved)
            return Refusal{turn ? "The rules on this text don't let it turn that way." : "The rules on this text don't let it have this height."};
        return std::move(solved.sketch);
    });
}

std::variant<Applied, Refusal> delete_sketch_text(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        const auto &line = *given(args, "text");
        if (!sketch::text_at(was, line))
            return Refusal{"There is no text there."};
        auto made = was;
        std::erase_if(made.texts, [&](const sketch::Text &one) { return one.line == line; });
        std::erase_if(made.entities, [&](const sketch::Entity &one) { return one.id == line; });
        std::erase_if(made.constraints, [&](const sketch::Constraint &rule) {
            return std::any_of(rule.refs.begin(), rule.refs.end(), [&](const sketch::Ref &ref) { return ref.entity == line; });
        });
        return made;
    });
}

} // namespace core::sketch_commands
