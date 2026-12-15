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
