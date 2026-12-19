**Requirement.** A polygon remembers that it is one. Selecting it in an open sketch shows its number of sides and width in the panel, and changing the count redraws it in place as one undo step; rules on sides that are gone go with them, and the panel says how many.

**Rationale.** Testers found the number of sides hard to set while drawing and could not change it afterwards without drawing again (SRC-41). Until now the core made a polygon from a construction circle, lines and rules, and kept no count (Draft::polygon), so C1 adds a record of it. C9 lets polygons in existing projects be found from their shape.

**As built (#265).** The polygon's record is kept in the sketch beside its lines (`polygons`: construction circle and count); a recognised polygon from before C1 gets one on its first change. Width is the diameter rule on the construction circle when there is one, and otherwise the circle as drawn. A polygon whose corners are rounded or chamfered keeps its count until its corners are set to Sharp in the Corners panel, which the refusal says. TC-2 has a length on its seventh side, not a second horizontal rule: sides 1 and 7 of an octagon are perpendicular, so two horizontal rules would fight.

**Verification.** Qt Test on an open sketch, reading the entities and rules of the core.
