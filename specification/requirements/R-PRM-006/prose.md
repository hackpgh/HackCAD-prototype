**Requirement.** Every number field is the same field: a sketch size, an extrude distance, a fillet radius, a pattern count. Type a number, a number with a unit, or a formula; a = in front is allowed but not needed. While a name is typed, matching parameters appear with their values, those that begin with the typed letters first, and Tab, Enter or a click puts one in. The result shows as you type, and the model previews it.

If the name does not exist yet, pressing Enter asks "r_corner is new. Value?" with the field's former value filled in. Give a value, and the parameter is created in the project and drives the field, as one undo step. Several new names are asked for one by one. Esc creates nothing, and neither does leaving the field without Enter: a mistyped name never becomes a parameter by itself. Text that is refused stays in the field with the reason below it.

**Rationale.** SRC-18 calls this "naming as you go". Asking for the value right there keeps the member in the sketch instead of sending them to another panel.

**Verification.** =r_corner is typed in a sketch dimension, an extrude distance and a pattern count; a new and a known name are used in each.

- TC-1 (Qt Test): A new name in a dimension.
- TC-2 (Qt Test): Suggestions.
- TC-3 (Qt Test): The same field everywhere.
- TC-4 (Qt Test): Two new names, and Esc.
- TC-5 (Qt Test): Refused text stays.
- TC-6 (Qt Test): A name needs Enter.
