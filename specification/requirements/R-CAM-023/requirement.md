---
id: R-CAM-023
title: Nothing unsafe can be posted
status: active
version: pending
rev: 3
page: REQ.CAM
slot: reqs
order: 23
source: [F-CAM-5.AC2, F-CAM-5.AC4, F-CAM-5.C2, F-CAM-4.AC5]
constrained_by: [A-CAM-3, A-CAM-2, A-PROF-1, A-API-1]
design: [DLG-CAM-03.E5, DLG-CAM-03.S1, DLG-CAM-03.S2, DLG-CAM-03.S6, DLG-CAM-03.S7, DLG-CAM-03.I1, UXR-CAM-001.C2, UXR-CAM-001.C3]
requires: [R-CAM-020, R-CAM-022, R-CAM-017, R-CAM-004]
hash: 92c230803f12
refs: [A-API-1, A-CAM-3, A-UI-1]
pins: [specification@0.21.4]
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
C16: A-UI-1 MUST name, before and after saving, the files of earlier posts of the job that are still there and that this post does not replace, with a warning not to run those that no longer match, and MUST NOT delete them.
V1: For each reason there is a job that is refused for it, and the folder is unchanged afterwards.
