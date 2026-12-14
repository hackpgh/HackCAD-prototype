**Requirement.** A number without a unit means the project's unit. Any number can have its own: 25mm, 0.75", 3 in + 5 mm. The units are mm, cm, m, in, ft and mil for lengths and deg or ° for angles.

HackCAD keeps track of what a value is. A length times a number is a length, and a length divided by a length is a plain number. A result of the wrong kind is refused with both kinds named, for example "This needs a length, but the formula gives an angle".

If a project's units are changed later, nothing changes in size. Each formula remembers the unit its plain numbers were typed in, and the field shows that unit. A parameter that was typed as a plain number and used as a length, such as wall = 2, becomes 2 mm. Results appear as fractions to 1/32, with three decimals, or in millimetres, as the project type sets; hovering shows the other system. Two decimals for millimetres, and the handling of a later change of units, are assumed.

**Rationale.** SRC-16: "Any unit typed is accepted and converted" and "Display rounds; stored values never do". A part must not grow by 25.4 because someone changed a display setting.

**Verification.** Mixed formulas are evaluated in a millimetre and in an inch project, and a project is switched from one to the other.

- TC-1 (GoogleTest): Mixed lengths.
- TC-2 (GoogleTest): Kinds.
- TC-3 (Qt Test): Change the project's units.
- TC-4 (Qt Test): Display.
