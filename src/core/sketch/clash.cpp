#include "core/sketch/clash.h"

#include "core/sketch/curves.h"
#include "core/sketch/measure.h"
#include "core/sketch/part.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sketch {
namespace {

/** So many rules are named in a sentence. */
constexpr std::size_t NAMED = 3;
/** So many ways out are offered, and so many rules go for one at the most. */
constexpr std::size_t WAYS = 12, GOING = 4;
/** So many entities around the new rule are looked at first; twice as many each time when they do not clash. */
constexpr std::size_t NEAR = 8;
/** A line or circle that gets smaller than this part of itself has been solved away, which is no solution. */
constexpr double GONE = 1e-3;

/** From this angle on a line turns to a new direction as a whole, in radians. */
constexpr double FAR = 1;
/** The least of more lines than this is looked for among those only of which the solver says that they fight. */
constexpr std::size_t MANY = 40;

using Rules = std::vector<Constraint>;
using Lines = std::vector<const Row *>;

/** How large an entity is, for what may not shrink to nothing; 1 for a point and a spline. */
double size_of(const Entity &one) {
    return one.kind == Kind::line                              ? length(Vec{one.numbers[2] - one.numbers[0], one.numbers[3] - one.numbers[1]})
           : one.kind == Kind::circle || one.kind == Kind::arc ? one.numbers[2]
           : one.kind == Kind::ellipse                         ? one.numbers[4]
                                                               : 1;
}

/** Whether something of a sketch has been solved away. */
bool shrunk(const Sketch &before, const Sketch &after) {
    for (std::size_t i = 0; i < before.entities.size(); ++i)
        if (size_of(after.entities[i]) < GONE * size_of(before.entities[i]))
            return true;
    return false;
}

/**
 * The same a little out of place. From a line that is exactly upright the solver finds no way to lay it down: to either
 * side is as good as to the other.
 */
Sketch nudged(Sketch sketch) {
    double turn = 1;
    for (auto &entity : sketch.entities) {
        if (entity.reference || entity.kind == Kind::spline)
            continue;
        const double by = 0.02 * size_of(entity);
        const std::size_t places = entity.kind == Kind::line || entity.kind == Kind::ellipse ? 4 : 2; // numbers that are places
        for (std::size_t i = 0; i < places; ++i, turn += 2.4)
            entity.numbers[i] += by * std::cos(turn);
    }
    return sketch;
}

/**
 * The same with the first item of a new rule about the direction of lines turned to where the rule wants it, and with it what hangs
 * on it without the other item. A line across from its new direction would otherwise sooner shrink to a point than turn.
 */
std::optional<Sketch> turned(const Sketch &sketch, const Constraint &rule) {
    const auto along = [&](const Ref &ref) -> std::optional<Vec> {
        const auto *line = sketch.find(ref.entity);
        return ref.spot == Spot::whole && line->kind == Kind::line ? std::optional(Vec{line->numbers[2] - line->numbers[0], line->numbers[3] - line->numbers[1]}) : std::nullopt;
    };
    const bool level = rule.type == "horizontal", upright = rule.type == "vertical", across = rule.type == "perpendicular";
    if (!level && !upright && !across && rule.type != "parallel" && rule.type != "collinear")
        return {};
    Vec from = along(rule.refs[0]).value_or(Vec{}), to = level ? Vec{1, 0} : Vec{0, 1};
    if (rule.refs.size() == 2 && (level || upright))
        from = vec(*position(sketch, rule.refs[1])) - vec(*position(sketch, rule.refs[0]));
    else if (rule.refs.size() == 2)
        to = across ? left(*along(rule.refs[1])) : *along(rule.refs[1]);
    if (dot(from, to) < 0)
        to = to * -1;
    const double angle = std::atan2(cross(from, to), dot(from, to));
    if (std::abs(angle) < FAR)
        return {};
    const double c = std::cos(angle), s = std::sin(angle);

    const auto &first = rule.refs[0].entity, &second = rule.refs.back().entity;
    auto without = sketch;
    std::erase_if(without.constraints, [&](const Constraint &one) { return one.id == rule.id || one.type == "horizontal" || one.type == "vertical"; });
    const auto part = hanging_on(without, {first});
    const bool alone = !level && !upright && part.find(second);
    const Vec about = position(sketch, {first, Spot::start}) ? vec(*position(sketch, {first, Spot::start})) : vec(*position(sketch, rule.refs[0]));
    auto out = sketch;
    for (auto &entity : out.entities) {
        if (entity.reference || entity.kind == Kind::spline || (alone ? entity.id != first : !part.find(entity.id)))
            continue;
        auto &n = entity.numbers;
        for (std::size_t i = 0; i < (entity.kind == Kind::line || entity.kind == Kind::ellipse ? 4u : 2u); i += 2) {
            const Vec at = Vec{n[i], n[i + 1]} - about;
            n[i] = about.x + c * at.x - s * at.y;
            n[i + 1] = about.y + s * at.x + c * at.y;
        }
        if (entity.kind == Kind::arc)
            for (const std::size_t i : {3u, 4u})
                n[i] += angle;
    }
    return out;
}

bool has(const std::vector<std::string> &list, const std::string &id) { return std::find(list.begin(), list.end(), id) != list.end(); }

/** Finds the rules that fight with new ones. */
class Fight {
  public:
    /** `lines` are the rules of the sketch as the list shows them, which belong together when they go. */
    Fight(const Sketch &sketch, const Rules &added, const std::vector<Row> &lines) : sketch_(sketch), added_(added), lines_(lines) {
        for (const auto &rule : sketch.constraints)
            rules_[rule.id] = &rule;
        std::map<std::string, std::vector<std::string>> beside; // what a rule or a spline ties to an entity
        for (const auto &rule : sketch.constraints)
            for (const auto &ref : rule.refs)
                for (const auto &other : rule.refs)
                    beside[ref.entity].push_back(other.entity);
        for (const auto &entity : sketch.entities)
            for (const auto &point : entity.through) {
                beside[entity.id].push_back(point);
                beside[point].push_back(entity.id);
            }
        std::set<std::string> seen;
        const auto reach = [&](const std::string &id) {
            if (seen.insert(id).second)
                reached_.push_back(id);
        };
        for (const auto &id : entities_of(added))
            reach(id);
        for (std::size_t i = 0; i < reached_.size(); ++i)
            for (const auto &id : beside[reached_[i]])
                reach(id);
    }

