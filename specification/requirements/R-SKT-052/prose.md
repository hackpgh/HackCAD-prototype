**Requirement.** A polygon remembers that it is one. Selecting it in an open sketch shows its number of sides and width in the panel, and changing the count redraws it in place as one undo step; rules on sides that are gone go with them, and the panel says how many.

**Rationale.** Testers found the number of sides hard to set while drawing and could not change it afterwards without drawing again (SRC-41). Until now the core made a polygon from a construction circle, lines and rules, and kept no count (Draft::polygon), so C1 adds a record of it. C9 lets polygons in existing projects be found from their shape.

**Verification.** Qt Test on an open sketch, reading the entities and rules of the core.
