---
id: R-APP-025
title: Everything from the keyboard, announced to screen readers
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 25
source: [F-APP-5.AC4, F-APP-5.C4, SRC-15#p58, SRC-16#p34, SRC-16#p35]
constrained_by: [A-UI-1, A-HELP-1]
design: [UXR-SHELL-003, SCR-SHELL-02.A1, SCR-SHELL-02.A2, SCR-SHELL-06.A1, UXR-SHELL-004.C5]
requires: [R-TYPE-004, R-VIEW-003]
hash: 55fb7ab9b3ce
pins: [specification@0.19.7]
---

C1: A-UI-1 MUST make every command available from the keyboard, by a shortcut, a menu or command search.
C2: A-UI-1 MUST follow the focus order toolbar, tree, viewport, properties, timeline, and show a visible focus ring on the focused control.
C3: A-UI-1 MUST step through the faces and edges of the current body with the arrow keys when the viewport has the focus, and select with Enter.
C4: A-UI-1 MUST ignore single-letter shortcuts while a text or value field has the focus.
C5: A-UI-1 MUST give every panel, control and value field an accessible name, and value fields their unit.
C6: A-UI-1 MUST announce the stepped-to geometry ("Top face of Extrude 1") and each tool result ("Extrude 2 added, 12 mm").
C7: A-UI-1 MUST follow the key map in the design, and refuse at build time two commands with the same key in the same context.
V1: A part is made from start screen to saved file without a pointer.
<!-- file: TC-1.md -->
---
id: TC-1
title: A part without a mouse
verifies: [C1, C2, C3]
---

Qt Test sending key events only.

**Given** the start screen.
**When** the script creates a 3D print project, sketches a 40 × 40 rectangle on the Top plane, extrudes it 12 mm, steps to the top face, starts a sketch on it, leaves, and saves.
**Then** the file exists with one body of 19,200 mm³; the focus visited the regions in the stated order; and at every step exactly one control had the focus ring.
<!-- file: TC-2.md -->
---
id: TC-2
title: Typing is typing
verifies: [C4, C7]
---

Qt Test, shell.

**Given** the parameter name field with the focus, and then the viewport.
**When** "sefh" is typed in each; and the key map check runs on the register, and on a copy with Fillet and Chamfer both on F.
**Then** the field contains "sefh" and no tool started; in the viewport S starts Sketch; the register passes and the copy is refused, naming both commands.
<!-- file: TC-3.md -->
---
id: TC-3
title: Names and announcements
verifies: [C5, C6]
---

Qt Test reading the accessibility tree.

**Given** every screen opened once.
**When** the tree is walked; then the arrow keys step to the top face and an extrude of 12 mm is committed.
**Then** no focusable control lacks a name, value fields name their unit, and the announcements are "Top face of Extrude 1" and "Extrude 2 added, 12 mm".
<!-- file: TC-M1.md -->
---
id: TC-M1
title: With real screen readers
verifies: [C5, C6]
---

Manual, before 1.0, with NVDA on Windows, VoiceOver on macOS and Orca on Linux.

**Given** the display switched off or covered.
**When** the tester follows the script of TC-1.
**Then** the tester can finish it and says which announcements were missing or unclear.
<!-- file: prose.md -->
**Requirement.** Every command can be used from the keyboard through a shortcut, a menu or command search. The focus moves from toolbar to tree, viewport, properties and timeline, and a ring shows where it is. In the viewport the arrow keys step through the faces and edges of a body, and Enter selects. Single-letter shortcuts never act while the member is typing. Every panel, control and field has a name for screen readers, with the unit for values. The app announces what has been stepped to ("Top face of Extrude 1") and what a tool did ("Extrude 2 added, 12 mm"). The key map is the one in the design, and the build fails if two commands share a key in the same context.

**Rationale.** Full keyboard use is a requirement for some members and a speed gain for all (SRC-15#p58).

**Verification.** Qt Test that uses only key events and reads the accessibility tree, and a manual pass with real screen readers.
