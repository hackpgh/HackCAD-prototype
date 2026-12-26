/**
 * @file
 * What is behind the handle a shell holds. Here and not in hc_api.cpp, so that a test can put in a command that fails.
 */
#pragma once

#include "core/eval/preview.h"
#include "core/eval/worker.h"
#include "core/library/part.h"
#include "core/library/search.h"
#include "core/printers.h"
#include "core/profiles.h"
#include "core/queries.h"
#include "core/session.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>

/** The project of a shell, and the texts it was given pointers to. */
struct hc_context {
    core::Recovery recovery;
    std::unique_ptr<core::Session> session = std::make_unique<core::Session>(); ///< Null after hc_close().
    eval::Worker worker;                ///< Rebuilds the model of `session`. One for all documents, one after the other.
    json::Array rebuild_events;         ///< What the worker told and hc_poll_events() has not given yet.
    bool rebuild_waits = false;          ///< hc_execute_later() changed the document, and its rebuild was not asked for yet.
    eval::Previewer previewer;          ///< Computes the ghosts of hc_request_preview() (R-FEAT-008).
    std::optional<eval::Ghost> ghost;   ///< The one that hc_poll_events() told of and hc_take_preview() has not given yet.
    std::string preview;                ///< What hc_take_preview() gave last.
    std::string events;                                                         ///< What hc_poll_events() gave last.
    std::string recoverable;                                                    ///< As hc_list_recoverable() gave it.
    core::SaveState state;                                                      ///< As hc_get_save_state() gave it.
    std::string path;                                                           ///< The same.
    core::ProjectFacts project;                                                 ///< As hc_get_project() gave it.
    std::string outline;                                                        ///< As hc_get_outline() gave it.
    std::string view;                                                           ///< As hc_query() gave it.
    std::string area;                                                           ///< As hc_show_area() gave it.
    std::string length, other_length;                                           ///< As hc_show_length() gave them.
};

/** The project types of a shell. */
struct hc_profiles {
    core::Profiles profiles;
    std::string text; ///< For hc_profiles_text().
};

/** The printer profiles of a shell. */
struct hc_printers {
    core::Printers printers;
    std::string text; ///< For hc_printers_text().
};

/** The stock library of a shell. */
struct hc_stock {
    std::string text; ///< For hc_stock_text().
};

/** The library of a shell, ready to be searched. */
struct hc_library {
    explicit hc_library(library::Library loaded) : library(std::move(loaded)), search(library) {}

    library::Library library;
    library::Search search;
    library::Library requests; ///< The parts of the requests that hc_read_library() found, for hc_request_library().
    std::string text;    ///< For hc_library_text().
    std::string found;   ///< As hc_search_library() gave it last.
    std::string details; ///< As hc_library_details() gave it last.
};
