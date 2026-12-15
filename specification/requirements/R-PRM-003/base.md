---
id: R-PRM-003
title: Values follow each other, and loops are refused
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 3
source: [F-PRM-1.C5, F-PRM-1.AC1, F-PRM-1.AC5, F-PRM-1.AC6]
constrained_by: [A-EVAL-1, A-PRM-1]
requires: [R-PRM-001]
design: [SCR-PARAM-02.S3]
hash: 2adfb58cc104
---

C1: A-PRM-1 MUST evaluate parameters in the order of their dependencies, whatever their order in the list.
C2: A-PRM-1 MUST evaluate again, after a change, only the parameters and fields that depend on it directly or indirectly.
C3: A-PRM-1 MUST refuse a formula that would depend on its own parameter, and name the loop from the edited parameter back to itself, such as "a → b → a".
C4: A-PRM-1 MUST change no value when it refuses a loop.
C5: A-EVAL-1 MUST rebuild the features whose values have changed, and no feature before the first of them.
C6: A-PRM-1 MUST evaluate 500 parameters in under 5 ms on the hardware floor.
C7: A-PRM-1 MUST keep a new value that makes a feature fail, and leave the failure to be shown on that feature.
V1: Chains, shared uses and loops of one, two and five names are built, and the evaluated set is read after each change.
<!-- file: TC-1.md -->
---
id: TC-1
title: The camera slider
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** the list rail_len = travel + 100, belt = rail_len * 2, travel = 500, plate = 8, in that order.

**When** travel becomes 1000.

**Then** rail_len is 1100 and belt 2200, and the evaluated set is {travel, rail_len, belt}.
<!-- file: TC-2.md -->
---
id: TC-2
title: Loops
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** b = a - 1, a = 5; and c1 to c5, where each uses the next and c5 = 1.

**When** a is set to b + 1, then a to a + 1, then c5 to c1.

**Then** the refusals name "a → b → a", "a → a" and "c5 → c1 → c2 → c3 → c4 → c5", and all values are as before.
<!-- file: TC-3.md -->
---
id: TC-3
title: Ten uses of wall
verifies: [C2, C5]
---

Framework: GoogleTest.

**Given** a part of twenty features, where wall is used in ten values of features 8 to 20.

**When** wall changes from 2 to 2.4.

**Then** all ten values are 2.4, and the evaluator built features 8 to 20 and took 1 to 7 from its cache.
<!-- file: TC-4.md -->
---
id: TC-4
title: A value that breaks a feature
verifies: [C7]
---

Framework: GoogleTest.

**Given** a shell with the thickness wall on a box 10 high.

**When** wall becomes 8.

**Then** wall is 8, the shell has an error, and the features before it are built.
<!-- file: TC-5.md -->
---
id: TC-5
title: Speed
verifies: [C6]
---

Framework: GoogleTest.

**Given** 500 parameters in chains of ten.

**When** the first of each chain is changed, 100 times.

**Then** the 95th percentile of the evaluation time is under 5 ms on the CI reference runner.
<!-- file: prose.md -->
**Requirement.** When a value changes, everything that depends on it follows, directly or through other formulas, and only that. The order in the list does not matter. With rail_len = travel + 100, setting travel to 1000 gives 1100, and only features that use one of the two are rebuilt.

A formula that leads back to itself is refused before anything changes, and the loop is named: "a → b → a". If a new value makes a feature impossible, the value stays and the feature shows the problem. Five hundred parameters are evaluated in under 5 ms (assumed numbers).

**Rationale.** "Refused with the loop named, before anything breaks" is SRC-18's wording. Evaluating only what changed keeps a drag on one value smooth in a large project.

**Verification.** Chains, shared uses and loops of one, two and five names are built, and the evaluated set is read after each change.

- TC-1 (GoogleTest): The camera slider.
- TC-2 (GoogleTest): Loops.
- TC-3 (GoogleTest): Ten uses of wall.
- TC-4 (GoogleTest): A value that breaks a feature.
- TC-5 (GoogleTest): Speed.
