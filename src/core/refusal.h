/**
 * @file
 * The answer of everything that can say no.
 */
#pragma once

#include <string>

namespace core {

/** Why something was refused, in plain words, with the name of the field. */
struct Refusal {
    std::string reason;
};

} // namespace core
