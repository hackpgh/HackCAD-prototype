---
id: R-TYPE-015
title: Shrink groups of the Show all tools bar
status: active
version: 0.14.11
rev: 2
page: REQ.TYPE
slot: reqs
order: 15
source: [F-TYPE-3.AC6, F-TYPE-3.C6, SRC-34]
constrained_by: [A-UI-1]
design: [SCR-SHELL-05.E7, SCR-SHELL-05.S4, SCR-SHELL-05.S5, SCR-SHELL-05.I6, SCR-SHELL-05.I7, SCR-SHELL-05.A3]
requires: [R-TYPE-007, R-TYPE-009]
hash: c74de1d1f58f
refs: [A-UI-1, R-TYPE-009]
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST show, while "Show all tools" is on, a header button before each group of the toolbar in place of its title: "▾ ‹group›" while the group is open, "▸ ‹group› · ‹n›" with the number of its tools while it is shrunk. Where the bar is too narrow for a name, it is shortened with "…", the number stays as long as the width allows, and the tooltip has the whole name.
C2: A-UI-1 MUST shrink an open group, or open a shrunk one, when its header is clicked or, with the focus on it, Space or Enter is pressed.
C3: A-UI-1 MUST open the group and shrink every other one when its header is clicked, or Enter is pressed on it, with Option (Alt) held, and open them all when that is done again on the same header.
C4: A-UI-1 MUST NOT show the tools of a shrunk group on the bar or in "More ▾", except an active tool, which shows right after its header until it ends.
C5: A-UI-1 MUST move only tools of open groups into "More ▾", the last group's first, in a submenu per group, and MUST keep the headers of all groups on the bar. The names of shrunk groups MUST get shorter, down to about six letters, before a tool of an open group moves.
C6: A-UI-1 MUST store the shrunk groups by name in the member's profile at once (R-TYPE-009), apply them in every project and when "Show all tools" is next turned on, and ignore stored names that no group has.
C7: A-UI-1 MUST announce a header with its group, whether it is open or shrunk, and its number of tools.
C8: A-UI-1 MUST show on the bar the tools of a group opened by its header: while one of them would move into "More ▾", the open groups before it MUST shrink too, the nearest first, and the shrunk groups are stored as for a click (C6).
V1: Shrinking a group frees no room on the bar, or a shrunk group's tools appear in "More ▾".
