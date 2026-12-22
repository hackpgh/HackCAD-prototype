---
id: R-APP-016
title: Hint bar and first actions
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 16
source: [F-APP-4.AC1, F-APP-4.C1, F-APP-4.C3, F-APP-4.C4, SRC-16#p5, SRC-16#p10, SRC-16#p11]
constrained_by: [A-HELP-1, A-UI-1]
design: [SCR-HELP-01, UXR-SHELL-006, UXR-SHELL-001.C2]
requires: [R-TYPE-004]
hash: a654cebc8c24
pins: [specification@0.12.6]
---

C1: A-HELP-1 MUST give exactly one hint for the active tool, its state and the selection: one sentence that names the next action, with its shortcut when it has one.
C2: A-UI-1 MUST change the hint within 100 ms of the action it asks for being done.
C3: A-HELP-1 MUST have a hint for every state of every registered tool and for every workspace with no tool active.
C4: A-UI-1 MUST ask for the pick in the hint bar when a tool is started without what it needs.
C5: A-UI-1 MUST show, in every empty panel, tree and list, what it is for and the first action to take.
C6: A-HELP-1 MUST give a one-line reason with every value that HackCAD recommends, and A-UI-1 MUST show it under the value.
C7: A-UI-1 MUST let a tool put up to three choice buttons in the hint bar.
V1: A test that walks the tool register finds no tool state without a hint.
<!-- file: TC-1.md -->
---
id: TC-1
title: No state without a hint
verifies: [C1, C3]
---

GoogleTest over the register of tools and workspaces.

**Given** every registered tool with its declared states, and every workspace.
**When** the hint for each is requested.
**Then** each gives one sentence of at most 90 characters, and each tool with a shortcut includes it in its first hint.
<!-- file: TC-2.md -->
---
id: TC-2
title: The hint moves on
verifies: [C2, C4]
---

Qt Test, shell.

**Given** an empty project with nothing selected.
**When** S is pressed; then the Top plane is clicked; then Extrude is started with nothing selected.
**Then** the hint asks for a plane or face; within 100 ms of the click it names the first drawing action; and Extrude asks for a profile with no dialog open.
<!-- file: TC-3.md -->
---
id: TC-3
title: Empty panels, reasons and choices
verifies: [C5, C6, C7]
---

Qt Test, shell.

**Given** a new project, and a test tool that recommends the value 3 with the reason "fits the M3 screw" and offers the choices "Yes", "No" and "Always".
**When** every panel in each workspace is opened, and then the tool is started.
**Then** every empty panel has a text of at least two words and an action; "fits the M3 screw" is under the value; and the three buttons are in the hint bar and report the one that is clicked.
<!-- file: prose.md -->
**Requirement.** The hint bar always shows one sentence on what to do next, with the shortcut: "Click a face to sketch on it · S". It depends on the active tool, how far the member has got and what is selected, and it moves on within 0.1 seconds of the action being done. Every tool state and every workspace has a hint. A tool started without a selection asks for it here rather than opening an empty dialog. Empty panels say what they are for and what to do first, such as "No parts yet · Drag stock from the library". Every recommended value has a one-line reason under it. A tool may place up to three choices in the bar, such as "Select the matching one too?" (three is assumed).

Shortening and hiding hints as a member learns is R-TYPE-014.

**Rationale.** New members leave when they do not know the next step (AP-2).

**Verification.** A completeness test over the tool register, and Qt Test of the bar.
