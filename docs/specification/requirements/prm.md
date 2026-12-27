---
title: "Requirements: Parameters and variants"
spec_version: 0.21.3
status: draft
updated: 2026-12-27
page_id: REQ.PRM
---

# Requirements: Parameters and variants

### R-PRM-001 — Names, values and formulas

**Requirement.** A parameter has a name and a value. Names start with a letter and use letters, digits and _, up to 64 characters. They cannot be yes, no or a unit such as mm, and two names in the same scope may not differ only in capitals.

A value is a length, an angle, a plain number (a count, for example) or yes/no. It can be a formula with + − * / and parentheses and the names of other parameters, such as travel + 100 or units_x * grid - 0.5. The usual order applies. 1 3/8 means one and three eighths; so does 1-3/8 when nothing else is in the field. Inside a longer formula the - is a minus.

What was typed is kept as it is. Calculation does not round; only the display does. If a formula cannot be read, the place of the mistake is shown and the former value stays. The length of names, the reserved words and the rule on capitals are assumed.

A formula can be of any length, but at most 100 brackets can stand inside each other and at most 100 signs can follow each other. One that goes further, typed, pasted or read from a file, is a mistake like any other: "This has more than 100 brackets inside each other", with the place. A project file that holds one opens, and the parameter shows the mistake.

**Rationale.** The limit is far above any real formula. Without it, 20000 brackets used up the stack and ended the app with the member's work (#159).

These are the formulas the tutorials type. Anything more, such as functions, has no source and can be added later without breaking projects.

**Verification.** A table of formulas is evaluated and compared with values worked out by hand.

- TC-1 (GoogleTest): Formulas from the tutorials.
- TC-2 (GoogleTest): Names.
- TC-3 (GoogleTest): Fractions.
- TC-4 (GoogleTest): Mistakes.
- TC-5 (GoogleTest): Ten Gridfinity values in two groups.
- TC-6 (GoogleTest): Very deep and very long formulas.

---

### R-PRM-002 — Units mix freely

**Requires:** R-PRM-001

**Requirement.** A number without a unit means the project's unit. Any number can have its own: 25mm, 0.75", 3 in + 5 mm. The units are mm, cm, m, in, ft and mil for lengths and deg or ° for angles.

HackCAD keeps track of what a value is. A length times a number is a length, and a length divided by a length is a plain number. A result of the wrong kind is refused with both kinds named, for example "This needs a length, but the formula gives an angle".

If a project's units are changed later, nothing changes in size. Each formula remembers the unit its plain numbers were typed in, and the field shows that unit. A parameter that was typed as a plain number and used as a length, such as wall = 2, becomes 2 mm. Results appear as fractions to 1/32, with three decimals, or in millimetres, as the project type sets; hovering shows the other system. Two decimals for millimetres, and the handling of a later change of units, are assumed.

**Rationale.** SRC-16: "Any unit typed is accepted and converted" and "Display rounds; stored values never do". A part must not grow by 25.4 because someone changed a display setting.

**Verification.** Mixed formulas are evaluated in a millimetre and in an inch project, and a project is switched from one to the other.

- TC-1 (GoogleTest): Mixed lengths.
- TC-2 (GoogleTest): Kinds.
- TC-3 (Qt Test): Change the project's units.
- TC-4 (Qt Test): Display.

---

### R-PRM-003 — Values follow each other, and loops are refused

**Requires:** R-PRM-001

**Requirement.** When a value changes, everything that depends on it follows, directly or through other formulas, and only that. The order in the list does not matter. With rail_len = travel + 100, setting travel to 1000 gives 1100, and only features that use one of the two are rebuilt.

A formula that leads back to itself is refused before anything changes, and the loop is named: "a → b → a". If a new value makes a feature impossible, the value stays and the feature shows the problem. Five hundred parameters are evaluated in under 5 ms (assumed numbers).

A chain of parameters that use each other can have any length. Of a loop with more than 20 names the message leaves out those in the middle: "… → c9 → … 4989 more … → c4999 → c0".

