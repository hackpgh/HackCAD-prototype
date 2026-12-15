---
id: R-TYPE-008
title: Command search
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 8
source: [F-TYPE-3.AC5, F-TYPE-3.C5, F-TYPE-1.AC4, SRC-16#p4, SRC-16#p35, SRC-18#p30]
constrained_by: [A-UI-1]
design: [SCR-SHELL-03]
requires: [R-TYPE-006]
hash: f909ac8243c8
pins: [specification@0.5.0]
---

C1: A-UI-1 MUST open command search with Ctrl/Cmd+K and from the search field, from every workspace.
C2: A-UI-1 MUST search the names, descriptions and alternative names of all tools of all types, and library items, settings and help topics, and update the results within 100 ms of each key.
C3: A-UI-1 MUST rank an exact name first, then names that begin with the text, then other matches; tools that can run now come before those that cannot.
C4: A-UI-1 MUST show each tool's shortcut, and the project type or workspace it belongs to when that is not the current one.
C5: A-UI-1 MUST run the chosen tool, opening its workspace first when needed, or say what must be selected.
C6: A-UI-1 MUST NOT change the project type or tool sets when a tool of another type is run.
C7: A-UI-1 MUST show the member's last five tools when nothing is typed, and "Browse all tools" when nothing matches.
V1: Every registered tool is found by its exact name in a project of each type.
<!-- file: TC-1.md -->
---
id: TC-1
title: Every tool is found
verifies: [C2, C3, C6]
---

Qt Test, shell.

**Given** a project of each type.
**When** the exact name of each registered tool is typed, then "fil"; and a woodworking tool is run in a 3D print project.
**Then** each tool is the first result for its name; "fil" gives Fillet first; results show within 100 ms; and the project's type and tool sets are unchanged.
<!-- file: TC-2.md -->
---
id: TC-2
title: Open, run, ask
verifies: [C1, C4, C5]
---

Qt Test, shell.

**Given** the Drawing workspace with nothing selected.
**When** Ctrl/Cmd+K is pressed, "fillet" is typed and Enter is pressed.
**Then** the result shows F and "Model"; the Model workspace opens; and the hint bar asks for an edge.
<!-- file: TC-3.md -->
---
id: TC-3
title: Nothing typed, nothing found
verifies: [C7]
---

Qt Test, shell.

**Given** a member who used Sketch, Extrude, Fillet, Shell, Hole and Pattern in this order.
**When** search is opened, and then "qqq" is typed.
**Then** it lists Pattern, Hole, Shell, Fillet and Extrude; then "Nothing matches “qqq”" with "Browse all tools".
<!-- file: prose.md -->
**Requirement.** Ctrl/Cmd+K opens a search over every tool of every type, library items, settings and help topics. Results update within 0.1 seconds of each key. An exact name comes first, then names that start with the text, then the rest; tools that can be used now come before those that cannot. Each tool shows its shortcut, and its type or workspace if that is not the current one. Choosing a tool runs it, moving to its workspace if needed, or says what to select first. Using a tool from another type does not change the project's type or tool sets. With nothing typed, the last five tools show; with no match, "Browse all tools" is offered.

The sources describe the search (SRC-16#p4), but the plan names it in no draft. It is built with the shell because it is how every tool stays reachable from every type.

**Rationale.** Tools can be hidden only if they are easy to find.

**Verification.** Qt Test over the whole tool register.
