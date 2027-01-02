/**
 * @file
 * Sample projects (R-LIB-011): whole projects with a title, a description, an owner, a picture and a type, which a member
 * publishes to the space's gallery or to their own, and which the start screen offers to start from. Each is a folder
 * `samples/<id>/` of `sample.json`, `sample.hackcad` and `picture.png`; one that waits for the admin's approval is in
 * `sample-requests/<id>/` of the space (C3, as R-LIB-008). A sample file is only ever read once it is published (C5).
 */
#pragma once

#include "core/json.h"
#include "core/model.h"
#include "core/refusal.h"

#include <chrono>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace library {

/** The folders of samples in a space or a member's folder, and of the samples that wait for approval in a space. */
inline constexpr std::string_view SAMPLES = "samples", SAMPLE_REQUESTS = "sample-requests";

/** One sample, as the gallery shows it. */
struct Sample {
    std::string id, title, description, owner, type, date;
    std::vector<std::string> includes; ///< `linked`, `plates`, `pinMap`: what it has besides its parts.
    std::string origin = "builtin";    ///< `builtin`, `space` or `mine`.
    std::string state = "shown";       ///< `shown`; a request: `waiting` or `returned`.
    std::string reason;                ///< Why it was returned.
    std::string file;                  ///< The project file; empty for a built-in one, which is a starter.
    std::string picture;               ///< The picture file; of a built-in one the name of a drawn picture.
};

/** What a project has that a sample may leave out or must copy (DLG-LIB-02 E3, S2). */
struct SampleOffer {
    bool plates = false;  ///< Print plates.
    bool pin_map = false; ///< The netlist and the layouts of the circuit.
    bool motion_study = false; ///< A motion study.
    std::vector<std::string> linked; ///< The files that parts were imported from; their shapes are in the project.
};

/** What a project has to offer. */
SampleOffer offer_of(const core::Model &model);

/** How a project is published as a sample. */
struct SamplePublishing {
    std::string folder;       ///< The space folder, or the member's.
    bool space = false;       ///< To the space's gallery; else to the member's own.
    std::string who, date;    ///< The owner, and when.
    std::string title, description, type;
    std::string picture;      ///< A PNG file of the picture; empty for none.
    bool plates = true, pin_map = true; ///< Whether they go along (C2).
};

/**
 * Publishes a project as a sample: a full copy of the model with the shapes of linked files, without the plates or the pin map
 * when they are not wanted, without undo and without any path (C1, C2). Gives `shown`, or `waiting` when the space asks for
 * approval (C3). A title that another member's sample has is refused.
 */
std::variant<std::string, core::Refusal> publish_sample(const core::Model &model, const SamplePublishing &publishing);

/** The samples the start screen offers, with the state of the space (C4, C6). */
struct SampleShelf {
    std::vector<Sample> samples; ///< Built-in ones first, then the space's, then the member's; requests last.
    std::string state = "none";  ///< `none`: no space folder; `reached`; `offline`.
    bool admin = false;          ///< The member may approve the space's requests.
    std::vector<std::string> faults; ///< Samples that could not be read, each a sentence.
};

/**
 * Reads the built-in samples, the space's (within `patience`, C6) and the member's. Requests are there for their owner and for
 * the admin only.
 */
SampleShelf read_samples(const std::string &space, const std::string &member, const std::string &who,
                         std::chrono::milliseconds patience);

/** Puts a request of the space in the gallery, over an earlier version of it. */
std::optional<core::Refusal> approve_sample(const std::string &space, const std::string &id);

/** Gives a request back to its owner with a reason. */
std::optional<core::Refusal> return_sample(const std::string &space, const std::string &id, const std::string &reason);

/** The shelf as `samples` in the schema. */
json::Value to_json(const SampleShelf &shelf);

/** The offer as `sample_offer` in the schema. */
json::Value to_json(const SampleOffer &offer);

/** The ID of a sample with this title: lower-case letters and digits with `-` between words; empty when it has none. */
std::string sample_id(std::string_view title);

} // namespace library
