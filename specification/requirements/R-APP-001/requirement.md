---
id: R-APP-001
title: Every change is a versioned command
status: active
version: 0.3.4
rev: 1
page: REQ.APP
slot: reqs
order: 1
source: [F-APP-2.C1, F-APP-1.C2, SRC-15#p45]
constrained_by: [A-DOC-1, M-DOC-1]
hash: 6b65455ecde4
refs: [A-DOC-1]
pins: [specification@0.10.27]
---

C1: A-DOC-1 MUST change a document only by executing a command; every committed command is one entry in the document's command log.
C2: A-DOC-1 MUST serialise each command as JSON with the fields `schema` (integer, starting at 1), `type`, `args` and `id`, and `group` when it belongs to a group, and executing the serialised form MUST give the same document as executing the original.
C3: A-DOC-1 MUST reject a command with an unknown `type`, a newer `schema`, arguments that do not fit the type, a field it does not know or an `id` that is already in the log, return an error naming the field, and leave the document and the log unchanged.
C4: A-DOC-1 MUST emit, after each successful command, undo and redo, an event that names every entity added, changed and removed.
C5: A-DOC-1 MUST NOT add a log entry for a preview, a selection or a camera move.
V1: A document rebuilt only from its serialised log equals the original.
