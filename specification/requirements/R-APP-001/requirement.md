---
id: R-APP-001
title: Every change is a versioned command
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 1
source: [F-APP-2.C1, F-APP-1.C2, SRC-15#p45]
constrained_by: [A-DOC-1, M-DOC-1]
hash: 7ab70a7033e7
---

C1: A-DOC-1 MUST change a document only by executing a command; every committed command is one entry in the document's command log.
C2: A-DOC-1 MUST serialise each command as JSON with the fields `schema` (integer, starting at 1), `type`, `args` and `id`, and executing the serialised form MUST give the same document as executing the original.
C3: A-DOC-1 MUST reject a command with an unknown `type`, a newer `schema` or arguments that do not fit the type, return an error naming the field, and leave the document and the log unchanged.
C4: A-DOC-1 MUST emit, after each successful command, events that name every entity added, changed and removed.
C5: A-DOC-1 MUST NOT add a log entry for a preview, a selection or a camera move.
V1: A document rebuilt only from its serialised log equals the original.