    /**
     * Whether the thorough solver says too that the new rules fight with some of the lines looked at so far. Of a large sketch that is
     * much sooner known than by solving all of it.
     */
    bool proven() const {
        if (fought_.empty())
            return false;
        const auto count = [](const Set &one) { return std::count(one.begin(), one.end(), true); };
        const auto &smallest = *std::min_element(fought_.begin(), fought_.end(), [&](const Set &a, const Set &b) { return count(a) < count(b); });
        Lines few;
        for (std::size_t i = 0; i < smallest.size(); ++i)
            if (smallest[i])
                few.push_back(&lines_[i]);
        auto part = made_of(few);
        if (part.entities.size() > 2 * LARGE) { // the joints are all in it still
            few = least({}, few);
            part = made_of(few);
        }
        return part.entities.size() <= 2 * LARGE && !solved(part, added_[0], true);
    }

    /** A set of lines that cannot all hold beside the new rules, of which each one gone makes the others hold; without those in `gone`. */
    Lines against(const std::vector<std::string> &gone) const {
        for (std::size_t count = NEAR;; count *= 2) {
            const bool all = count >= reached_.size();
            const std::set<std::string> here(reached_.begin(), all ? reached_.end() : reached_.begin() + static_cast<std::ptrdiff_t>(count));
            Lines sizes, others, joints;
            for (const auto *line : nearby(here, gone))
                (is_size(*line) ? sizes : line->type == "coincident" ? joints : others).push_back(line);
            if (hold(joined(joined(joints, others), sizes))) {
                if (all)
                    return {};
                continue;
            }
            if (sizes.size() + others.size() + joints.size() > MANY) {
                const auto all = made_of(joined(joined(joints, others), sizes));
                const auto blamed = contradicting(all);
                const auto only = [&](const Lines &from) {
                    Lines out;
                    std::copy_if(from.begin(), from.end(), std::back_inserter(out), [&](const Row *line) {
                        return std::any_of(line->rules.begin(), line->rules.end(), [&](const std::string &id) { return has(blamed, id); });
                    });
                    return out;
                };
                const Lines few_sizes = only(sizes), few_others = only(others), few_joints = only(joints);
                if (!hold(joined(joined(few_joints, few_others), few_sizes))) {
                    sizes = few_sizes;
                    others = few_others;
                    joints = few_joints;
                }
            }
            // A size is explained by other sizes when they are enough, and nothing by a joint when there is another reason.
            if (added_[0].value && !sizes.empty() && hold(joined(joints, others))) {
                const auto found = least(joined(joints, others), sizes);
                // What carries a size from one item to another belongs to the reason; that edges are level and upright goes without saying.
                Lines carrying, plain = joints;
                for (const auto *line : others)
                    (carries(*line) ? carrying : plain).push_back(line);
                plain = joined(plain, found);
                return carrying.empty() || !hold(plain) ? found : joined(found, least(plain, carrying));
            }
            const auto candidates = added_[0].value ? joined(sizes, others) : joined(others, sizes);
            if (hold(joints))
                return least(joints, candidates);
            return hold({}) ? least({}, joined(candidates, joints)) : Lines{};
        }
    }

