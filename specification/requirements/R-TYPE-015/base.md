---
id: R-TYPE-015
title: Shrink groups of the Show all tools bar
status: active
version: 0.7.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 15
source: [F-TYPE-3.AC6, F-TYPE-3.C6, SRC-34]
constrained_by: [A-UI-1]
design: [SCR-SHELL-05.E7, SCR-SHELL-05.S4, SCR-SHELL-05.S5, SCR-SHELL-05.I6, SCR-SHELL-05.I7, SCR-SHELL-05.A3]
requires: [R-TYPE-007, R-TYPE-009]
hash: aaf6825aeb3f
---

C1: A-UI-1 MUST show, while "Show all tools" is on, a header button before each group of the toolbar in place of its title: "▾ ‹group›" while the group is open, "▸ ‹group› · ‹n›" with the number of its tools while it is shrunk.
C2: A-UI-1 MUST shrink an open group, or open a shrunk one, when its header is clicked or, with the focus on it, Space or Enter is pressed.
C3: A-UI-1 MUST open the group and shrink every other one when its header is clicked with Option (Alt) held, and open them all when that is done again on the same header.
C4: A-UI-1 MUST NOT show the tools of a shrunk group on the bar or in "More ▾", except an active tool, which shows right after its header until it ends.
C5: A-UI-1 MUST move only tools of open groups into "More ▾", the last group's first, in a submenu per group, and MUST keep the headers of shrunk groups on the bar.
C6: A-UI-1 MUST store the shrunk groups by name in the member's profile at once (R-TYPE-009), apply them in every project and when "Show all tools" is next turned on, and ignore stored names that no group has.
C7: A-UI-1 MUST announce a header with its group, whether it is open or shrunk, and its number of tools.
V1: Shrinking a group frees no room on the bar, or a shrunk group's tools appear in "More ▾".
<!-- file: TC-1.md -->
---
id: TC-1
title: Shrink and open groups
verifies: [C1, C2, C3, C4, C5, C7]
---

Qt Test, shell.

**Given** a 3D print project with Motion and Electronics on, "Show all tools" on, the window 1280 px wide, nothing selected.
**When** the headers are read; "Woodworking", "Motion" and "All crafts" are clicked; then "Electronics" is Option (Alt)-clicked twice; then Motion's header is focused and Space pressed; then a Motion tool is started from command search and Motion is shrunk.
**Then** each group has an open header "▾ ‹group›"; after the clicks those groups read "▸ ‹group› · ‹n›" with their tool counts, every Electronics tool is on the bar, "More ▾" lists no tool of a shrunk group and, if shown, only open groups' tools in submenus by group; the first Option (Alt)-click leaves only Electronics open and the second opens all; Space toggles Motion; the started Motion tool stays visible after "▸ Motion" until it ends; and each header is announced such as "Motion tools, shrunk, 5 tools".
<!-- file: TC-2.md -->
---
id: TC-2
title: Kept for the member
verifies: [C6]
---

Qt Test, shell.

**Given** the project above with Woodworking and Motion shrunk, and a profile holding also the name "Laser", which no group has.
**When** "Show all tools" is turned off and on; then another project is opened.
**Then** the member's profile lists the shrunk groups as soon as they are clicked; Woodworking and Motion are still shrunk after turning "Show all tools" on again and in the other project; and "Laser" changes nothing and causes no error.
<!-- file: prose.md -->
**Requirement.** While "Show all tools" shows every tool grouped by craft, each group's title is a header that shrinks the group to its name and its number of tools, or opens it again. Option (Alt) + click keeps only that group open. Shrunk groups take no tools onto the bar or into "More ▾", which only collects open tools that did not fit, so a member keeps the group they work with in full. An active tool of a shrunk group still shows after its header. The shrunk groups belong to the member and hold in every project.

With tool sets on and "Show all tools" off, the switcher already shows one set at a time (R-TYPE-006), so nothing shrinks there.

**Rationale.** With several crafts showing, the bar overflows on a laptop and the wanted tools land in "More ▾" (SRC-34). The choice is the member's, as "Show all tools" is.

**Verification.** Qt Test with the shipped tools in a narrow window.
