/**
 * @file
 * The parts of a circuit as a sentence calls them, in the design check and in the wiring list.
 */
#pragma once

#include "core/electronics/netlist.h"
#include "core/electronics/pins.h"
#include "core/model.h"

#include <string>

namespace core::electronics {

/** The model has its parts in the netlist (adopt_parts()), and outlives this. */
class Spoken {
public:
    explicit Spoken(const Model &model) : m_model(model), m_book(model) {}

    /** `mill`, or `mill M2` when several parts are called so. */
    std::string name(const std::string &designator) const;
    /** What a relay is called: `relay`, with its designator when there are more. */
    std::string relay(const std::string &designator) const;

private:
    /** The name that the member gave the body; else that of the library part, in lower case when it is a plain word. */
    std::string plain(const std::string &designator) const;

    const Model &m_model;
    PinBook m_book;
};

} // namespace core::electronics
