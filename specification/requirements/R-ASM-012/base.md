---
id: R-ASM-012
title: Placed, partly placed and free
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 12
source: [F-ASM-4.AC3, F-ASM-4.AC4, F-ASM-4.C2]
constrained_by: [A-ASM-1, A-REND-1]
design: [SCR-ASM-04.E4, SCR-ASM-01.E8, SCR-ASM-04.A1, UXR-ASM-001.C1, UXR-ASM-001.C2]
requires: [R-ASM-011]
hash: 18377e2fc249
pins: [specification@0.21.4]
---

C1: A-ASM-1 MUST report each part as Placed with no free movement left, Free with all of them, and otherwise Partly placed with the list of directions that are free.
C2: A-REND-1 MUST draw placed parts solid, partly placed parts with an arrow for each free direction, and free parts with a dashed outline and the tag "free".
C3: A-UI-1 MUST show the totals as "6 placed · 2 free", with "· 1 partly placed" when there are any, and update them after each change.
C4: A-ASM-1 MUST move a dragged part only in its free directions.
C5: A-ASM-1 MUST NOT move a placed part.
C6: A-API-1 MUST give the state and the free directions to other components, so that automatic layout can respect them.
V1: The three states can be told apart in a black-and-white screenshot.
<!-- file: TC-1.md -->
---
id: TC-1
title: Counting
verifies: [C1, C3, C6]
---

**Runner.** GoogleTest (core)

**Given** eight parts: six held completely, one without constraints, and one with a distance in X only.

**When** the states are requested through the C interface.

**Then** there are 6 placed, 1 partly placed with up-down and turn as free directions, and 1 free.
<!-- file: TC-2.md -->
---
id: TC-2
title: Dragging
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a button aligned on a horizontal line with a fixed angle, and a placed display.

**When** each is dragged by (10, 7) mm.

**Then** the button moves by (10, 0), and the display by (0, 0).
<!-- file: TC-3.md -->
---
id: TC-3
title: Without colour
verifies: [C2, C3]
---

**Runner.** Qt Test (shell)

**Given** the layout of TC-1.

**When** a grayscale screenshot is taken.

**Then** the solid, arrowed and dashed parts can be told apart, and the status block holds the three totals.
<!-- file: prose.md -->
**Requirement.** Every part shows whether it is held, partly held or free, and the totals are always in view. Dragging respects the state.

- The assembly solver must report each part as Placed with no free movement left, Free with all of them, and otherwise Partly placed with the list of directions that are free.
- The viewport must draw placed parts solid, partly placed parts with an arrow for each free direction, and free parts with a dashed outline and the tag "free".
- The app window must show the totals as "6 placed · 2 free", with "· 1 partly placed" when there are any, and update them after each change.
- The assembly solver must move a dragged part only in its free directions, and must not move a placed part.
- The core's interface must give the state and the free directions to other components, so that automatic layout can respect them.

**Rationale.** The states and their look are from SRC-28#p19. Colour must never be the only sign (SRC-16#p8).

**Verification.** GoogleTest for states and dragging; Qt Test and a grayscale screenshot for the look. The three states can be told apart in a black-and-white screenshot.