    /**
     * What has to go with a line to make room for the new rules; empty when it is more than `most`. Of the lines from the oldest to the
     * newest all are kept that hold beside those kept before them.
     */
    Lines room(const Row &line, std::size_t most) const {
        Lines kept, going{&line};
        for (const auto &one : lines_)
            if (one.driving && &one != &line)
                kept.push_back(&one);
        while (!hold(kept)) {
            if (going.size() == most)
                return {};
            std::size_t holds = 0, fights = kept.size(); // so many of them do
            while (fights - holds > 1) {
                const auto half = (holds + fights) / 2;
                (hold(Lines(kept.begin(), kept.begin() + static_cast<std::ptrdiff_t>(half))) ? holds : fights) = half;
            }
            if (fights == 0)
                return {};
            going.push_back(kept[fights - 1]);
            kept.erase(kept.begin() + static_cast<std::ptrdiff_t>(fights - 1));
        }
        return going;
    }

  private:
    static bool is_size(const Row &line) { return !line.size.empty(); }
    static bool carries(const Row &line) {
        return line.type == "equal" || line.type == "symmetric" || line.type == "midpoint" || line.type == "concentric" || line.type == "collinear";
    }
    static Lines joined(Lines a, const Lines &b) {
        a.insert(a.end(), b.begin(), b.end());
        return a;
    }

    /** The lines that name only some entities, the nearest to the new rules first. */
    Lines nearby(const std::set<std::string> &here, const std::vector<std::string> &gone) const {
        std::map<std::string_view, std::size_t> place;
        for (std::size_t i = 0; i < reached_.size(); ++i)
            place[reached_[i]] = i;
        std::vector<std::pair<std::pair<std::size_t, std::size_t>, const Row *>> found; // by what is furthest, and then by what is nearest
        for (const auto &line : lines_) {
            if (!line.driving || has(gone, line.rules[0]))
                continue;
            std::size_t most = 0, least = reached_.size();
            bool inside = true;
            for (const auto &item : line.items) {
                inside = inside && here.count(item.entity) > 0;
                if (inside) {
                    most = std::max(most, place[item.entity]);
                    least = std::min(least, place[item.entity]);
                }
            }
            if (inside)
                found.push_back({{most, least}, &line});
        }
        std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
        Lines out;
        for (const auto &[at, line] : found)
            out.push_back(line);
        return out;
    }

