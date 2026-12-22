---
id: R-HIST-002
title: Rebuild in the background and drop outdated jobs
status: active
version: 0.10.15
rev: 2
page: REQ.HIST
slot: reqs
order: 2
requires: [R-HIST-001]
source: [F-HIST-1.AC6, F-HIST-5.AC2, F-HIST-5.AC6, F-HIST-5.AC7, F-HIST-2.AC7]
constrained_by: [A-EVAL-1, A-API-1, A-UI-1, ADR-2, ADR-6]
hash: 59e308944e76
pins: [specification@0.20.18]
refs: [A-API-1, A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST run every evaluation on a worker thread, never on the thread that calls the C interface.
C2: A-EVAL-1 MUST cancel a running job for a document when a newer one for that document is requested, and stop it before its next step or within 100 ms, whichever is later.
C3: A-EVAL-1 MUST discard the result of a cancelled or outdated job, except results already stored in the cache.
C4: A-API-1 MUST report the start, each finished step, the end and the cancellation of a job, each with the job number and the document revision it belongs to.
C5: A-EVAL-1 MUST publish a finished rebuild as one change, so that a shell never receives a mix of old and new parts of it.
C6: A-UI-1 MUST keep the last shown model visible and usable until the new one is published.
C7: A-API-1 MUST keep the shapes, meshes and measures that it gives a caller unchanged until the caller fetches the events or waits for the rebuild.
C8: A-API-1 MUST refuse, with a status of its own and without changing anything, a command that names a face or an edge of a body when the rebuild takes longer than 100 ms more or when the body has another shape than the one the caller took over last.
C9: A-API-1 MUST refuse in the same way, without waiting, a view of a face or an edge to sketch on or to project.
C10: A-API-1 MUST offer a function that waits for the rebuild up to a given time, for callers without a window.
C11: A-UI-1 MUST save, undo, switch workspaces and close a project or the window while a job runs; a save writes the document as it is at that moment.
C12: A-EVAL-1 MUST NOT start a job for an edit that changes no step.
V1: A rapid series of edits ends with exactly one published result, for the last edit.
