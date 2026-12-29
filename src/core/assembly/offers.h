/**
 * @file
 * The joints that HackCAD offers for a library part dropped on another one (R-ASM-006 C1 to C5): the view `mate_offers` tries the holes,
 * the shaft or the flat face under the pointer, and the command `accept_offer` sets the part there and joins it, in one step.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace assembly {

std::vector<core::Command> offer_commands();
std::vector<core::NamedView> offer_views();
std::vector<core::ApartView> offer_apart_views();

} // namespace assembly
