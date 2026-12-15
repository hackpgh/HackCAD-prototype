**Requirement.** Whenever lines and curves close up, the enclosed area shades to show that it can be pushed or pulled into a solid. The ends must meet exactly (within 1e-6 mm, an assumed tolerance), which joined ends always do. The smallest closed areas count: a line across a rectangle gives two, and two circles that cut each other give three. A shape inside another is a hole in the outer one and a region of its own. Construction lines never bound a region.

A region's name comes from the items around it, so a solid made from it still finds it after sizes change. An outline that crosses itself gives no region. The crossing is circled, and the hint bar says "This outline crosses itself here" as soon as no shape is being drawn. The areas follow from the curves of the sketch alone, so the sketch solver finds them, without the geometry kernel.

**Rationale.** Shading is the member's only sign that a shape is closed. Saying where an outline crosses itself replaces the usual guesswork about why the extrude will not work.

**Verification.** The region count, areas and names of each fixture sketch match the expected values.

- TC-1 (GoogleTest): Plate with a hole.
- TC-2 (GoogleTest): Names are stable.
- TC-3 (Qt Test): Shading follows the outline.
- TC-4 (Qt Test): A bow tie.
- TC-5 (GoogleTest): Curves that cut each other.
