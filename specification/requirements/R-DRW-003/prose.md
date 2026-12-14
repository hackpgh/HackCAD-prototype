**Requirement.** The title block fills itself in: part name, material, scale, units, general tolerance, the member's name, the date of the last change and "Sheet 1 of 2". The material comes from the part's stock; if unknown, the cell stays empty. A cell the member types over keeps their text until they clear it. The project stores what is on the sheet and where, and works out the lines when needed. After a change to the part, all of its views update in the background, within a second for a 50-feature part. If the part cannot be rebuilt or has been deleted, the sheet keeps its last good picture and says why.

**Rationale.** A drawing that is always true is the point of drawing from a model (SRC-16#p18). The one-second target matches the rebuild budget in SRC-15#p57.

**Verification.** GoogleTest for contents and updates; Qt Test that the window stays responsive.
