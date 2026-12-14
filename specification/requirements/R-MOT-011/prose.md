**Requirement.** Two fixed pivots and four lengths make a four-bar linkage. One line of text says what it will do.

- The motion engine must make a linkage from two picked pivots with crank, coupler, rocker and ground lengths, each a dimension that accepts parameters, with ground following the pivots.
- The motion engine must name the type by comparing the shortest plus the longest length with the other two: crank-rocker, double crank, double rocker (one link turns fully between them) or triple rocker, and change point when they are equal within 0.01 mm.
- The motion engine must say whether the crank turns fully, and the rocker's swing to a whole degree, or the crank's range when it does not turn fully.
- The motion engine must say that the bars cannot meet when the longest is longer than the other three together, and must refuse a length that is not greater than zero.
- The app window must update the line within 100 ms of each key press, and must keep the last valid sketch while a value is incomplete.
- The app window must let the crank be turned in the sketch.

**Rationale.** Members do not know which lengths make a linkage work (UF-73). The rule is Grashof's. At a change point the linkage can flip over, so it gets a warning of its own.

**Verification.** GoogleTest with a table of lengths; Qt Test for typing. 6, 30, 18 and 28 mm read "Crank-rocker · crank turns fully · rocker swings 43°".
