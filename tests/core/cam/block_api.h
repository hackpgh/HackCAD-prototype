// A block with one cut around it, behind the C interface, for the tests of the simulation and of the files for the machine.
#pragma once

#include "../commands.h"
#include "cam_work.h"
#include "hackcad/hc_api.h"
#include "one_cut.h"
#include "simulated.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <utility>

namespace cam_work {

inline double number(const json::Value &object, const char *name) { return *object.member(name)->as<double>(); }

struct Freed {
    void operator()(hc_context *one) const { hc_destroy(one); }
    void operator()(hc_simulation *one) const { hc_free_simulation(one); }
    void operator()(hc_mesh *one) const { hc_free_mesh(one); }
    void operator()(hc_post *one) const { hc_free_post(one); }
};
using Taken = std::unique_ptr<hc_simulation, Freed>;

inline json::Value checked(const char *text, const char *definition) {
    auto parsed = json::parse(text);
    EXPECT_TRUE(parsed) << text;
    EXPECT_EQ(schema::check(*parsed, *schema::definition(definition)).value_or(""), "") << text;
    return *std::move(parsed);
}

/** A block whose outline is cut out of its blank. */
class Block {
  public:
    Block() : context_(hc_create()) {
        run(commands::part("Block"));
        run(commands::extrude("part-1", 60, 40, 10));
        auto job = Mill::job_args("extrude-1", known_machine());
        job.emplace("material", text("softwood"));
        run(command("add_job", std::move(job)));
        run(command("add_operation", {{"setup", text("setup-1")}, {"type", text("contour")}, {"geometry", {json::Array{side_of("extrude-1", 1), side_of("extrude-1", 2), side_of("extrude-1", 3), side_of("extrude-1", 4)}}}}));
        run(command("change_operation", with_bit("operation-1", flat(6), cutting({{"side", text("outside")}, {"tabs", tabs(4, 6, 3)}}))));
        EXPECT_EQ(hc_wait_rebuild(context_.get(), 60000), HC_OK) << hc_last_error();
    }
    void run(const std::string &one) { EXPECT_EQ(hc_execute(context_.get(), one.c_str(), nullptr), HC_OK) << one << ": " << hc_last_error(); }

    static std::string request(const std::string &job = "job-1") { return json::write({json::Object{{"job", text(job)}, {"machines", {json::Array{cam::to_json(known_machine())}}}}}); }
    Taken take() {
        hc_simulation *taken = nullptr;
        EXPECT_EQ(hc_take_simulation(context_.get(), request().c_str(), &taken), HC_OK) << hc_last_error();
        return Taken(taken);
    }
    /** What the view `jobs` says of a simulation with a key. */
    std::string shown(const std::string &key) {
        const json::Value args{json::Object{{"machines", {json::Array{cam::to_json(known_machine())}}}, {"simulated", {json::Object{{"job-1", text(key)}}}}}};
        const char *answer = nullptr;
        EXPECT_EQ(hc_query(context_.get(), "jobs", json::write(args).c_str(), &answer), HC_OK) << hc_last_error();
        return word(list(checked(answer, "view:jobs"), "jobs").at(0), "simulation");
    }
    hc_context *context() { return context_.get(); }

  private:
    std::unique_ptr<hc_context, Freed> context_;
};

inline json::Value simulated(hc_simulation *taken, hc_simulation_progress progress = nullptr, void *user = nullptr) {
    const char *report = nullptr;
    EXPECT_EQ(hc_run_simulation(taken, progress, user, &report), HC_OK) << hc_last_error();
    return checked(report, "simulation_report");
}

} // namespace cam_work
