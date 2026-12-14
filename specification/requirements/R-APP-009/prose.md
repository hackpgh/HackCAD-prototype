**Requirement.** Each project shows lengths in millimetres, inch fractions or decimal inches. This is only a way of showing them: changing it never changes a stored length. Fractions are rounded to the nearest 1/32 and reduced (`1 3/8`). Decimal inches have 3 places. Millimetres have at most 2 places, or 3 in machining projects, without trailing zeros (the 2 is assumed). When the shown text is not exact, the value is marked as rounded, and the rounded text is never saved. Resting the pointer on a length shows it in the other system. The unit can be changed from the status bar and undone.

**Rationale.** Woodworkers read fractions, printers read millimetres, and a project often mixes both (AP-3). Rounding on screen must never creep into the part.

**Verification.** GoogleTest on formatting; Qt Test on the status bar and hover.
