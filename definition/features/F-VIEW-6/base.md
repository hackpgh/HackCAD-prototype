---
id: F-VIEW-6
title: Appearance materials
status: active
version: 0.2.0
rev: 0
page: FEAT.VIEW
slot: features
order: 6
source: [SRC-15#p14, SRC-15#p21, SRC-15#p30, SRC-26#p16, SRC-24#p19]
requires: [F-VIEW-2, F-PRT-2]
hash: 4413ae1afaaa
---

G1: A member can see how a piece will look before buying material.
C1: Bodies can be shown as wood species, metals, translucent plastics and glowing parts (MX-10). Should.
C2: Wood shows its grain along the direction recorded for the part (MX-10). Should.
C3: The view can show either materials or print colours (UF-79). Could.
AC1: With walnut on the top and maple on the legs, the two woods are clearly different and the grain runs along each board (SRC-26#p16, step 15) (UC-1).
AC2: A translucent window in front of an LED shows the glow through it (SRC-24#p19, step 18) (UC-2).
AC3: Changing to print colours shows each body in its filament's colour, and changing back restores the materials (SRC-24#p19, step 18) (UC-2).
AC4: Choosing an appearance changes no size and no export geometry (UC-1).
<!-- file: prose.md -->
**Problem.** Wood species, grain direction and contrast change how furniture looks more than any dimension does, and lumber is expensive to buy twice. A translucent window is also hard to judge as a grey shape.

**Change.** Bodies can be previewed as wood species, metals, translucent plastics and glowing parts. Wood shows its grain along the direction recorded for the part. For printed work, the member can change between materials and print colours, where each body shows its filament's colour. The preview is only a look: it changes no size and no exported shape.

**Done when.** Walnut and maple are clearly different, with grain along each board; an LED glows through a translucent window; the view changes between print colours and materials and back; and no export changes.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Choose the wood before buying it
---

**Actor:** Woodworker. **Precondition:** The table is modelled and its boards have a grain direction.

**Goal:** Compare species and grain, including the contrast of an inlay.

**Outcome:** The member has chosen a combination, and the cut list still holds the recorded grain.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Preview a lit print
---

**Actor:** Member making a toy with LED windows. **Precondition:** The windows are separate translucent bodies.

**Goal:** Judge the glow, then check the filament colours.

**Outcome:** Both looks have been seen without changing the model.
