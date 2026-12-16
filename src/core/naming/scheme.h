/**
 * @file
 * The versions of the rules by which parts are named, and how stored names follow when a rule changes (R-HIST-004.C11).
 */
#pragma once

#include "core/json.h"

#include <string>
#include <vector>

namespace naming {

/** The versions of the naming rules. Names without a version, from before this folder, are of version 0. */
struct Scheme {
    /** Step N turns the name of one face from version N into version N + 1. */
    std::vector<std::string (*)(const std::string &)> upgrades;

    /** The version of the names that are made. */
    int version() const { return static_cast<int>(upgrades.size()); }
};

/**
 * The rules of this HackCAD. To change a rule, add a step here and to the file format too, because an older HackCAD
 * would not find the new names.
 */
const Scheme &current_scheme();

/** Upgrades every stored name in a document, a command or a line of the journal. An edge is upgraded face by face. */
void upgrade_names(json::Value &value, int from, const Scheme &scheme = current_scheme());

/** The version that a member `naming` gives; 0 when it is missing. */
int scheme_in(const json::Value *naming);

} // namespace naming
