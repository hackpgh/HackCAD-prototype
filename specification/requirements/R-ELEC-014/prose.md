**Requirement.** A switcher at the top left of the viewport changes between Board, Breadboard and Schematic. Over each view stand its name and what it is for. Split shows any two side by side; the tools work on one board at a time, and "Edit here" over the other changes to it. All three show the project's one netlist. The layout used last is remembered until the project is closed.

- Selecting a part, net or connection anywhere highlights it in the other views and in the tree.
- Adding or removing a connection on a board or breadboard changes the netlist. The other layouts are not touched. They show the difference instead: a dashed airwire for a connection they lack, and a red outline with "⚠ Extra connection" for copper or wire that joins something the netlist no longer joins.
- A view with nothing to show offers to add a board or, once available, a breadboard picture.

**Rationale.** Members switch views to check their work, so the views must never drift apart and must never change by themselves: "nothing is silently rewired" (SRC-28#p12).

**Verification.** Core tests change the netlist from one layout and inspect the others. A shell test does step 6 of the night light tutorial.