**Rationale.** "Refused with the loop named, before anything breaks" is SRC-18's wording. Evaluating only what changed keeps a drag on one value smooth in a large project.

**Verification.** Chains, shared uses and loops of one, two and five names are built, and the evaluated set is read after each change.

- TC-1 (GoogleTest): The camera slider.
- TC-2 (GoogleTest): Loops.
- TC-3 (GoogleTest): Ten uses of wall.
- TC-4 (GoogleTest): A value that breaks a feature.
- TC-5 (GoogleTest): Speed.
- TC-6 (GoogleTest): A chain and a loop of 5000.

---

### R-PRM-004 — Rename and delete without breaking uses

**Requires:** R-PRM-003

**Requirement.** Renaming a parameter changes its name everywhere it is used. Deleting one that nothing uses simply removes it.

If it is in use, HackCAD asks: "wall is used in 10 places. What should replace it?" The first choice puts its present value there as a plain number, so no size changes. The other puts another parameter of the same kind in its place. The places are listed, and clicking one shows it. A replacement that would cause a loop is refused. Deleting and replacing together are one undo step.

**Rationale.** SRC-15 and SRC-18 ask for the question. The plain number comes first because it is the choice that cannot change the model.

**Verification.** A parameter with three uses is renamed, replaced by its value and replaced by another parameter; the formulas and sizes are compared.

- TC-1 (GoogleTest): Rename.
- TC-2 (GoogleTest): Replace by its value.
- TC-3 (GoogleTest): Replace by another parameter.
- TC-4 (Qt Test): The question.

---

### R-PRM-005 — The Parameters panel

**Requires:** R-PRM-003, R-PRM-004

**Requirement.** Parameters on the toolbar opens a table of all named values. Each row has the name, what was typed, the result with its unit, and how many places use it. + Add opens an empty row. Type a name, Tab, a value, Enter, and the next row is ready, so a list of sizes can be typed without the mouse.

Typing yes or no as a value makes a switch. Parameters can be put in named groups, such as System and Bin, and dragged between them. Removing a group keeps its parameters. A change takes effect on Enter or on leaving the field, and the model rebuilds. A row that cannot be worked out is red with the reason. The search field filters by name, and an empty table says how to start. What is being typed is not lost when the panel closes or an undo changes the list: the row is still there when the panel opens again.

**Rationale.** Every tutorial starts here. SRC-25 and SRC-24 enter ten and fifteen values in one go, so speed at the keyboard matters more than decoration.

**Verification.** The ten Gridfinity values are typed with the keyboard alone, and the rows are read back.

- TC-1 (Qt Test): Ten values by keyboard.
- TC-2 (Qt Test): A formula row.
- TC-3 (Qt Test): An error, and the search.
- TC-4 (Qt Test): Empty, and removing a group.
- TC-5 (Qt Test): What is typed stays.

---

### R-PRM-006 — Type a name in any number field

**Requires:** R-PRM-002, R-PRM-003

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

---

### R-PRM-007 — Make a parameter from sizes that exist already

**Requires:** R-PRM-006

**Requirement.** Right-click a size and choose Make parameter. A name is suggested from its label, so "Corner radius" becomes corner_radius, with _2 added if that exists. The parameter takes over the size's value or formula and nothing moves.

Select several sizes that are equal and choose Use one parameter: from then on one name drives them all. If they are not equal, the command is grey and says which values differ. Each is one undo step.

**Rationale.** Members often notice only afterwards that a number returns. SRC-18 lists these two ways under "something you notice you'll reuse" and "tidying up after the fact".

**Verification.** One dimension and then three equal ones are turned into parameters, and the model's volume does not change.

- TC-1 (Qt Test): From a label.
- TC-2 (GoogleTest): A formula moves along.
- TC-3 (Qt Test): Three equal holes.
- TC-4 (Qt Test): Not equal.

---

### R-PRM-008 — A named value shows its name, its number and its uses

**Requires:** R-PRM-006

**Requirement.** A number that comes from a parameter never hides it. It is shown in purple with the name and the value, such as wall = 2 or r_corner = R12; a formula shows its text with the result. Rest the pointer on it for half a second (an assumed time) to see where else the parameter is used, and click a use to go there. Uses include sketch sizes, feature values, conditions, variant columns and other formulas.

