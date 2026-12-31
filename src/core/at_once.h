/**
 * @file
 * A view that can be read beside the window (core/queries.h), read at once.
 */
#pragma once

#include "core/queries.h"
#include "core/session.h"

namespace core {

/** A view that reads at once what another reads apart. */
template <ReadApart READ> json::Value at_once(const Session &session, const json::Value &args) {
    return READ(*session.document().snapshot(), args, [] { return false; });
}

} // namespace core
