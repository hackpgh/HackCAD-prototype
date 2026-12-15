**Requirement.** When a value changes, everything that depends on it follows, directly or through other formulas, and only that. The order in the list does not matter. With rail_len = travel + 100, setting travel to 1000 gives 1100, and only features that use one of the two are rebuilt.

A formula that leads back to itself is refused before anything changes, and the loop is named: "a → b → a". If a new value makes a feature impossible, the value stays and the feature shows the problem. Five hundred parameters are evaluated in under 5 ms (assumed numbers).

A chain of parameters that use each other can have any length. Of a loop with more than 20 names the message leaves out those in the middle: "… → c9 → … 4989 more … → c4999 → c0".

**Rationale.** "Refused with the loop named, before anything breaks" is SRC-18's wording. Evaluating only what changed keeps a drag on one value smooth in a large project.

**Verification.** Chains, shared uses and loops of one, two and five names are built, and the evaluated set is read after each change.

- TC-1 (GoogleTest): The camera slider.
- TC-2 (GoogleTest): Loops.
- TC-3 (GoogleTest): Ten uses of wall.
- TC-4 (GoogleTest): A value that breaks a feature.
- TC-5 (GoogleTest): Speed.
- TC-6 (GoogleTest): A chain and a loop of 5000.
