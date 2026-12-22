---
id: R-LIB-002
title: Find parts in the Library rail
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 2
requires: [R-LIB-001]
source: [F-LIB-1.AC1, F-LIB-1.AC7, F-LIB-1.C3, F-LIB-1.C4]
constrained_by: [A-LIB-1, A-UI-1, A-PROF-1]
design: [SCR-LIB-01.E1, SCR-LIB-01.E2, SCR-LIB-01.E3, SCR-LIB-01.E4, SCR-LIB-01.E5, SCR-LIB-01.S1, SCR-LIB-01.S3, SCR-LIB-01.I1, SCR-LIB-01.I2, SCR-LIB-01.A1, UXR-LIB-001]
hash: d275b755a51c
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST show the shelves named by the project type and the active tool sets, in their order, and "All shelves" at the end.
C2: A-LIB-1 MUST search name, sizes, tags and standard of all parts on all shelves, without regard to case, spaces or hyphens, and require every typed word.
C3: A-LIB-1 MUST order results by exact name, then beginning of a name, then other matches, and within each by parts on the shown shelves first.
C4: A-LIB-1 MUST return the results within 50 ms for a library of 5,000 parts.
C5: A-UI-1 MUST show picture, name and shelf of each result, and on its details the sizes, the open settings, the source, and "Check against the maker's datasheet before you cut."
C6: A-UI-1 MUST show for an empty result "No match for '<text>' · Show all shelves · Import STEP · Reference box".
C7: A-LIB-1 MUST supply the whole built-in library without a network connection.
V1: A script searches for the names of the tutorial parts in every project type.
<!-- file: TC-1.md -->
---
id: TC-1
title: NEMA 17 everywhere
verifies: [C1, C2, C3, C5]
---

Qt Test.

**Given** a Woodworking project, whose shelves do not include Motion.

**When** "nema17", "NEMA 17" and "17 stepper" are typed.

**Then** each time the NEMA 17 stepper is in the list, first for the first two, with picture and "Motion"; its details show a source and the reminder.
<!-- file: TC-2.md -->
---
id: TC-2
title: Nothing found
verifies: [C6]
---

Qt Test.

**Given** the rail.

**When** "nema 99" is typed.

**Then** the text of C6 with nema 99 is shown, and each of the three actions works.
<!-- file: TC-3.md -->
---
id: TC-3
title: Fast and offline
verifies: [C4, C7]
---

GoogleTest on the hardware-floor runner, with the network switched off.

**Given** a library of 5,000 generated parts.

**When** 100 searches are made.

**Then** each is answered within 50 ms, and the built-in library is complete.
<!-- file: prose.md -->
**Requirement.** The Library rail shows first the shelves that suit the project type and the tool sets that are on; all others are one click away. Search always covers every shelf: name, sizes, tags and standard, whatever the case, spaces or hyphens ("nema17" finds "NEMA 17"). Every typed word must match. Parts with that exact name come first, then those that begin with it, and parts from the visible shelves before others. Results appear as fast as one types (within 50 ms for 5,000 parts; assumed). Each has a picture, its name and its shelf. The details list sizes and settings, name the source of the dimensions and remind the member to check the maker's datasheet. An empty result offers importing a STEP file or a reference box. The built-in library needs no network.

**Rationale.** A shelf that hides parts of other project types must never mean that a motor cannot be found (SRC-16#p14, SRC-15#p51).

**Verification.** Searches in all project types and a timed test.
