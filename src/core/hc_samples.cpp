/**
 * @file
 * Sample projects through the C interface (R-LIB-011): what a project offers, publishing it, reading the galleries and approving.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/hc_support.h"
#include "core/library/samples.h"

#include <chrono>
#include <string>
#include <variant>

using hc_support::fail;
using hc_support::no_document;
using hc_support::read_object;
using hc_support::run;

namespace {

/** The texts these calls gave last on this thread. */
thread_local std::string offered, published, shelf_text;

std::string text_of(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

bool flag(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    return !member || !member->as<bool>() || *member->as<bool>();
}

} // namespace

hc_status hc_sample_offer(hc_context *context, const char **offer) {
    if (offer)
        *offer = nullptr;
    if (!context || !offer)
        return fail(HC_BAD_ARGUMENT, "hc_sample_offer needs a context and a place for the answer.");
    if (!context->session)
        return no_document();
    return run([&] {
        offered = json::write(library::to_json(library::offer_of(*context->session->document().snapshot())));
        *offer = offered.c_str();
        return HC_OK;
    });
}

hc_status hc_publish_sample(hc_context *context, const char *publishing, const char **state) {
    if (state)
        *state = nullptr;
    if (!context || !publishing)
        return fail(HC_BAD_ARGUMENT, "Publishing a sample needs a context and where it goes.");
    if (!context->session)
        return no_document();
    return run([&] {
        json::Value given;
        if (const auto problem = read_object(publishing, "sample_publishing", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        const auto done = library::publish_sample(*context->session->document().snapshot(),
                                                  {.folder = text_of(given, "folder"),
                                                   .space = *given.member("space")->as<bool>(),
                                                   .who = text_of(given, "who"),
                                                   .date = text_of(given, "date"),
                                                   .title = text_of(given, "title"),
                                                   .description = text_of(given, "description"),
                                                   .type = text_of(given, "type"),
                                                   .picture = text_of(given, "picture"),
                                                   .plates = flag(given, "plates"),
                                                   .pin_map = flag(given, "pinMap")});
        if (const auto *refusal = std::get_if<core::Refusal>(&done))
            return fail(HC_BAD_COMMAND, refusal->reason.c_str());
        published = std::get<std::string>(done);
        if (state)
            *state = published.c_str();
        return HC_OK;
    });
}

hc_status hc_read_samples(const char *reading, const char **samples) {
    if (samples)
        *samples = nullptr;
    if (!reading || !samples)
        return fail(HC_BAD_ARGUMENT, "Reading the samples needs where they are and a place for the answer.");
    return run([&] {
        json::Value given;
        if (const auto problem = read_object(reading, "sample_reading", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        auto patience = std::chrono::milliseconds(5000);
        if (const auto *wait = given.member("patienceMs"))
            patience = std::chrono::milliseconds(static_cast<long long>(*wait->as<double>()));
        shelf_text = json::write(library::to_json(library::read_samples(text_of(given, "space"), text_of(given, "member"), text_of(given, "who"), patience)));
        *samples = shelf_text.c_str();
        return HC_OK;
    });
}

hc_status hc_change_samples(const char *change) {
    if (!change)
        return fail(HC_BAD_ARGUMENT, "A change of the samples needs the change.");
    return run([&] {
        json::Value given;
        if (const auto problem = read_object(change, "sample_change", given))
            return fail(HC_BAD_COMMAND, problem->c_str());
        const auto space = text_of(given, "space"), id = text_of(given, "id");
        const auto refused = text_of(given, "do") == "approve" ? library::approve_sample(space, id)
                                                               : library::return_sample(space, id, text_of(given, "reason"));
        return refused ? fail(HC_BAD_COMMAND, refused->reason.c_str()) : HC_OK;
    });
}
