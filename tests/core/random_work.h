// Changes to a project that look random but are the same for the same seed, so that two programs can make the same ones.
#pragma once

#include "core/session.h"

#include <random>
#include <stdexcept>
#include <string>

class RandomWork {
  public:
    explicit RandomWork(unsigned seed) : random_(seed) {}

    // Makes one change and returns its ID once it is reported as done.
    std::string step(core::Session &session) {
        const auto id = "r" + std::to_string(++count_);
        const auto &document = session.document();
        const auto choice = random_() % 10;
        if (choice == 0 && document.next_step(true)) {
            session.undo();
            return id + "-undo";
        }
        if (choice <= 2 && document.next_step(false)) {
            session.redo();
            return id + "-redo";
        }
        const auto result = session.execute(command(id, *document.snapshot()));
        if (const auto *refusal = std::get_if<core::Refusal>(&result))
            throw std::runtime_error(refusal->reason);
        return id;
    }

  private:
    std::string command(const std::string &id, const core::Model &model) {
        const auto make = [&](const std::string &type, const std::string &args, const std::string &more = "") {
            return R"({"schema":1,"id":")" + id + R"(","type":")" + type + R"(","args":{)" + args + "}" + more + "}";
        };
        if (model.parts.empty() || (model.parts.size() < 5 && random_() % 10 == 0))
            return make("create_part", R"("name":"Part )" + id + "\"");
        const auto &part = *model.parts[random_() % model.parts.size()];
        const auto size = std::to_string(1 + random_() % 100) + "." + std::to_string(random_() % 100);
        if (part.features.empty() || random_() % 4 == 0)
            return make("add_extrude", R"("part":")" + part.id + R"(","width":)" + size + R"(,"depth":3,"distance":4)");
        const auto feature = R"("feature":")" + part.features[random_() % part.features.size()]->id + "\"";
        if (random_() % 5 == 0)
            return make("delete_feature", feature);
        // Often the same group twice, as in a drag.
        return make("edit_extrude", feature + R"(,"distance":)" + size,
                    random_() % 2 ? R"(,"group":"drag )" + std::to_string(count_ / 8) + "\"" : "");
    }

    std::mt19937 random_; // gives the same numbers on every system, unlike the distributions of the library
    int count_ = 0;
};
