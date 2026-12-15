**Requirement.** Choose Copy set on a group, or on selected parameters, open another project and choose Paste set. The parameters arrive in a group with the same name. From then on the projects are independent.

Before anything is added, a list shows what will come. If a name exists already with another value, choose Keep mine (preselected), Use theirs, or Add as a new name. If a formula in the set uses something that is in neither place, that is added as a plain value, and the list says so. Pasting is one undo step.

A set always arrives in the project's own scope, also when it was copied from a part. Use theirs changes only the value: the parameter keeps its place, its group and everything that uses it. A formula that uses a name the target has, and the set does not bring, uses the target's, and the list says so. A value from a printer or a stock that the target does not have is written into the formula as a number. Lengths stay the same length between a project in mm and one in inches.

The set is text, so it can also be sent in a message. Anything else on the clipboard is refused.

**Rationale.** PM-6. The example is a Gridfinity set with grid = 42 and height_unit = 7. Keep mine is preselected because it cannot change the project that is open. That the set travels as text, and the three choices, are assumed.

**Verification.** A set with a formula, a missing name and a clash is pasted, and the target's values are read.

- TC-1 (GoogleTest): The Gridfinity set.
- TC-2 (GoogleTest): A missing name.
- TC-3 (Qt Test): A clash.
- TC-4 (GoogleTest): Something else on the clipboard.
- TC-5 (GoogleTest): Other units.
- TC-6 (GoogleTest): Names of the target and of the printer.
- TC-7 (GoogleTest): Theirs would break something.
- TC-8 (GoogleTest): One name, two parameters.
