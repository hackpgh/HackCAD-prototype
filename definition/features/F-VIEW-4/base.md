---
id: F-VIEW-4
title: See-through occluders
status: active
version: 0.2.0
rev: 0
page: FEAT.VIEW
slot: features
order: 4
source: [SRC-15#p30, SRC-16#p6, SRC-16#p9, SRC-18#p37, SRC-26#p14]
requires: [F-VIEW-2, F-VIEW-5]
hash: 0c975e398a64
pins: [definition@0.12.1]
---

G1: A selected or moving part stays visible even when other parts are in front of it.
C1: Parts in front of the selection are drawn faded with dashed edges, while the selection stays solid (UF-80). Should.
C2: This works when modelling, assembling and testing motion, and ends when the selection is cleared (UF-80). Should.
C3: The member can see that parts have been faded (UF-80). Should.
AC1: With the lift panel selected, the front apron turns see-through and the mechanism behind it is visible (SRC-26#p14, step 13) (UC-1).
AC2: Clearing the selection returns every part to normal (UC-1).
AC3: Only parts between the viewer and the selection are faded, and this follows the view as it turns (UC-1).
<!-- file: prose.md -->
**Problem.** In an assembly, the part that matters is often behind another one. Hiding parts by hand takes time, and members forget to show them again.

**Change.** When something is selected or moving, the parts in front of it fade: a faint fill in their own colour, with dashed edges. The selection stays solid. This works when modelling, assembling and testing motion, and follows the view as it turns. Clearing the selection restores everything. The app also says when parts are faded, so nobody mistakes a faded part for a missing one.

**Done when.** With the coffee table's lift panel selected, the front apron fades and the mechanism shows behind it; only parts in front are faded; and clearing the selection restores them all.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Watch a hidden mechanism move
---

**Actor:** Member testing a lift-top table. **Precondition:** The moving part is behind an apron.

**Goal:** See the mechanism through the parts in front of it.

**Outcome:** The motion was visible throughout, and no part had to be hidden and shown again.
