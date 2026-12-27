---
id: A-DOC-1
title: Document store and command log
status: active
version: pending
rev: 7
page: ARCH.1
slot: elements
order: 2
level: component
realizes: [F-APP-1, F-APP-2, F-TYPE-1, F-HIST-1, F-FAB-1, F-SKT-10, F-SKT-11]
hash: 7a91b7d39e0f
refs: [A-FILE-1, A-PRM-1]
---

P1: provides: `execute(command)` — checks and applies one command atomically; returns the new revision or the reason it was refused
P2: provides: `undo()` and `redo()` — step through the log, across sketch, model and settings changes; commands sent as one group are one step
P3: provides: `snapshot()` — an immutable view of the document as it is now, for other components and threads
P4: provides: command registry — modules register command types with a schema, a check and an apply function
P5: provides: change events — which parts, features and parameters a command touched
P6: provides: reference graph — which items use an item, and a refusal that names the loop when a link would create a cycle
P8: provides: kept geometry — the shapes and meshes of imported bodies as texts under the hash of their content, saved with the project, each once however many steps use it
P7: provides: `preview(command)` — what the document would be after a command, without a log entry or event
U1: uses A-FILE-1 — appends each committed command to the journal; loads and saves the document
U2: uses A-PRM-1 — checks expressions, names and parameter cycles before a command is accepted
K1: Every change to the document MUST go through a registered command; no component edits the document directly
K2: Undo followed by redo MUST restore a document whose saved JSON is byte-identical
K3: The number of undo steps MUST NOT be limited while the document is open
K4: A refused command MUST leave the document and the log unchanged
K5: Item IDs MUST be unique within a document and MUST NOT be reused after a deletion