The purple keeps a contrast of at least 4.5:1 in every theme, and a screen reader says "from parameter wall".

Double-clicking a purple value edits the parameter itself, so every use changes. The menu also offers to change the formula of just this field.

**Rationale.** "You never have to open the Parameters panel to know what a sketch measures" (SRC-18). Seeing the uses before a change answers "what else will move?".

**Verification.** A parameter with five kinds of uses is queried, and its purple values are read in a sketch, a panel and a table.

- TC-1 (GoogleTest): Every kind of use.
- TC-2 (Qt Test): Purple labels.
- TC-3 (Qt Test): Hover and go.
- TC-4 (Qt Test): Change all or just this.

---

### R-PRM-009 — Project and part scopes

**Requires:** R-PRM-003

**Requirement.** Most parameters belong to the project and can be used everywhere. A part can also have its own. The same name can therefore mean 8 in the back shell and 12 in the front shell. Inside a part, its own value comes first and the project's second. One part cannot read another's values, nor can the project; the message then says which part has the name.

New parameters go to the project unless a part is chosen. A parameter can be moved between the two when nothing that uses it would be left without a value. In the panel the project comes first, then each part with its own values, then the printer, the material and the library parts. A part's value that hides a project value says so.

A part's own value may hide a value of the project on purpose: a new one with the same name is used in that part from then on. Moving and renaming never do this silently. They are refused when a name in a formula would then stand for another value, and the message names the places. A parameter that has the same name in another scope is left alone by renaming and deleting. Deleting a part takes its own parameters along, and one undo brings them all back.

In a project file the project's scope is called `document`, as before; a part's parameters carry the part's ID. Files from before parts had parameters of their own open unchanged. The scope template (C1) waits for parts made from templates: nothing supplies such values yet.

**Rationale.** SRC-18's example is boss_h "in the back shell". Keeping one part from reading another avoids hidden ties; a value that two parts need belongs to the project.

**Verification.** Two parts and the project each define boss_h; each formula's result is read.

- TC-1 (GoogleTest): The same name in two parts.
- TC-2 (GoogleTest): Not across parts.
- TC-3 (GoogleTest): Moving.
- TC-4 (Qt Test): The panel's order.
- TC-5 (GoogleTest): A name keeps its meaning.
- TC-6 (GoogleTest): Circles.
- TC-7 (GoogleTest): A part is deleted.

---

### R-PRM-010 — Printer, material and library values

**Requires:** R-PRM-009

**Requirement.** Some values come from outside the project. printer.slip, printer.press, printer.run, printer.clear and printer.nozzle come from the chosen printer's profile. stock.thickness comes from the stock of the part that uses it: 0.71 in for 3/4 in plywood. They can be used in any formula and are shown with a lock. Here they cannot be changed; a link leads to the profile or the stock where they can.

When another printer or stock is chosen, or the profile changes, everything that uses the value follows. If there is no printer or no stock, the formula says so and keeps its last value.

The settings of a library part, such as rail.length, are the other way round: they can be used under the part's name and can be set from a project formula.

The project keeps a copy of the values of its printer and stock, so that it opens with the same sizes on a computer that does not have that profile. Choosing another printer or stock can be undone.

Stocks come from the stock library (R-WOOD-001) and are chosen as R-WOOD-002 says; the values of the project's stock stand below the heading Material, those of a part's own stock below that part, and the link of C7 opens the panel of the stock, or the milled size when that is what counts. The link to a printer profile is disabled and says that it comes later, as a profile has no place of its own in the window yet.

**Rationale.** A fit belongs to the printer, not to the project. With a read-only value, moving to another printer needs no edit, and nobody tunes a shared profile by accident from within a project.

**Verification.** A formula with printer.slip and one with stock.thickness are read while the printer and the stock are changed.

