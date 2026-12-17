**Requirement.** When a new size or rule cannot hold together with the ones already there, HackCAD finds the smallest group that disagrees and says so in one sentence with both values: "Width is 50, but the two halves are 30 + 30 = 60". For rules without a chain of lengths it reads, for example, "Line 1 is horizontal, but Line 1 and Line 2 are perpendicular and Line 2 is horizontal".

Nothing in the sketch has changed at this point. The items are marked red, a card opens beside them, and the new rule waits in the card and as a row in the list; the document never holds it. The view can still be turned and zoomed. Esc is the same as keeping the old value, and saving the project leaves the waiting rule out.

**Rationale.** SRC-15 states it plainly: "HackCAD never blocks silently" and "Nothing changes until one is chosen". The smallest group matters, because a list of every rule in the sketch explains nothing. Sometimes no single rule makes room, for example when an upright side of a rectangle is to be level; then the sentence names what stands against the new rule, and the card names everything that has to go.

**Time.** The card opens as soon as the sentence, the rules and the first way out are found; the other ways are looked for on a copy of the model beside the window, which the card says in small grey letters until they come, and the window does not wait for them. The ways a card ends with are the same, in the same order, as when they were all found before the card opened. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes. Measured with `sketch_clash_wishes` after #177: the card with its first way takes 20 ms at the median and 83 ms on average, 8 clashes take over 0.5 s, 2 over 1 s and 1 over 3 s, the slowest 4.7 s; all the ways are there 85 ms after the clash at the median, 9.5 s at the slowest. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve, before any way is looked for, takes about 3 s by itself and cannot yet be cut short. The 8 slow clashes are named in the tests (`wishes::SLOW`, TC-5), which fail when another clash takes more than 1 s, one of them more than 3 s that did not before, or the average passes 0.2 s in an optimised build; on a computer slower than the Mac where these times were measured, each limit is multiplied by how many times slower it runs a fixed piece of work. Issue #177 stays open for the slowest.

**Verification.** The document's hash is the same before the clash and while the card is open.

- TC-1 (GoogleTest): The two halves.
- TC-2 (GoogleTest): A clash of directions.
- TC-3 (Qt Test): The card opens and Esc keeps the old.
- TC-4 (GoogleTest): Saving with the card open.
- TC-5 (GoogleTest): Time of the clashes of the test sketches.
- TC-6 (Qt Test): The waiting rule is a row of the list.
- TC-7 (GoogleTest, Qt Test): The first way at once, the others beside the window.
