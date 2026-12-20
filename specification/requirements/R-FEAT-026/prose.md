**Requirement.** The member picks a profile sketch and the edges, and the shape runs round them as a cut, a join or a new body. The profile's zero point lies on the edge; it can be turned upside down or to the other side, and moved away from the edge by an inset. Sharp corners are mitred; rounded ones are followed. With a fit, the whole profile moves by the gap. All steps that use the same sketch change with it, so a cell, its foot and the stacking lip always match. An open profile, or one that is too wide for a corner, is refused and the corner is shown.

**Rationale.** Roundovers, ogees, stacking lips and bases are one job: a shape along an edge. The separate sweep needs a plane and a path that members find hard to set up (SRC-15#p22, SRC-25#p5).

**Verification.** Sections through the sides and corners.

**As built (#47).** The step is `add_edge_profile` (IDs `edge_profile-1`, `edge_profile-2`, …) with the sketch, the picked edges, the operation, the fit, Upside down, Other side and the inset. The fit's gap comes from the named fits (R-FEAT-023): a cut grows by it, a lip or a foot shrinks by it. When the edges belong to another body that later steps change, as the cell cut after its foot, they are read as that body was at this step (C7). A corner that is too tight names the edge, as in "Profile too wide for this corner: Edge between Top face and Side 11".