- TC-1 (GoogleTest): Slip from the printer.
- TC-2 (GoogleTest): Plywood.
- TC-3 (GoogleTest): Set a rail's length.
- TC-4 (GoogleTest): No printer, no stock.
- TC-5 (Qt Test): The locked rows.
- TC-6 (GoogleTest): The values are kept in the project.
- TC-7 (GoogleTest): Names of parts with settings.
- TC-8 (Qt Test): The way to a stock.

---

### R-PRM-011 — Copy a set of parameters between projects

**Requires:** R-PRM-009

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

---

### R-PRM-012 — A condition switches a feature on and off

**Requires:** R-PRM-003

**Requirement.** Any feature can have a condition: a yes/no parameter and the value it must have, such as magnets = yes. When it is met, the feature is built; when it is not, the model is built as if the feature were suppressed. Its settings are kept, so switching back gives exactly the same result.

A later feature that needs something from a switched-off one, such as a fillet on its edge, is not built either, and says why; that is not an error. A feature that was suppressed by hand stays off whatever the condition says. Only yes/no parameters can be conditions. If such a parameter is deleted, the feature is left on or suppressed, as it was at that moment.

**Rationale.** TU-4. SRC-25 step 11 makes magnet holes optional this way. Treating dependent features as "not built" instead of failed keeps a valid variant from looking broken.

**Verification.** The magnet holes are switched off and on again, and the volumes and the names of the faces are compared.

- TC-1 (GoogleTest): Eight magnet holes.
- TC-2 (GoogleTest): A feature that depends on it.
- TC-3 (GoogleTest): Suppressed by hand.
- TC-4 (GoogleTest): What can be a condition.

---

### R-PRM-013 — The Condition row and the greyed step

**Requires:** R-PRM-012

**Requirement.** The last row in every feature's panel is Condition. It reads Always until something else is chosen: magnets = yes, magnets = no, and so on for each yes/no parameter, or New yes/no parameter. Right-click a feature and choose Only when to go straight to it. The model previews the choice.

A feature that is off stays in its place in the history and the tree, in grey. Hovering it says "Off: only when magnets = yes", and one that was suppressed by hand says that instead. A feature can be edited while it is off; the panel then says "Off at the moment".

**Rationale.** UF-68 asks for the same row on every feature, and for the condition on hover, because members wondered where a hidden feature had gone.

**Verification.** Every registered feature type's panel is opened and checked for the row.

- TC-1 (Qt Test): On every panel.
- TC-2 (Qt Test): SRC-25, step 11.
- TC-3 (Qt Test): Edit while off.

---

### R-PRM-014 — A table of variants

**Requires:** R-PRM-006

**Requirement.** Parameters ▸ Variants opens a table. Tick the parameters that should vary, and each becomes a column filled with its present value. Each row is a variant: a name, its values, and a quantity, which the print layout uses. A new row starts as a copy of the selected one. Cells take numbers, formulas and names like any value field, and yes/no parameters are switches. Names must be different.

A variant's values stand in for the project's, which do not change. Printer and material values cannot vary here, since they belong to their profiles. Unticking a column removes its values, and one undo brings them back.

**Rationale.** PM-4 and MX-8. A variant is only a named set of values, so the model exists once and every later fix reaches all sizes.

**Verification.** The four bins of SRC-25 are entered, saved, reopened and evaluated.

- TC-1 (GoogleTest): The four bins.
- TC-2 (Qt Test): Columns and cells.
- TC-3 (GoogleTest): Names and quantities.
- TC-4 (Qt Test): Untick a column.

---

### R-PRM-015 — See a variant, or all of them

**Requires:** R-PRM-014

**Requirement.** Click a row and the model moves to that variant's sizes, within 400 ms, or at once with reduced motion. This sets the parameters and is one undo step. The row that matches the model is highlighted. If a value is then changed by hand, no row is.

Every row has a small picture of its variant, in the same three-quarter view as the history. Show all puts all variants next to each other in the viewport with their names, at least a tenth of the widest one apart. Each row gets a green tick, or a red warning with the reason, such as "Divider 2 runs into a magnet hole". One that fails does not hold up the others. All of this is worked out in the background.

The time, the picture size and the spacing are assumed.

