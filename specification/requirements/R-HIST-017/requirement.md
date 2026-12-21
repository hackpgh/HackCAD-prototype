---
id: R-HIST-017
title: Rebuild on release when a part is heavy
status: active
version: 0.19.10
rev: 1
page: REQ.HIST
slot: reqs
order: 17
requires: [R-HIST-016]
source: [F-HIST-5.AC4]
constrained_by: [A-UI-1, A-EVAL-1, A-HELP-1]
design: [SCR-MODEL-04.S4, SCR-MODEL-04.I3]
hash: 37ecefcf4936
pins: [specification@0.19.16]
refs: [A-UI-1]
---

C1: A-UI-1 MUST measure the time from the request to the published result for every rebuild caused by the open sketch.
C2: A-UI-1 MUST switch the open sketch to rebuild on release when one rebuild takes longer than 1,000 ms, and show "Large part: it rebuilds when you let go" in the hint bar.
C3: A-UI-1 MUST NOT request a rebuild during a drag while on release applies, and MUST still rebuild at the end of a drag and on typed values.
C4: A-UI-1 MUST return to rebuilding on a pause when the sketch is opened again, or when two rebuilds in a row take less than 500 ms.
V1: A part with an artificial delay switches at the limit and back.
