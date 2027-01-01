// The random walk of the document test (R-APP-002 TC-1): what each module of the core offers it, and how it makes one change of
// each step. Each module has its file beside this one, and walks/all.h lists them (as tests/core/examples/ does).
#pragma once

#include "core/json.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "../commands.h"

namespace walks {

/** What a change sees: the document before the step, the number of the step (from 1), chance, and the types of the commands made so far. */
struct Step {
    const core::Model &model;
    std::size_t number;
    std::function<std::size_t(std::size_t)> below; ///< A number from 0 to below the limit.
    const std::set<std::string> &types;
};

/** A part that chance picked, and what was drawn for it before the change was. */
struct Part {
    const core::Part &part;
    std::string arg;      ///< `{"part":"<id>"`, open for more arguments.
    std::string name_arg; ///< `,"name":"Name <n>"}`: a new name, closing the arguments.
    std::string length;   ///< 1 to 100.
    std::string source;   ///< A source of values whose slip is that length.
};

/** A change, or none when what it needs is not there; the walk then keeps what it had. */
using Change = std::function<std::optional<std::string>(const Step &)>;
using PartChange = std::function<std::optional<std::string>(const Step &, const Part &)>;
using FeatureChange = std::function<std::optional<std::string>(const Step &, const Part &, const core::Feature &)>;
/** A change that waits for its turn and then takes the place of the command chance chose. */
using Waiting = std::function<std::optional<std::string>(const Step &, const std::string &chosen)>;

/** A place on the wheel of the changes of a part. A change of the part itself; or, without one, a change of one of its features that
    chance picks; or, without either, the change that a feature of that type makes of itself (Walk::own). */
struct Place {
    std::size_t place;
    PartChange part;
    FeatureChange feature;
};

/** What one module offers the walk. A new change of a part takes the next free place; the places of all modules are 0, 1, 2 … once each. */
struct Walk {
    std::string module;             ///< As core::Module::name.
    std::vector<Change> document;   ///< Changes that need no part: one step in six takes one.
    std::vector<Place> places;      ///< Changes of a part: the other steps take one, when there is a part.
    std::map<std::string, FeatureChange> own; ///< By the type of a feature: what it makes of itself.
    std::vector<Change> scheduled;  ///< Changes at steps of their own, whatever chance says.
    std::vector<Waiting> waiting;   ///< Changes that replace the one chance chose once their turn has come, at a step without a scheduled one.
};

/** Makes the commands of the walk, one a step, from the changes the modules offer; the same seed gives the same commands. */
class Walker {
  public:
    Walker(const std::vector<Walk> &walks, unsigned seed) : random_(seed), walks_(walks) {
        for (const auto &walk : walks_) {
            for (const auto &change : walk.document)
                document_.push_back(&change);
            for (const auto &place : walk.places) {
                if (wheel_.size() <= place.place)
                    wheel_.resize(place.place + 1, nullptr);
                if (wheel_[place.place])
                    throw std::logic_error("Two changes of a part take the place " + std::to_string(place.place) + ", one of " + walk.module + ".");
                wheel_[place.place] = &place;
            }
            for (const auto &[type, change] : walk.own)
                if (!own_.emplace(type, &change).second)
                    throw std::logic_error("Two modules change features of the type " + type + ", one is " + walk.module + ".");
        }
        for (std::size_t place = 0; place < wheel_.size(); ++place)
            if (!wheel_[place])
                throw std::logic_error("No change of a part takes the place " + std::to_string(place) + ".");
    }
    Walker(const Walker &) = delete;
    Walker &operator=(const Walker &) = delete;

    /** The command of the step `number` on the document `model`. */
    std::string next(const core::Model &model, std::size_t number) {
        const auto below = [this](std::size_t limit) -> std::size_t { return random_() % limit; };
        const Step step{model, number, below, types_};
        std::string command = commands::part("Part " + std::to_string(number));
        const auto take = [&](const std::optional<std::string> &change) {
            if (change)
                command = *change;
        };
        if (below(6) == 0) {
            if (!document_.empty())
                take((*document_[document_.size() == 1 ? 0 : below(document_.size())])(step));
        } else if (!model.parts.empty() && !wheel_.empty()) {
            const auto &part = *model.parts[below(model.parts.size())];
            Part chosen{part, R"({"part":")" + part.id + "\"", R"(,"name":"Name )" + std::to_string(below(1000)) + " of step " + std::to_string(number) + "\"}", "", ""};
            const auto &place = *wheel_[below(wheel_.size())];
            chosen.length = std::to_string(1 + below(100));
            chosen.source = R"({"id":"x","name":"X","values":{"slip":)" + chosen.length + "}}";
            if (place.part)
                take(place.part(step, chosen));
            else if (!part.features.empty()) {
                const auto &feature = *part.features[below(part.features.size())];
                if (place.feature)
                    take(place.feature(step, chosen, feature));
                else if (const auto own = own_.find(feature.type); own != own_.end())
                    take((*own->second)(step, chosen, feature));
            }
        }
        // A step has one owner: a scheduled change keeps its step, and otherwise the first waiting change that wants it gets it. The others wait on.
        bool taken = false;
        for (const auto &walk : walks_)
            for (const auto &change : walk.scheduled)
                if (const auto scheduled = change(step)) {
                    command = *scheduled;
                    taken = true;
                }
        for (const auto &walk : walks_)
            for (const auto &change : walk.waiting)
                if (const auto waiting = taken ? std::nullopt : change(step, command)) {
                    command = *waiting;
                    taken = true;
                }
        types_.insert(*json::parse(command)->member("type")->as<std::string>());
        return command;
    }

    /** The types of the commands made so far. */
    const std::set<std::string> &types() const { return types_; }

  private:
    std::mt19937 random_;
    std::vector<Walk> walks_;
    std::vector<const Change *> document_;
    std::vector<const Place *> wheel_;
    std::map<std::string, const FeatureChange *> own_;
    std::set<std::string> types_;
};

} // namespace walks
