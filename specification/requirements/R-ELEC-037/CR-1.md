---
id: R-ELEC-037.CR-1
target: R-ELEC-037
kind: correction
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): the wires between two parts are kept as one cable; a cable whose smallest bend is not known is named; the length of a chain has a source"
from: 56ba52c9fc0e
to: fa6b251a3e7a
---

## Clauses

@ meta.constrained_by
- [A-LIB-1, A-ASM-1, A-ELEC-1, A-EVAL-1, A-UI-1]
+ [A-ASM-1, A-ELEC-1, A-EVAL-1, A-UI-1]
@ C1 edit
~ [-A-LIB-1-]{+A-ELEC-1+} MUST [-provide-]{+keep+} [-cables-]{+the wires between two parts+} as [-reference-]{+one+} [-parts-]{+cable when the member says so,+} with a [-thickness, two connectors-]{+thickness+} and a smallest bend [-radius.-]{+radius that can be unknown.+}
@ C3 edit
~ A-ELEC-1 MUST report each cable whose bend is tighter than its smallest, with both radii,{+ each cable whose smallest bend is not known,+} and each cable that passes through a body, checked at rest and at both ends of the travel of every joint that moves it.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Cables, such as the handheld's display cable, are reference parts with a thickness and a smallest bend radius. A cable runs as a smooth curve between its connectors, and its points can be moved. Design check reports a bend that is too tight ("Display cable bends to 8 mm. It needs at least 12 mm.") and a cable that runs through a part. For a moving machine this is checked at both ends of the travel too.
+**Requirement.** The wires between two parts, such as the handheld's display cable, can be made one cable with a thickness and a smallest bend radius from its data sheet. While the radius is not known, Design check says so as a warning. A cable runs as a smooth curve between its connectors, and points can be added and moved by typing their numbers. Dragging them in the view is not built. Design check reports a bend that is too tight ("Display cable bends to 8 mm. It needs at least 12 mm.") and a cable that runs through a part. For a moving machine this is checked at both ends of the travel too, one joint at a time. A joint that slides without a limit is named, because its ends are not known. The way of the chain itself through the model is not checked.
 
@@ -4,3 +4,5 @@
 
-**Rationale.** A cable that bends too tightly in a moving axis breaks after some time (SRC-27#p20). The length formula is the usual one for a chain whose fixed end is at the middle of the travel; it, the three radii and the 20 mm are assumed, because the source only names travel and bend radius.
+**Rationale.** A cable that bends too tightly in a moving axis breaks after some time (SRC-27#p20). The length formula is that of a maker of chains whose fixed end is at the middle of the travel: half the travel, plus the curve, which is π times the radius plus two links ([Dynatect: how to size a carrier](https://dynatect.com/resources/how-to-size-your-carrier/) and [terminology](https://dynatect.com/resources/cable-carrier-terminology/), checked 2026-12-31). With links of 10 mm the two links are the 20 mm of the clause. The same maker asks for a chain radius larger than that of the stiffest cable in it. The three radii are assumed: no source confirms them, so the panel asks the member to compare the chain with the one that is bought.
+
+The smallest bend is a property of each cable: its diameter times a factor from its data sheet, which is larger for a cable that moves ([igus](https://toolbox.igus.com/motion-plastics-blog/what-is-a-cable-bend-radius-and-why-is-it-important/), checked 2026-12-31). HackCAD therefore has no cables with a radius in its library, and asks for it. The 5 mm that a cable leaves its connector straight are assumed too.
 
```
