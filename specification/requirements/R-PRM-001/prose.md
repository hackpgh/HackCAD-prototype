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
