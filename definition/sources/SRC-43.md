---
id: SRC-43
title: "Developer note after testing: axes stay in a sketch, rulers on the edges, a sketch origin (2026-12-21)"
recorded: 2026-12-21
---

> In sketch view, the axes should still be visible; earlier change request was just to hide the gray reference planes.  Displaying the X,Y, or Z values per line on the left and bottom edge would be a useful reference.  Sketches should have a defined origin point.  By default this is the 0,0 coordinate for a selected sketch plane, but setting a local origin can make it easier to deterimine measurements in a sketch since they have a common 0,0 point.

Context: a note from testing, 2026-12-21, filed as issues #298, #299 and #300. Taken up as three parts. First: while a sketch is open the origin's red, green and blue axis lines and the sketch's own two axes stay in the view; only the grey reference planes are left out. Second: along the left and bottom edges of the sketch view, small labels give the coordinate of the grid lines in the sketch's own axes. Third: every sketch has an origin point, at first the sketch plane's 0,0; the member can set a local origin, and rulers, typed coordinates and dimensions to the origin measure from it.
