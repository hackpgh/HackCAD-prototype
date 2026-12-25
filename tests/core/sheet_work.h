// A part on a sheet, and picking the edges that its views show.
#pragma once

#include "core/json.h"

#include <cmath>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "drawing_parts.h"
#include "drawing_work.h"

namespace drawings {

/** A part on a sheet at 1:2 with a top view, a front view and an isometric one. */
struct Sheet : commands::Work {
    explicit Sheet(const std::vector<std::string> &part, const std::string &scale = "0.5")
        : Sheet(part, std::stod(scale), view_at("front", 80, 60) + "," + view_at("top", 80, 130) + "," + view_at("iso", 220, 140), "A4") {}
    Sheet(const std::vector<std::string> &part, double scale, const std::string &views, const std::string &size) {
        for (const auto &command : part)
            good(command);
        good(add_sheet_of(size, scale, views));
    }

    /** The name of what can be picked in a view and passes a test of its form and numbers on paper; the numbers from its middle. */
    template <typename Test> std::string pick(const std::string &kind, Test test) const {
        const auto edges = drawings::read(model(), "sheet_edges", R"({"sheet":"sheet-1"})");
        const auto place = view(sheet(model(), "sheet-1"), kind);
        for (const auto &one : array(edges, "views"))
            if (text(one, "view") == kind)
                for (const auto &item : array(one, "items")) {
                    std::vector<double> numbers;
                    for (const auto &n : array(item, "numbers"))
                        numbers.push_back(*n.as<double>());
                    numbers[0] -= number(place, "x");
                    numbers[1] -= number(place, "y");
                    if (text(item, "form") == "line") {
                        numbers[2] -= number(place, "x");
                        numbers[3] -= number(place, "y");
                    }
                    if (test(text(item, "form"), numbers))
                        return json::write(*item.member("of"));
                }
        ADD_FAILURE() << "nothing to pick in " << json::write(edges);
        return "{}";
    }
    /** A straight edge of a view through two places from its middle, on paper, whichever way it runs. */
    std::string line(const std::string &kind, double x1, double y1, double x2, double y2) const {
        return pick(kind, [&](const std::string &form, const std::vector<double> &n) {
            const auto close = [&](double a, double b, double c, double d) {
                return std::hypot(n[0] - a, n[1] - b) < CLOSE && std::hypot(n[2] - c, n[3] - d) < CLOSE;
            };
            return form == "line" && (close(x1, y1, x2, y2) || close(x2, y2, x1, y1));
        });
    }
    std::string round(const std::string &kind, const std::string &wanted) const {
        return pick(kind, [&](const std::string &form, const auto &) { return form == wanted; });
    }
    std::string add(const std::string &kind, const std::string &of, double x = 80, double y = 160) {
        return run(commands::make("add_dimension", R"({"sheet":"sheet-1","view":")" + kind + R"(","of":[)" + of + R"(],"at":{"x":)" + std::to_string(x) +
                                             R"(,"y":)" + std::to_string(y) + "}}"));
    }
    json::Array dimensions(const std::string &more = "") const {
        return array(drawings::read(model(), "sheet", R"({"sheet":"sheet-1")" + more + "}"), "dimensions");
    }
    /** What the label of the newest dimension says. */
    std::string label() const {
        const auto all = dimensions();
        return all.empty() ? "none" : text(all.back(), "text");
    }
};

} // namespace drawings
