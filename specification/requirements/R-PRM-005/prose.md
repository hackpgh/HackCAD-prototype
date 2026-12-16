**Requirement.** Parameters on the toolbar opens a table of all named values. Each row has the name, what was typed, the result with its unit, and how many places use it. + Add opens an empty row. Type a name, Tab, a value, Enter, and the next row is ready, so a list of sizes can be typed without the mouse.

Typing yes or no as a value makes a switch. Parameters can be put in named groups, such as System and Bin, and dragged between them. Removing a group keeps its parameters. A change takes effect on Enter or on leaving the field, and the model rebuilds. A row that cannot be worked out is red with the reason. The search field filters by name, and an empty table says how to start. What is being typed is not lost when the panel closes or an undo changes the list: the row is still there when the panel opens again.

**Rationale.** Every tutorial starts here. SRC-25 and SRC-24 enter ten and fifteen values in one go, so speed at the keyboard matters more than decoration.

**Verification.** The ten Gridfinity values are typed with the keyboard alone, and the rows are read back.

- TC-1 (Qt Test): Ten values by keyboard.
- TC-2 (Qt Test): A formula row.
- TC-3 (Qt Test): An error, and the search.
- TC-4 (Qt Test): Empty, and removing a group.
- TC-5 (Qt Test): What is typed stays.
