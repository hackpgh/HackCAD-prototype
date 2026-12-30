---
id: F-VIEW-2
title: Display modes
status: active
version: 0.2.0
rev: 0
page: FEAT.VIEW
slot: features
order: 2
source: [SRC-15#p18]
requires: [F-VIEW-1]
hash: d731ffb480d3
pins: [definition@0.11.2]
---

G1: A member can choose how solid the model looks, depending on what they need to see.
C1: The model can be shown shaded, shaded with edges, as a wireframe or as an x-ray (VW-3). Must.
C2: Changing the display never changes the model, the selection or any export. Must.
AC1: In x-ray, a bearing inside a closed housing is visible and can be selected (UC-1).
AC2: Each of the four modes can be reached in two actions, and the current mode is shown (UC-1).
AC3: An export made in any mode is identical to one made in another (UC-1).
<!-- file: prose.md -->
**Problem.** A shaded model is easy to read but hides what is inside it. A wireframe shows everything but is hard to read. No single look suits every task.

**Change.** The model can be shown shaded, shaded with edges, as a wireframe or as an x-ray. The current mode is always visible. Changing it affects only what is on screen, never the model, the selection or an export.

**Done when.** A bearing inside a closed housing can be seen and selected in x-ray; each mode is two actions away; and exports do not depend on the mode.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: See inside without cutting
---

**Actor:** Member checking an assembly. **Precondition:** A part is hidden inside another.

**Goal:** See and select the hidden part.

**Outcome:** The part is selected, and the model itself is unchanged.
