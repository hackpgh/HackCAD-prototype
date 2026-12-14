**Requirement.** Click two points across a view, and HackCAD cuts the part along that line and shows the cut. Cut faces are hatched at 45°, 3 mm apart; in an assembly the neighbouring part is hatched the other way. Sections are named A-A, B-B and so on, skipping I, O and Q, and the line on the first view carries the letter and arrows that show where you look from. A detail is a circle drawn on a view; what is inside is shown twice as large, or at a scale the member sets. If the line snaps to a hole's centre, the section moves with the hole. Bolts and shafts cut lengthwise are drawn whole, as is usual. A line that misses the part is refused with a message.

**Rationale.** The section through the bit opening shows slot depth and recess at once (SRC-20#p16). Hatching distance and letters follow common practice (ISO 128); the numbers are assumed.

**Verification.** GoogleTest on the cut outline.
