**Requirement.** The card offers up to three ways out, and each button says what it does:

- **Keep new** adds the new value and removes one clashing rule, which is named: "Keep 50 · removes: right half is 30". The most recent rule is proposed, and another can be picked. Where no single rule makes room, the button names each one that goes.
- **Keep old** drops the new value, or puts the former one back.
- **Make it a reference** keeps the number on show in grey brackets, such as (60), but enforces nothing. It is offered for sizes only.

Hovering a button previews the result. The choice is one undo step, back to the sketch before the clash.

Every way is solved before it is offered, so a way that is chosen cannot fail. Each clash offers at least one way, and at most 12 ways are tried; the others stay behind "Remove another rule instead". Where one way needs several rules to go, the button names every one of them.

**A way that has to move far (#220).** Where a rule going would let a large part of the sketch move far, such as a side of a triangle made shorter than the other two allow, with a chain of shapes behind it, the quick look does not find that it then holds. When no way out is found at all, each rule is therefore tried again alone with the patient solver, so that every clash that names its rules still offers one.

**Rationale.** The three choices are SRC-15's. Naming the rule that will be removed matters most, because a rule that vanishes unseen is the very problem the card exists to solve.

**Verification.** Each choice is applied to the same clash, and the constraints and geometry are compared.

- TC-1 (GoogleTest): Keep new.
- TC-2 (GoogleTest): Keep old.
- TC-3 (GoogleTest): Make it a reference.
- TC-4 (Qt Test): Preview and undo.
- TC-5 (Qt Test): No reference for a rule without a number.
- TC-6 (GoogleTest): Every way out is solved.