    /**
     * Whether the new rules can hold beside some lines with nothing else there. What holds still does with fewer lines, and what does
     * not hold does not with more, so most answers are known from those before.
     */
    bool hold(const Lines &lines) const {
        const auto set = set_of(lines);
        if (std::any_of(held_.begin(), held_.end(), [&](const Set &one) { return within(set, one); }))
            return true;
        if (std::any_of(fought_.begin(), fought_.end(), [&](const Set &one) { return within(one, set); }))
            return false;
        const auto part = made_of(lines);
        const bool holds = solved(part, added_[0], false).has_value();
        if (holds) {
            held_.push_back(set);
        } else {
            std::set<std::string_view> in; // only what hangs on the new rules is in the fight
            for (const auto &rule : part.constraints)
                in.insert(rule.id);
            Lines some;
            std::copy_if(lines.begin(), lines.end(), std::back_inserter(some), [&](const Row *line) { return in.count(line->rules[0]) > 0; });
            fought_.push_back(set_of(some));
        }
        return holds;
    }

    /** Some lines by their places in the list, a bit for each. */
    using Set = std::vector<bool>;
    Set set_of(const Lines &lines) const {
        Set set(lines_.size());
        for (const auto *line : lines)
            set[static_cast<std::size_t>(line - lines_.data())] = true;
        return set;
    }
    static bool within(const Set &few, const Set &many) {
        for (std::size_t i = 0; i < few.size(); ++i)
            if (few[i] && !many[i])
                return false;
        return true;
    }

    /** What hangs on the new rules through some lines. */
    Sketch made_of(const Lines &lines) const {
        Sketch some;
        std::set<std::string_view> named;
        some.constraints = added_;
        for (const auto *line : lines)
            for (const auto &id : line->rules)
                some.constraints.push_back(*rules_.at(id));
        for (bool more = true; more;) { // a rule may stand on another one, such as the tangent of a spline on its joint
            some.entities = sketch_.entities;
            const auto before = some;
            more = std::erase_if(some.constraints, [&](const Constraint &rule) { return problem(before, rule).has_value(); }) > 0;
        }
        return hanging_on(some, entities_of(added_));
    }

    /** The least of some lines that cannot hold beside the new rules and others; those that come first are kept rather (QuickXplain). */
    Lines least(const Lines &beside, const Lines &from) const { return split(beside, false, from); }
    Lines split(const Lines &beside, bool grown, const Lines &from) const {
        if (grown && !hold(beside))
            return {};
        if (from.size() <= 1)
            return from;
        const auto half = from.begin() + static_cast<std::ptrdiff_t>((from.size() + 1) / 2);
        const Lines first(from.begin(), half), second(half, from.end());
        const auto of_second = split(joined(beside, first), true, second);
        return joined(split(joined(beside, of_second), !of_second.empty(), first), of_second);
    }

    const Sketch &sketch_;
    const Rules &added_;
    const std::vector<Row> &lines_;
    std::map<std::string, const Constraint *> rules_;
    mutable std::vector<Set> held_, fought_; ///< Lines of which it is known whether they hold.
    std::vector<std::string> reached_; ///< What hangs together with the new rules, outwards from them.
};

/** A size without its unit, as it stands on a button. */
std::string bare(std::string size) {
    const auto unit = size.rfind(' ');
    if (unit != std::string::npos && size.find_first_of("0123456789", unit) == std::string::npos)
        size.resize(unit);
    return size;
}

/** The size of a dimension in short. */
std::string short_size(const Constraint &rule, const Length &length) {
    return rule.type == "angle" ? degrees(*rule.value) : bare(length(std::abs(*rule.value)));
}

/** One length of a chain. */
struct Link {
    const Row *line;
    double size, from, to;
};

/** The sizes that follow each other over the whole length of a new one, from its start to its end; none when they do not. */
struct Chain {
    std::vector<Link> links;
    bool sideways = true; ///< Whether it runs rather sideways than up.

