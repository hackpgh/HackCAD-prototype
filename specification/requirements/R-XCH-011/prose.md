**Requirement.** SVG files state their size in millimetres, and one drawing unit is one millimetre, so laser software opens them at true size. Arcs and circles stay arcs and circles; other curves are accurate to 0.01 mm. Each operation (cut, score or engrave) has its own stroke colour and its own named group. Cut and score lines are hairlines with no fill; engraved areas are filled. Every closed outline is one closed path. There is no margin, and letters are written as outlines, so no font is needed.

**Rationale.** Laser software maps colours to power and speed, and many programs assume 72 or 96 units per inch when the size is missing (SRC-15#p52).

**Verification.** GoogleTest with an SVG parser.

**As built (#71).** Each operation's group has its layer name from the profile as ID, made safe for XML, and two operations on the same layer share one group. A circle is written as `circle`, other contours as one `path` each with arcs as `A` commands and other curves as cubic curves. Engraved recesses of a face are filled areas (even-odd, so islands stay open); an engraved open line cannot be filled and is written as a hairline in the engrave colour. Width and height are written with up to six decimals and never as 0.
