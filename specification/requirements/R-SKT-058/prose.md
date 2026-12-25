**Requirement.** A selected polygon shows its angle beside its number of sides and its width. Typing another one turns it about its centre, and the angle then holds like any size. A button turns it by half a corner, from a corner on top to a flat side on top. Where another rule already sets the direction, the field is grey and says which rule it is.

**Rationale.** The direction of a polygon was set by the second click that drew it, and testers found no way to change it afterwards (SRC-44). For a nut pocket the direction matters: it decides whether the nut goes in with a flat side or with a corner first.

**Verification.** The corners are read after each change.

- TC-1 (Qt Test): A hexagon is turned by typing and by the button.
- TC-2 (Qt Test): A direction held by another rule.
- TC-3 (GoogleTest): A held angle stays through other changes.
- TC-4 (Qt Test): Enter holds the angle that is shown.
