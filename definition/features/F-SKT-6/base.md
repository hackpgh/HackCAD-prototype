---
id: F-SKT-6
title: Project model edges and part features
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 6
source: [SRC-15#p14, SRC-15#p15, SRC-15#p26, SRC-18#p18, SRC-18#p32, SRC-22#p6, SRC-27#p6, SRC-27#p8]
requires: [F-SKT-1, F-SKT-3]
hash: 36abddd1a038
---

G1: New geometry lines up with real parts because it is taken from them, not measured.
C1: Must: copy edges and faces of any body or inserted part into the sketch as linked reference geometry (SK-4).
C2: Must: update the copied geometry when its source changes (SK-4).
C3: Should: let the member pick a part's named features, such as slots and end holes, from a list (UF-42).
C4: Must: keep copied geometry whose source is gone, marked as no longer linked.
AC1: Projecting a rail's profile onto its end face copies the profile into the sketch; with a different extrusion in its place, the copy follows (UC-1). (SRC-27#p6, step 5)
AC2: Projecting a motor's boss and its four holes gives a Ø22 circle and four holes on a 31 mm square pattern (UC-1). (SRC-27#p8, step 7)
AC3: The rail's two outer V-slots, the beam's end and the lead screw nut's mounting holes can each be picked by name and land in the sketch at their true positions (UC-2). (SRC-22#p6, step 4)
AC4: A dimension or rule can use projected geometry, and projected geometry is never counted as free (UC-1).
<!-- file: prose.md -->
**Problem.** Parts must fit bought parts. Measuring a motor's hole pattern and typing it again is slow, and the copy is wrong the moment the motor changes.

**Change.** Project copies edges or whole faces of other bodies into the sketch, linked to their source. Change the rail or the motor, and the copied shape follows. The sketch can be dimensioned and constrained against it.

Some features are hard to click, such as a slot deep inside a profile. The part's named features can therefore also be picked from a list, for example the two outer V-slots or the nut's mounting holes.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Fit a new part to an existing one
---

**Actor.** A member designing a bracket or plate around a bought part.

**Precondition.** The other part is in the project and a sketch is open.

**Goal.** Use the other part's real outline and holes in the sketch.

**Outcome.** The outline and holes are in the sketch at their true positions and follow the other part when it changes.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Pick features by name
---

**Actor.** A member who needs holes or slots that are hidden or small.

**Precondition.** The other part has named features.

**Goal.** Choose the right feature without hunting for its edges.

**Outcome.** The chosen features are in the sketch, linked to the part.
