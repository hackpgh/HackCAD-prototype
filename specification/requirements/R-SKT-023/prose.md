**Requirement.** When a new size or rule cannot hold together with the ones already there, HackCAD finds the smallest group that disagrees and says so in one sentence with both values: "Width is 50, but the two halves are 30 + 30 = 60". For rules without a chain of lengths it reads, for example, "Line 1 is horizontal, but Line 1 and Line 2 are perpendicular and Line 2 is horizontal".

Nothing in the sketch has changed at this point. The items are marked red, a card opens beside them, and the new rule waits. The view can still be turned and zoomed. Esc is the same as keeping the old value, and saving the project leaves the waiting rule out.

**Rationale.** SRC-15 states it plainly: "HackCAD never blocks silently" and "Nothing changes until one is chosen". The smallest group matters, because a list of every rule in the sketch explains nothing. Sometimes no single rule makes room, for example when an upright side of a rectangle is to be level; then the sentence names what stands against the new rule, and the card names everything that has to go.

**Verification.** The document's hash is the same before the clash and while the card is open.

- TC-1 (GoogleTest): The two halves.
- TC-2 (GoogleTest): A clash of directions.
- TC-3 (Qt Test): The card opens and Esc keeps the old.
- TC-4 (GoogleTest): Saving with the card open.