    Chain(const Sketch &sketch, const Constraint &whole, const Lines &against) {
        const auto ends = span(sketch, whole);
        if (!ends || against.size() < 2)
            return;
        const auto way = unit(ends->second - ends->first);
        const double total = length(ends->second - ends->first), slack = 1e-4 * std::max(1.0, total);
        sideways = std::abs(way.x) >= std::abs(way.y);
        for (const auto *line : against) {
            const auto rule = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &one) { return one.id == line->rules[0]; });
            const auto part = span(sketch, *rule);
            if (!part || std::abs(cross(way, part->second - part->first)) > slack) {
                links.clear();
                return;
            }
            const double a = dot(part->first - ends->first, way), b = dot(part->second - ends->first, way);
            links.push_back({line, std::abs(*rule->value), std::min(a, b), std::max(a, b)});
        }
        std::sort(links.begin(), links.end(), [](const Link &a, const Link &b) { return a.from < b.from; });
        double reached = 0;
        for (const auto &link : links) {
            if (std::abs(link.from - reached) > slack) {
                links.clear();
                return;
            }
            reached = link.to;
        }
        if (std::abs(reached - total) > slack) {
            links.clear();
            return;
        }
        if (sideways ? way.x < 0 : way.y < 0) // named from the left, and from below
            std::reverse(links.begin(), links.end());
    }
    bool halves() const { return links.size() == 2 && std::abs(links[0].size - links[1].size) < 1e-6; }
    double sum() const {
        double all = 0;
        for (const auto &link : links)
            all += link.size;
        return all;
    }
    /** Such as `right half is 30`; empty when the line is no link, or the chain has too many for such names. */
    std::string name(const Row &line, const Length &length, const Words &words) const {
        if (links.size() > 3)
            return {};
        for (std::size_t i = 0; i < links.size(); ++i)
            if (links[i].line == &line) {
                const char *where = i > 0 && i + 1 < links.size() ? "middle" : sideways ? (i == 0 ? "left" : "right") : i == 0 ? "lower" : "upper";
                return fill(words, "is", {{"a", fill(words, std::string(halves() ? "half." : "part.") + where, {})}, {"size", bare(length(links[i].size))}}, Place::inside);
            }
        return {};
    }
};

/** Puts a text with marks into pieces: a mark stands around what names the rules of a line. */
class Pieces {
  public:
    std::string mark(const std::string &text, const Row &line) {
        lines_.push_back(&line);
        return OPEN + std::to_string(lines_.size() - 1) + MIDDLE + text + CLOSE;
    }
    std::vector<Said> of(const std::string &text) const {
        std::vector<Said> out;
        for (std::size_t at = 0; at < text.size();) {
            const auto open = std::min(text.find(OPEN, at), text.size());
            if (open > at)
                out.push_back({text.substr(at, open - at)});
            if (open == text.size())
                break;
            const auto middle = text.find(MIDDLE, open), close = text.find(CLOSE, open);
            out.push_back({text.substr(middle + 1, close - middle - 1), lines_[std::stoul(text.substr(open + 1, middle - open - 1))]->rules});
            at = close + 1;
        }
        return out;
    }

  private:
    static constexpr char OPEN = '\x01', MIDDLE = '\x02', CLOSE = '\x03';
    std::vector<const Row *> lines_;
};

} // namespace

std::optional<Sketch> solved(const Sketch &part, const Constraint &added, bool thorough) {
    const bool large = part.entities.size() > LARGE;
    const auto tried = [&](const Sketch &from, bool quick) -> std::optional<Sketch> {
        auto result = quick ? solve_quick(from) : solve(from);
        return result.status == Status::solved && !shrunk(part, result.sketch) ? std::optional(std::move(result.sketch)) : std::nullopt;
    };
    if (const auto other = turned(part, added))
        if (auto done = tried(*other, large))
            return done;
    if (auto done = tried(part, large))
        return done;
    if (auto done = tried(nudged(part), large))
        return done;
    return large && thorough ? tried(part, false) : std::nullopt;
}