**Rationale.** SRC-25 step 13: "a size that works at 2 × 1 might fail at 3 × 2". Seeing them all before printing is the point of the table. UF-69 asks for the pictures and the movement.

**Verification.** The four bins are clicked and shown together, one of them made to fail, and the states are read.

- TC-1 (Qt Test): Click a row.
- TC-2 (Qt Test): Pictures and movement.
- TC-3 (Qt Test): Show all.
- TC-4 (Qt Test): One that fails.
- TC-5 (GoogleTest): Only what changed.

---

### R-PRM-016 — Export every variant with names built from its values

**Requires:** R-PRM-014

**Requirement.** Export ▸ Batch writes one file per variant, as 3MF or STL. The file name is a pattern in which {units_x} stands for that variant's value, so bin-{units_x}x{units_y}x{units_h} gives bin-2x1x3.3mf. Buttons above the field insert the names. {variant} stands for the variant's name.

Values in names have no unit and at most two decimals. Characters that a file name cannot hold (/ \ : * ? " < > |) become a dash. The finished names are listed while the pattern is typed. An unknown parameter, an empty name, or two variants with the same name stop the export, with the reason.

Other parts of the project, such as the baseplate, can be ticked to go along once, each with its own pattern. A variant that cannot be built is left out and reported while the rest are written. Files that exist are replaced only after a question. The project itself does not change. {variant}, the rounding and the treatment of special characters are assumed.

**Rationale.** MX-8 and UF-71. "Names built from parameters tell you what each file is without opening it" (SRC-25 step 14). Two equal names must stop the export because one size would silently overwrite the other.

**Verification.** The five files of SRC-25 step 14 are written, and their names and contents are checked.

- TC-1 (Qt Test): SRC-25, step 14.
- TC-2 (GoogleTest): Values in names.
- TC-3 (Qt Test): Names that cannot work.
- TC-4 (Qt Test): One that fails, and files that exist.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel |
| 0.21.0 | 2026-12-25 | as built (#54): a clicked row brings the model to its sizes at once, without animation |
| 0.19.14 | 2026-12-20 | as built (#46): the condition sits on the Magnet holes cut that a pattern of steps repeats; replacement by another parameter; Only when on the history menu, disabled with a reason where no panel exists; Off at the moment above the row |
| 0.10.35 | 2026-12-17 | as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first |
| 0.10.10 | 2026-12-16 | as built (#22): keys of a new row, order and groups in the menu, what stays when the panel closes; only Variants and the links to profiles still wait |
| 0.9.1 | 2026-12-15 | as built (#23): scopes, outside values and sets of parameters, with the panel and the paste window |
| 0.8.6 | 2026-12-15 | as built (#161): TC-5 does not judge times in the simulator |
| 0.8.4 | 2026-12-15 | as built (#160): TC says how the time is measured, in batches, the best judged |
| 0.8.1 | 2026-12-15 | as built (#159): formulas and chains of any length on a small stack, at most 100 nested brackets or signs, long loops named in short |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.2 | 2026-12-27 | as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel |
| 0.21.0 | 2026-12-25 | as built (#54): a clicked row brings the model to its sizes at once, without animation |
| 0.19.14 | 2026-12-20 | as built (#46): the condition sits on the Magnet holes cut that a pattern of steps repeats; replacement by another parameter; Only when on the history menu, disabled with a reason where no panel exists; Off at the moment above the row |
| 0.10.35 | 2026-12-17 | as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first |
| 0.10.10 | 2026-12-16 | as built (#22): keys of a new row, order and groups in the menu, what stays when the panel closes; only Variants and the links to profiles still wait |
| 0.9.1 | 2026-12-15 | as built (#23): scopes, outside values and sets of parameters, with the panel and the paste window |
| 0.8.6 | 2026-12-15 | as built (#161): TC-5 does not judge times in the simulator |
| 0.8.4 | 2026-12-15 | as built (#160): TC says how the time is measured, in batches, the best judged |
| 0.8.1 | 2026-12-15 | as built (#159): formulas and chains of any length on a small stack, at most 100 nested brackets or signs, long loops named in short |
| 0.2.0 | 2026-12-14 | Page created |
