**Requirement.** A dimension either drives the sketch or only measures it. A driving one is black and can be edited with a double-click. One from a parameter is purple and shows the name and the number, such as height = 105. One from a formula is purple with its result. A reference is grey and in brackets, such as (4.96); it follows the geometry and cannot be typed. A dimension in a clash is red with a warning triangle.

The right-click menu turns one kind into the other. A reference made driving keeps its present number; if that cannot hold together with the other rules, the conflict card opens. While something is dragged, the values that change are shown live.

A size that the other sizes already give is placed as a reference at once, with a note in the hint bar that says so; Make driving on its menu is one choice and one undo step.

**Rationale.** SRC-23 step 7 shows why references matter: the member sets the slope, and the rear height (4.96) is what follows from it.

**Verification.** One sketch with all five states is read for its colours, its text and what each state enforces.

- TC-1 (Qt Test): The control pod's side.
- TC-2 (Qt Test): All five looks.
- TC-3 (Qt Test): Editing in place.
- TC-4 (GoogleTest): Change the kind.
- TC-5 (Qt Test): A size that follows from the others.
