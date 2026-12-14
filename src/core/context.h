/**
 * @file
 * What is behind the handle a shell holds. Here and not in hc_api.cpp, so that a test can put in a command that fails.
 */
#pragma once

#include "core/document.h"

#include <optional>
#include <string>

/** The document of a shell, and the texts it was given pointers to. */
struct hc_context {
    std::optional<core::Document> document{std::in_place}; ///< Nothing after hc_close().
    std::string events;                                    ///< What hc_poll_events() gave last.
};
