---
id: R-HIST-002
title: Rebuild in the background and drop outdated jobs
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 2
requires: [R-HIST-001]
source: [F-HIST-1.AC6, F-HIST-5.AC2, F-HIST-2.AC7]
constrained_by: [A-EVAL-1, A-API-1, A-UI-1, ADR-2, ADR-6]
hash: 64f870b61691
pins: [specification@0.10.1]
---

C1: A-EVAL-1 MUST run every evaluation on a worker thread, never on the thread that calls the C interface.
C2: A-EVAL-1 MUST cancel a running job for a document when a newer one for that document is requested, and stop it before its next step or within 100 ms, whichever is later.
C3: A-EVAL-1 MUST discard the result of a cancelled or outdated job, except results already stored in the cache.
C4: A-API-1 MUST report the start, each finished step, the end and the cancellation of a job, each with the job number and the document revision it belongs to.
C5: A-EVAL-1 MUST publish a finished rebuild as one change, so that a shell never receives a mix of old and new parts of it.
C6: A-UI-1 MUST keep the last shown model visible and usable until the new one is published.
V1: A rapid series of edits ends with exactly one published result, for the last edit.
