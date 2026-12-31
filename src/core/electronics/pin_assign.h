/**
 * @file
 * A pin of a part put onto a pin of a controller, as the pin map does it (R-ELEC-032 C2, C6): checked against what the maker states,
 * moved when it was on another pin, and led over an ADC module, which is added, when the controller has no analog input free.
 */
#pragma once

#include "core/commands.h"
#include "core/electronics/pins.h"
#include "core/model.h"
#include "core/refusal.h"

#include <cstddef>
#include <optional>
#include <string>
#include <variant>

namespace core::electronics {

/** The ID of the library part that is added for analog parts. */
inline constexpr const char *ADC = "ads1115-adc";

/**
 * Connects `pin` to `to`: a pin of a controller, or a controller alone, which takes the first free pin that fits, or an ADC for an
 * analog part when there is none. What was on another pin of a controller moves with its wires. The answer is the pin it is on now; what
 * else was done is in the notices of `result`, whose model has its parts already (adopt_parts()) and is spent when this is refused.
 */
std::variant<std::string, Refusal> assign(Applied &result, const std::string &pin, const std::string &to);

/** Takes a pin off the pin of a controller that it is on. */
std::optional<Refusal> unassign(Applied &result, const std::string &pin);

/** The pin of a controller that gives the voltage of its signals, and its first ground; empty when it has none. */
std::string supply_pin(const PinBook &book, const Part &controller);
std::string ground_pin(const PinBook &book, const Part &controller);

/** Connects two pins that carry the supply or the ground, unless they are one net already. */
std::optional<Refusal> feed(Model &model, const std::string &from, const std::string &to);

/** How many connections the boards of the project do not make yet: the airwires of milled boards and the open ones of proto boards. */
std::size_t to_route(const Model &model);

/** To_route as a sentence: `4 connections are still to route.`; empty when there are none. */
std::string to_route_notice(const Model &model);

} // namespace core::electronics
