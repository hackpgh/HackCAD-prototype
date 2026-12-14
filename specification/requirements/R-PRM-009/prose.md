**Requirement.** Most parameters belong to the project and can be used everywhere. A part can also have its own. The same name can therefore mean 8 in the back shell and 12 in the front shell. Inside a part, its own value comes first and the project's second. One part cannot read another's values, nor can the project; the message then says which part has the name.

New parameters go to the project unless a part is chosen. A parameter can be moved between the two when nothing that uses it would be left without a value. In the panel the project comes first, then each part with its own values, then the printer, the material and the library parts. A part's value that hides a project value says so.

**Rationale.** SRC-18's example is boss_h "in the back shell". Keeping one part from reading another avoids hidden ties; a value that two parts need belongs to the project.

**Verification.** Two parts and the project each define boss_h; each formula's result is read.

- TC-1 (GoogleTest): The same name in two parts.
- TC-2 (GoogleTest): Not across parts.
- TC-3 (GoogleTest): Moving.
- TC-4 (Qt Test): The panel's order.
