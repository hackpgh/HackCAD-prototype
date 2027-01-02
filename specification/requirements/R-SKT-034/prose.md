**Requirement.** The corners of a closed shape are held in groups. A group has a letter, a type and one value, and its corners always share them. The type is Round, Chamfer (the same distance off both sides) or Sharp, which is the same as 0. The value can be a number, a parameter or a formula.

For a shape with four corners there are five ways to group: all the same, top and bottom, left and right, diagonals, or each on its own. Other shapes have the first and the last. A new group starts with the value of the group it came from, so nothing moves until a new value is typed. A corner that joins a group takes over its value. Letters stay with their groups.

The shape's width and height do not change when its corners do. In the rule list a group is one line: "Corners A (top) equal · R = r_corner", or "· chamfer = 2" for a chamfer; the arcs, tangents and equal rules that hold its corners are not listed apart. A group is kept as one radius dimension and equal rules from its first corner to the others; a chamfer is measured as the radius of a construction arc about its corner point, so that it too has a radius to be equal to. Each change is one undo step.

When the width, the height or the size of a group changes, by typing or by a parameter, every corner keeps its own arc or chamfer. A body that was made from the outline finds it again and follows. When the corners then need a whole side, the outline has one side less and the body cannot follow; its reason says that the corners are larger than fits. The body comes back when there is room again.

**Rationale.** SRC-18 notes that a group is only an equal rule plus one radius, "so the constraint list and solver need nothing new". Starting a new group at the old value lets the member explore groupings without damage.

**Verification.** The handheld outline of SRC-18 is built step by step, and its radii, letters and overall size are read after each step.

- TC-1 (GoogleTest): The handheld outline.
- TC-2 (GoogleTest): The three types.
- TC-3 (GoogleTest): Other shapes.
- TC-4 (Qt Test): The rule list.
- TC-5 (GoogleTest): Undo.
- TC-6 (GoogleTest): A body follows a parameter.
- TC-7 (GoogleTest): No room for the corners, and room again.
- TC-8 (GoogleTest): Any size, and a hole on a corner.
