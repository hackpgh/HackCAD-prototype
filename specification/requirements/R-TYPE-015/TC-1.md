---
id: TC-1
title: Shrink and open groups
verifies: [C1, C2, C3, C4, C5, C7]
---

Qt Test, shell.

**Given** a 3D print project with Motion and Electronics on, "Show all tools" on, the window 1280 px wide, nothing selected.
**When** the headers are read; "Woodworking", "Motion" and "All crafts" are clicked; then "Electronics" is Option (Alt)-clicked twice; then Motion's header is focused and Space pressed; then a Motion tool is started from command search and Motion is shrunk.
**Then** each group has an open header "▾ ‹group›"; after the clicks those groups read "▸ ‹group› · ‹n›" with their tool counts (a long name may be shortened with "…"), "More ▾" lists no tool of a shrunk group and, if shown, only open groups' tools in submenus by group; the first Option (Alt)-click leaves only Electronics open, with every one of its tools on the bar and no "More ▾", and the second opens all; Space toggles Motion; the started Motion tool stays visible after "▸ Motion" until it ends; and each header is announced such as "Motion tools, shrunk, 5 tools".
