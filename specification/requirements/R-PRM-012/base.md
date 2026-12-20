---
id: R-PRM-012
title: A condition switches a feature on and off
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 12
source: [F-PRM-4.C1, F-PRM-4.AC1, F-PRM-4.AC3]
constrained_by: [A-DOC-1, A-EVAL-1, A-PRM-1]
requires: [R-PRM-003]
hash: 7c3fb8774115
pins: [specification@0.19.8]
---

C1: A-DOC-1 MUST store on any feature an optional condition made of a yes/no parameter and the wanted value yes or no.
C2: A-EVAL-1 MUST build the feature only when the condition is met, and otherwise pass the model on as if the feature were suppressed.
C3: A-EVAL-1 MUST keep the feature's settings and references while it is off, and build the same result when it is on again.
C4: A-EVAL-1 MUST mark as "not built, because ‹feature› is off" a later feature that needs geometry of a feature that is off, and not report it as an error.
C5: A-PRM-1 MUST refuse a parameter that is not yes/no as a condition.
C6: A-EVAL-1 MUST keep a feature off that the member has suppressed, whatever its condition says.
C7: A-PRM-1 MUST count a condition as a use of its parameter, and on replacement by its value remove the condition when it was met and suppress the feature when it was not.
V1: The magnet holes are switched off and on again, and the volumes and the names of the faces are compared.
<!-- file: TC-1.md -->
---
id: TC-1
title: Eight magnet holes
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** a 2 × 1 bin with a pattern of eight Ø6 × 2 holes, with the condition magnets = yes.

**When** magnets becomes no, and then yes.

**Then** the volume grows by 8 × π × 9 × 2 = 452.39 mm³ within 0.1 and then returns to the first value, and the holes' faces have the same names as before.
<!-- file: TC-2.md -->
---
id: TC-2
title: A feature that depends on it
verifies: [C4]
---

Framework: GoogleTest.

**Given** a chamfer on the edges of those holes.

**When** magnets becomes no.

**Then** the chamfer's status is "not built, because Magnet holes is off", and the rebuild reports no errors.
<!-- file: TC-3.md -->
---
id: TC-3
title: Suppressed by hand
verifies: [C6]
---

Framework: GoogleTest.

**Given** the pattern, suppressed, with magnets = yes.

**When** magnets becomes no and then yes.

**Then** the pattern is not built at any time.
<!-- file: TC-4.md -->
---
id: TC-4
title: What can be a condition
verifies: [C5, C7]
---

Framework: GoogleTest.

**Given** wall = 2 and magnets = no.

**When** wall is set as a condition; then magnets is deleted and replaced by its value.

**Then** the first is refused with "A condition needs a yes/no parameter"; afterwards the pattern has no condition and is suppressed.
<!-- file: prose.md -->
**Requirement.** Any feature can have a condition: a yes/no parameter and the value it must have, such as magnets = yes. When it is met, the feature is built; when it is not, the model is built as if the feature were suppressed. Its settings are kept, so switching back gives exactly the same result.

A later feature that needs something from a switched-off one, such as a fillet on its edge, is not built either, and says why; that is not an error. A feature that was suppressed by hand stays off whatever the condition says. Only yes/no parameters can be conditions. If such a parameter is deleted, the feature is left on or suppressed, as it was at that moment.

**Rationale.** TU-4. SRC-25 step 11 makes magnet holes optional this way. Treating dependent features as "not built" instead of failed keeps a valid variant from looking broken.

**Verification.** The magnet holes are switched off and on again, and the volumes and the names of the faces are compared.

- TC-1 (GoogleTest): Eight magnet holes.
- TC-2 (GoogleTest): A feature that depends on it.
- TC-3 (GoogleTest): Suppressed by hand.
- TC-4 (GoogleTest): What can be a condition.