Verdict judged(const Sketch &part, const Constraint &added) {
    const auto fight = [&](const std::vector<std::string> &blamed) {
        if (blamed.empty())
            return false;
        auto some = part;
        std::erase_if(some.constraints, [&](const Constraint &rule) { return rule.id != added.id && !has(blamed, rule.id); });
        std::erase_if(some.constraints, [&, before = some](const Constraint &rule) { return problem(before, rule).has_value(); });
        const auto few = hanging_on(some, entities_of({added}));
        return few.entities.size() <= LARGE && !solved(few, added, false);
    };
    if (fight(contradicting(part)))
        return {{}, true};
    auto result = solve_patiently(nudged(part));
    if (result.status != Status::solved) {
        return {{}, fight(result.fighting)};
    }
    if (shrunk(part, result.sketch))
        return {{}, true};
    return {std::move(result.sketch), true};
}

bool fight_nearby(const Sketch &sketch, const Rules &added) {
    const auto ids = entities_of(added);
    std::set<std::string> here(ids.begin(), ids.end());
    for (std::size_t before = 0; before != here.size() && here.size() < NEAR;) {
        before = here.size();
        const auto known = here;
        for (const auto &rule : sketch.constraints)
            if (std::any_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return known.count(ref.entity) > 0; }))
                for (const auto &ref : rule.refs)
                    here.insert(ref.entity);
    }
    auto some = sketch;
    std::erase_if(some.constraints, [&](const Constraint &rule) {
        return std::any_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return here.count(ref.entity) == 0; });
    });
    std::erase_if(some.constraints, [&, before = some](const Constraint &rule) { return problem(before, rule).has_value(); });
    return !solved(hanging_on(some, ids), added[0], false);
}

std::vector<std::string> entities_of(const Rules &rules) {
    std::vector<std::string> ids;
    for (const auto &rule : rules)
        for (const auto &ref : rule.refs)
            if (!has(ids, ref.entity))
                ids.push_back(ref.entity);
    return ids;
}

