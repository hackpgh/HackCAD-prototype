// Writes commands for tests, each with an ID of its own.
#pragma once

#include <string>

namespace commands {

inline std::string make(const std::string &type, const std::string &args, const std::string &group = "") {
    static int last = 0;
    return R"({"schema":1,"id":"t)" + std::to_string(++last) + R"(","type":")" + type + R"(","args":)" + args +
           (group.empty() ? "" : R"(,"group":")" + group + "\"") + "}";
}

inline std::string part(const std::string &name) { return make("create_part", R"({"name":")" + name + "\"}"); }

inline std::string extrude(const std::string &part, double width, double depth, double distance) {
    return make("add_extrude", R"({"part":")" + part + R"(","width":)" + std::to_string(width) + R"(,"depth":)" +
                                   std::to_string(depth) + R"(,"distance":)" + std::to_string(distance) + "}");
}

inline std::string distance(const std::string &feature, double value, const std::string &group = "") {
    return make("edit_extrude", R"({"feature":")" + feature + R"(","distance":)" + std::to_string(value) + "}", group);
}

} // namespace commands
