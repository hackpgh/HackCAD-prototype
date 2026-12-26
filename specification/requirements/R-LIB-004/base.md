---
id: R-LIB-004
title: Insert a part as Reference, Part or Footprint
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 4
requires: [R-LIB-001]
source: [F-LIB-2.AC5, F-LIB-2.C1, F-LIB-1.AC2]
constrained_by: [A-LIB-1, A-DOC-1, A-UI-1, A-PRM-1, M-LIB-1]
design: [SCR-LIB-02.E1, SCR-LIB-02.E2, SCR-LIB-02.E3, SCR-LIB-02.S4, SCR-LIB-02.I1, SCR-LIB-02.I3, UXR-LIB-002.C2]
hash: cffe2ff1d499
pins: [specification@0.21.1]
---

C1: A-DOC-1 MUST insert a library part with its size, its settings (numbers or expressions) and one of the modes Reference, Part and Footprint, as one undo step.
C2: A-LIB-1 MUST mark each inserted part for the parts list and for exports by its mode: Reference in neither, Part in both, Footprint in the parts list only; a Part whose process is bought MUST stay out of exports.
C3: A-DOC-1 MUST add or remove the cut in the host and the marks of C2 when the mode is changed later, in one undo step.
C4: A-LIB-1 MUST preset the mode the part names, or else Footprint for parts with a footprint and Part for others.
C5: A-PRM-1 MUST rebuild the part when a parameter in its settings changes, and refuse a change of a locked setting.
C6: A-UI-1 MUST explain the chosen mode in one line that says whether the part is in the parts list and in exports.
V1: One motor is inserted three times, once in each mode, and the lists are compared.
<!-- file: TC-1.md -->
---
id: TC-1
title: Three modes
verifies: [C1, C2, C6]
---

GoogleTest and Qt Test.

**Given** a project with a bracket, and a library gear with process print and a bore as its footprint.

**When** the gear is inserted once in each mode, and a NEMA 17 (bought) as Part; parts list and STL export of everything are requested.

**Then** the list has two gears and one motor; the export has the bracket with one bore and the gear inserted as Part, and no motor; the panel's line for Footprint reads "Footprint: cuts its holes into the part it sits on · in the parts list, not exported".
<!-- file: TC-2.md -->
---
id: TC-2
title: Change the mode
verifies: [C3, C4]
---

GoogleTest.

**Given** the motor in the mode suggested for it.

**When** the mode becomes Reference, then undo is called.

**Then** the suggestion was Footprint; the five holes and the list entry disappear together and come back together.
<!-- file: TC-3.md -->
---
id: TC-3
title: Settings by parameter
verifies: [C5]
---

GoogleTest.

**Given** a 2040 rail with the length =rail_len (600).

**When** rail_len becomes 750; the locked width is set by a command.

**Then** the rail is 750 mm long; the second is refused as locked.
<!-- file: prose.md -->
**Requirement.** A library part comes into the project in one of three ways:

| Mode | For | Parts list | Exports |
|---|---|---|---|
| Reference | designing around it | no | no |
| Part | a part of the project | yes | yes, unless it is bought |
| Footprint | a real part that also cuts its holes into what it sits on | yes | only the holes in the host |

The member picks a size, types settings (a length can be `rail_len`), and chooses the mode; the suggestion comes from the part, otherwise it is Footprint for parts that have one. One line explains the mode. It can be changed later; the cut and the entries in the lists follow. Locked settings cannot be changed. Each insertion is one undo step.

**Rationale.** The three modes and their effect on lists and exports are fixed by SRC-15#p51. Members often wondered why a part was missing from the parts list, so the choice is explained where it is made.

**Verification.** Lists and exports for the three modes.