std::optional<Clash> explained(const Sketch &sketch, const Rules &added, std::optional<double> was, const Without &without,
                               const std::function<bool()> &holds, const Length &length, const Words &words, const Looking &looking) {
    const Names names(sketch, words);
    const auto lines = rows(sketch, names, length, words);
    const Fight fight(sketch, added, lines);
    const auto against = fight.against({});
    if (holds && !fight.proven() && holds())
        return {};
    const auto said = sentence(added[0], sketch, names, length, words);
    Clash out;
    auto full = sketch;
    full.constraints.insert(full.constraints.end(), added.begin(), added.end());
    for (auto &line : rows(full, names, length, words))
        if (has(line.rules, added[0].id)) {
            out.added = std::move(line);
            out.added.rules.clear();
            break;
        }
    if (added[0].value) {
        out.keep_new = short_size(added[0], length);
        auto old = added[0];
        old.value = was;
        out.keep_old = was ? short_size(old, length) : std::string();
    }
    if (against.empty()) {
        out.why = fill(words, "clash.unknown", {{"a", said}});
        out.said = {{out.why}};
        return out;
    }
    for (const auto *line : against)
        out.rules.insert(out.rules.end(), line->rules.begin(), line->rules.end());

    const Chain chain(sketch, added[0], against);
    const auto inside = [&](const Row &line) {
        if (auto name = chain.name(line, length, words); !name.empty())
            return name;
        const auto rule = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &one) { return one.id == line.rules[0]; });
        return line.rules.size() > 1 ? line.text : sentence(*rule, sketch, names, length, words, Place::inside);
    };
    const auto list = [&](const std::vector<std::string> &texts, std::size_t of) {
        std::string all;
        for (std::size_t i = 0; i < texts.size(); ++i)
            all = i == 0 ? texts[i] : fill(words, i + 1 == texts.size() && of == texts.size() ? "and" : "comma", {{"a", all}, {"b", texts[i]}});
        return of > texts.size() ? fill(words, "more", {{"a", all}, {"n", std::to_string(of - texts.size())}}) : all;
    };

    Pieces pieces;
    if (chain.links.empty()) {
        std::vector<std::string> texts;
        for (std::size_t i = 0; i < std::min(against.size(), NAMED); ++i)
            texts.push_back(pieces.mark(inside(*against[i]), *against[i]));
        out.said = pieces.of(fill(words, "clash", {{"a", said}, {"b", list(texts, against.size())}}));
    } else {
        std::string sum;
        for (const auto &link : chain.links) {
            const auto size = pieces.mark(bare(length(link.size)), *link.line);
            sum = sum.empty() ? size : fill(words, "plus", {{"a", sum}, {"b", size}});
        }
        const auto whole = fill(words, "is", {{"a", fill(words, chain.sideways ? "width" : "height", {})}, {"size", out.keep_new}});
        const char *parts = chain.halves() ? "chain.halves" : chain.links.size() == 2 ? "chain.two" : "chain.many";
        const auto all = fill(words, parts, {{"a", sum}, {"n", std::to_string(chain.links.size())}, {"size", bare(length(chain.sum()))}});
        out.said = pieces.of(fill(words, "clash", {{"a", whole}, {"b", all}}));
    }
    for (const auto &piece : out.said)
        out.why += piece.text;
    if (!without)
        return out;

    // Each line alone makes room, unless the new rule fights somewhere else too: then more has to go. What was added last goes first.
    auto order = against;
    std::sort(order.begin(), order.end(), std::greater<>()); // the lines are in the order in which they were added
    std::set<std::vector<std::string>> known;
    std::optional<Fight> fresh;
    for (const auto *line : order) {
        if (out.ways.size() == WAYS)
            break;
        if ((looking.most > 0 && out.ways.size() == looking.most) || (looking.stop && looking.stop())) {
            out.more = true; // a line is left that may make room
            break;
        }
        Lines going{line};
        auto ids = line->rules;
        auto then = without(ids, false);
        if (!then) {
            going = fight.room(*line, GOING);
            ids.clear();
            for (const auto *one : going)
                ids.insert(ids.end(), one->rules.begin(), one->rules.end());
            if (!ids.empty())
                then = without(ids, false);
            auto sorted = ids;
            std::sort(sorted.begin(), sorted.end());
            if (!then || known.count(sorted)) {
                going = {line};
                ids = line->rules;
                then.reset();
            }
        }
        if (!then && !fresh) // what was learnt from room is not asked again: the solver answers a little differently from other places
            fresh.emplace(sketch, added, lines);
        while (!then && going.size() < GOING) {
            const auto more = fresh->against(ids);
            if (more.empty())
                break;
            going.push_back(*std::max_element(more.begin(), more.end()));
            ids.insert(ids.end(), going.back()->rules.begin(), going.back()->rules.end());
            then = without(ids, false);
        }
        std::sort(going.begin(), going.end(), std::greater<>());
        auto sorted = ids;
        std::sort(sorted.begin(), sorted.end());
        if (!then || !known.insert(std::move(sorted)).second)
            continue;
        std::vector<std::string> texts;
        for (const auto *one : going)
            texts.push_back(inside(*one));
        out.ways.push_back({std::move(ids), list(texts, texts.size()), std::move(*then)});
    }
    // None was found: the quick solver may not reach what is left when a line goes, such as a triangle whose side is made shorter
    // than the other two allow, so that the whole chain behind it has to move far (#220). Each line alone is then solved patiently.
    // Only here, so that the ways of every other clash stay as they were.
    if (out.ways.empty() && !out.more)
        for (const auto *line : order) {
            if ((looking.most > 0 && out.ways.size() == looking.most) || (looking.stop && looking.stop())) {
                out.more = true;
                break;
            }
            if (auto then = without(line->rules, true))
                out.ways.push_back({line->rules, inside(*line), std::move(*then)});
        }
    return out;
}

} // namespace sketch
