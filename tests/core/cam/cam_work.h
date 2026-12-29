// Machines, a board on a machine, and what the views `jobs` and `job_plan` say of it, for the tests of machining.
#pragma once

#include "../cut_list/cut_list_work.h"
#include "core/cam/cam.h"
#include "core/cam/machine.h"
#include "core/profiles.h"

#include <array>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace cam_work {

namespace cam = core::cam;
using cut_list_work::command;
using cut_list_work::INCH;
using cut_list_work::text;

inline std::string word(const json::Value &object, const char *name) { return *object.member(name)->as<std::string>(); }
inline const json::Array &list(const json::Value &object, const char *name) { return *object.member(name)->as<json::Array>(); }
inline json::Value num(double number) { return {number}; }
inline json::Value xy(double x, double y) { return {json::Object{{"x", {x}}, {"y", {y}}}}; }
inline json::Value ref(const std::string &id, const std::string &name) { return {json::Object{{"id", text(id)}, {"name", text(name)}}}; }
inline json::Value margin(double mm) { return {json::Object{{"kind", text("margin")}, {"margin", {mm}}}}; }
inline json::Value zero(const std::string &height, const std::string &place) { return {json::Object{{"height", text(height)}, {"place", text(place)}}}; }

/** The name of the face on top of a board or of a side of it, which its sketch gave. */
inline json::Value top_of(const std::string &body) {
    return {json::Object{{"face", {json::Object{{"feature", text(body)}, {"path", text(body + "/region(line-1,line-2,line-3,line-4)/end")}}}}}};
}
inline json::Value side_of(const std::string &body, int line) {
    return {json::Object{{"face", {json::Object{{"feature", text(body)}, {"path", text(body + "/line-" + std::to_string(line) + "/side")}}}}}};
}

/** The built-in machines, or those with a file of the space. */
inline cam::Machines machines(const std::string &file = {}) {
    std::vector<core::ProfileFile> files;
    if (!file.empty())
        files.push_back(core::ProfileFile{"mill.json", file});
    return cam::make_machines(files);
}
inline cam::Machine shapeoko() { return *cam::find(machines().machines, "shapeoko-3-xl"); }

/** The machine of R-CAM-002 TC-1. */
inline cam::Machine wide() {
    auto machine = shapeoko();
    machine.travel = {838, 431, 76};
    return machine;
}

struct Mill : cut_list_work::Bench {
    /** A view of the module, checked against the schema. */
    json::Value read(const std::string &name, const json::Value &args) const {
        EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
        for (const auto &one : cam::views())
            if (one.name == name) {
                auto result = one.read(*this, args);
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
                return result;
            }
        throw std::runtime_error("no view " + name);
    }

    /** What `add_job` takes for a body on a machine. */
    static json::Object job_args(const std::string &body, const cam::Machine &machine) {
        json::Object args{{"machine", ref(machine.id, machine.name)}, {"body", text(body)}};
        if (machine.travel[0] && machine.travel[1])
            args.emplace("travel", xy(*machine.travel[0], *machine.travel[1]));
        return args;
    }
    std::string add_job(const std::string &body, const cam::Machine &machine = shapeoko(), json::Object more = {}) {
        more.merge(job_args(body, machine));
        return params_fixtures::refusal(*this, command("add_job", std::move(more)));
    }
    void good(const std::string &type, json::Object args) { params_fixtures::run(*this, command(type, std::move(args))); }
    std::string refused(const std::string &type, json::Object args) { return params_fixtures::refusal(*this, command(type, std::move(args))); }

    const cam::Job &job(std::size_t place = 0) const { return *document().snapshot()->jobs.at(place); }

    /** One job of the view `jobs`. */
    json::Value shown(const std::vector<cam::Machine> &known, json::Object args = {}, std::size_t place = 0) const {
        json::Array files;
        for (const auto &one : known)
            files.push_back(cam::to_json(one));
        args.insert_or_assign("machines", json::Value{std::move(files)});
        return cam_work::list(read("jobs", {std::move(args)}), "jobs").at(place);
    }
};

} // namespace cam_work
