---
id: R-CAM-023
title: Nothing unsafe can be posted
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 23
source: [F-CAM-5.AC2, F-CAM-5.AC4, F-CAM-5.C2, F-CAM-4.AC5]
constrained_by: [A-CAM-3, A-CAM-2, A-PROF-1, A-API-1]
design: [DLG-CAM-03.E5, DLG-CAM-03.S1, DLG-CAM-03.S2, DLG-CAM-03.S6, DLG-CAM-03.I1, UXR-CAM-001.C2, UXR-CAM-001.C3]
requires: [R-CAM-020, R-CAM-022, R-CAM-017, R-CAM-004]
hash: a5d88ec8218e
---

C1: A-CAM-3 MUST refuse to post unless a complete simulation exists whose fingerprint equals the job's current inputs.
C2: A-CAM-3 MUST refuse to post any setup of a job while the simulation of any of its setups holds a finding of any kind.
C3: A-CAM-3 MUST refuse to post to a machine profile that is not Ready.
C4: A-CAM-3 MUST name every value that the profile is missing.
C5: A-CAM-3 MUST refuse to post when any operation has no tool, needs a bit, has no path, or is marked as a problem.
C6: A-CAM-3 MUST refuse to post when any feed, plunge or spindle speed is not a finite number greater than zero, or is beyond the machine's limit at the time of posting.
C7: A-CAM-3 MUST refuse to post when a pin check has failed or a grip warning has not been confirmed.
C8: A-CAM-3 MUST make these checks itself on every request, whoever calls.
C9: A-API-1 MUST NOT offer a parameter that skips a posting check.
C10: A-CAM-3 MUST return all reasons at once, each with a code, one plain sentence, and its setup, operation or profile value.
C11: A-CAM-3 MUST NOT create, change or delete any file when it refuses.
C12: A-UI-1 MUST show every reason with a button that opens the place to fix it.
C13: A-UI-1 MUST leave out Save files while any reason exists.
C14: A-CAM-3 MUST remember the fingerprint of the posted job.
C15: A-UI-1 MUST say that the files no longer match when the job changes.
V1: For each reason there is a job that is refused for it, and the folder is unchanged afterwards.
<!-- file: TC-1.md -->
---
id: TC-1
title: Missing, cancelled and old simulations
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** a job that was never simulated, one cancelled at 90%, and one whose stock was made 1 mm thicker after a pass.

**When** each is posted.

**Then** each is refused with "simulate again", and the folder is unchanged.
<!-- file: TC-2.md -->
---
id: TC-2
title: Any finding in any setup
verifies: [C2]
---

**Runner.** GoogleTest (core)

**Given** a two-setup job for each of the six kinds of finding, with the finding only in setup B.

**When** setup A alone is posted.

**Then** it is refused each time, and the finding and setup B are named.
<!-- file: TC-3.md -->
---
id: TC-3
title: A machine that is not ready
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a clean job on "Genmitsu (HackPGH)" as shipped, and then with its travel, feeds and spindle range filled in.

**When** each is posted.

**Then** the first refusal names the travel and the bit-change commands; the second names only the bit-change commands; no file is written.
<!-- file: TC-4.md -->
---
id: TC-4
title: Bad operations
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** copies of a clean job with: no tool, "needs a bit", an empty path, feed 0, feed NaN, plunge -100, and a feed within limits whose profile maximum was lowered afterwards.

**When** each is posted.

**Then** each is refused, and the operation and the value are named.
<!-- file: TC-5.md -->
---
id: TC-5
title: Pins and grip
verifies: [C7]
---

**Runner.** GoogleTest (core)

**Given** a clean job with a pin 1 in off, and one with a grip warning that was not confirmed.

**When** each is posted.

**Then** each is refused for its own reason.
<!-- file: TC-6.md -->
---
id: TC-6
title: Straight to the interface
verifies: [C8, C9, C10, C11]
---

**Runner.** GoogleTest (core)

**Given** a job with three different reasons, and a write-protected marker file in the folder.

**When** posting is called through the C interface with every combination of its options.

**Then** it is refused every time with all three reasons and their codes, and the folder's contents and dates are the same.
<!-- file: TC-7.md -->
---
id: TC-7
title: The dialog when blocked
verifies: [C12, C13]
---

**Runner.** Qt Test (shell)

**Given** the job of TC-6.

**When** Post G-code is clicked.

**Then** three reasons with three buttons are shown, there is no Save files, and the first button opens the operation that it names.
<!-- file: TC-8.md -->
---
id: TC-8
title: Files that no longer match
verifies: [C14, C15]
---

**Runner.** Qt Test (shell)

**Given** a posted job.

**When** a pocket's depth is changed.

**Then** the dialog says that the files with their date no longer match this job.
<!-- file: prose.md -->
**Requirement.** HackCAD writes G-code only when every check passes. The check is made in the core each time files are requested. There is no setting, no shortcut and no administrator option that skips it, and a refusal writes nothing at all.

- The G-code post must refuse to post unless a complete simulation exists whose fingerprint equals the job's current inputs.
- The G-code post must refuse to post any setup of a job while the simulation of any of its setups holds a finding of any kind.
- The G-code post must refuse to post to a machine profile that is not Ready, and must name every value that the profile is missing.
- The G-code post must refuse to post when any operation has no tool, needs a bit, has no path, or is marked as a problem.
- The G-code post must refuse to post when any feed, plunge or spindle speed is not a finite number greater than zero, or is beyond the machine's limit at the time of posting.
- The G-code post must refuse to post when a pin check has failed or a grip warning has not been confirmed.
- The G-code post must make these checks itself on every request, whoever calls, and the core's interface must not offer a parameter that skips a posting check.
- The G-code post must return all reasons at once, each with a code, one plain sentence, and its setup, operation or profile value, and must not create, change or delete any file when it refuses.
- The app window must show every reason with a button that opens the place to fix it, and must leave out Save files while any reason exists.
- The G-code post must remember the fingerprint of the posted job, and the app window must say that the files no longer match when the job changes.

**Rationale.** Wrong G-code can injure someone or crash a machine (SRC-15#p56), so this is the most important requirement in the CAM area. The check is in the core, because a button that is greyed out protects only that button. All reasons are listed together so that members do not fix one, try again and meet the next.

**Verification.** GoogleTest has one refusing case for every reason, checks combinations, and calls the C interface directly. Each test also compares the output folder before and after. Qt Test checks the dialog. For each reason there is a job that is refused for it, and the folder is unchanged afterwards.
