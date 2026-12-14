**Requirement.** Zero is the point on the blank where the member touches off the bit. It is chosen from fixed places on the stock, drawn on the stock at all times, and explained in one sentence.

- The toolpath engine must let the zero be set to the top or the bottom of the stock at any of nine positions (four corners, four edge middles, the centre), or to a picked point on the stock, and must default to the top, front-left corner.
- The toolpath engine must express every coordinate of a setup relative to that setup's zero, with X to the right, Y to the back and Z up.
- The viewport must draw the zero on the stock as three labelled axes that stay the same size on screen at any zoom.
- The app window must show the one-sentence explanations of Zero and Stock margin on hover and on keyboard focus.
- The toolpath engine must mark the job's simulation out of date when the zero changes.

**Rationale.** "Zero" and "stock margin" are new ideas for most woodworkers (SRC-20#p26, UF-26). A wrong zero is also the easiest way to cut in the wrong place.

**Verification.** GoogleTest checks coordinates against hand-worked values. Qt Test checks the marker and the explanations. Changing the zero from a corner to the centre moves every coordinate by half of the blank.
