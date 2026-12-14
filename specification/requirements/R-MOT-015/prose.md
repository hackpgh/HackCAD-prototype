**Requirement.** The weight of everything that moves with the mechanism is compared with the range that its maker states, and the result is said in words.

- The motion engine must work out the moving weight as volume x density over the moving part and everything fixed to it, without reference bodies, within 1%.
- The motion engine must show green when the weight is within the range including its ends, amber when it is below the range but at least half of its lower end, and red when it is above the range or less than half of its lower end.
- The motion engine must state the effect: below the range, "would rise a little on its own"; far below, "would spring up by itself"; above, "may fall when you let go".
- The motion engine must suggest, when the result is not green, the library mechanism of the same kind whose range includes the weight and has its middle nearest to it, or say which range to look for when there is none.
- The motion engine must update the result within 200 ms of a rebuild while the dialog is open, and must warn in the Joints list when a mechanism in use stops being green after the dialog was closed.
- The motion engine must report "weight unknown", without a colour, when any moving part has no material or no density, and name that part.
- The motion engine must replace the mechanism by the suggestion with one click, keeping its joints where the mounting pattern is the same, and otherwise asking for its place.

**Rationale.** UF-47 asks for the live check, and SRC-26#p13 gives the numbers and wording. **Assumed:** the limits of amber and red; a panel that is too heavy is red because it can fall on someone. A weight worked out without one part's material would look right and be wrong.

**Verification.** GoogleTest with weights at and around each limit; Qt Test for the wording. 10.2 lb on a 14 to 22 lb mechanism shows amber and suggests the light-duty model.
