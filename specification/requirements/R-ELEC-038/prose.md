**Requirement.** On many displays the picture is not in the middle of the module. Every display in the library knows the size of its picture and how far its centre is from the module's centre. A window cut for a display is centred on the picture.

For a display that is not listed, Measure my display asks for seven calliper readings, one at a time: module width, height and thickness, picture width and height, and the distance from the module's left and top edges to the picture. HackCAD works out the offset and saves the display in the member's own library. For a 121 × 76 mm module with a 108 × 65 mm picture that starts 8.6 mm from the left and 4.1 mm from the top, the picture is 2.1 mm right of centre and 1.4 mm above it. Readings that cannot be true are refused, with the amount.

**Rationale.** A window placed by the module's centre misses the picture, which was rated a high-severity problem (UF-57).

**Verification.** Core tests compute offsets and the window. A shell test measures a display from start to end.
