/**
 * @file
 * What ties a part on a milled board to an opening in the case (R-ELEC-029): the placement of the part keeps it as one of its
 * `case_links`. Either the opening gives the part its place, or the part moves the opening. case_links.h reads and follows them.
 */
#pragma once

#include "core/attach/part_name.h"
#include "core/json.h"

#include <string>
#include <vector>

namespace core::electronics {

/** One part and one opening. */
struct CaseLink {
    attach::PartName opening; ///< An edge of it.
    bool drives = true;       ///< Case → Part: the part follows the opening. Else Part → Case: the opening follows the part.
    bool round = false;       ///< The axis of the part goes through the middle; else the middle of its outline lies there.
    std::string state = {};   ///< Empty while the opening is found; else `likely` or `lost`, and the part stays where it is.
    json::Object unknown = {};
};

/** `case_links` in the schema. */
json::Value to_json(const CaseLink &link);
std::vector<CaseLink> case_links_from(const json::Value *value);

} // namespace core::electronics
