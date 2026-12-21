**Requirement.** Every sketch has an origin. It starts as the 0,0 of the plane: the project's origin for a sketch on Top, Front or Right, the centroid of the face for a sketch on a face. A member can set a local origin by right-clicking a point, the mark or an empty place, or by typing its x and y; the rulers, the dimensions to the origin and the origin mark then count from it. Reset origin goes back to the plane's own 0,0. The origin is kept with the sketch through rebuilds, saving and opening.

**Setting the origin moves nothing.** No shape moves, no rule or dimension changes its value, and the sketch stays where it lies in the model: a local origin is a reference inside the sketch, not an attachment. Rules made earlier, such as Lock position, keep the point they were made to; a rule made afterwards to the origin counts from the new one. Extrude, the Sketch x and Sketch y axes of Revolve and the arrows of a selected sketch keep the plane's own 0,0.

**Rationale.** Plans are measured from a corner or a centre, not from where the plane puts zero, and every measurement from one common point is easier to read and to check (SRC-43).

**Verification.** See V1.

- TC-1 (Qt Test): The default origin.
- TC-2 (Qt Test): Setting and resetting by each route.
- TC-3 (Qt Test): Nothing moves, rules keep their point.
- TC-4 (Qt Test): Rebuild, save, open and undo.
- TC-5 (Qt Test): Measuring from the origin.
