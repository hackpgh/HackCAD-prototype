---
id: A-DOC-1
title: Document store and command log
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 2
level: component
realizes: [F-APP-1, F-APP-2, F-TYPE-1, F-HIST-1, F-FAB-1, F-SKT-10, F-SKT-11]
hash: c072f1b972e2
---

P1: provides: `execute(command)` — checks and applies one command atomically; returns the new revision or the reason it was refused
P2: provides: `undo()` and `redo()` — step through the log, across sketch, model and settings changes
P3: provides: `snapshot(revision)` — an immutable view of the document for other components
P4: provides: command registry — modules register command types with a schema, a check and an apply function
P5: provides: change events — which parts, features and parameters a command touched
P6: provides: reference graph — which items use an item, and a refusal that names the loop when a link would create a cycle
U1: uses A-FILE-1 — appends each committed command to the journal; loads and saves the document
U2: uses A-PRM-1 — checks expressions, names and parameter cycles before a command is accepted
K1: Every change to the document MUST go through a registered command; no component edits the document directly
K2: Undo followed by redo MUST restore a document whose saved JSON is byte-identical
K3: The number of undo steps MUST NOT be limited while the document is open
K4: A refused command MUST leave the document and the log unchanged
K5: Item IDs MUST be unique within a document and MUST NOT be reused after a deletion
<!-- file: prose.md -->
Holds the open document and is the only place that changes it. A document stores intent, not geometry: the feature graph plus parameters is the source of truth, and shapes are a disposable cache (SRC-15#p46). Every user action is a serialisable command, so undo, redo, autosave and crash replay all work from one log (SRC-15#p45).

A command names its type and arguments, is checked, then applied as a whole or not at all. The log keeps each command with the change it made and the reverse of that change, so undo is exact and unlimited across sketch and model work. Commands that belong together (one drag, one dialog OK) form a single undo step.

Readers get an immutable snapshot of the document at a revision. That is what lets the evaluator work on another thread while the user keeps editing. The modules (woodworking, electronics, CAM and so on) register their own commands here, which is how every tool stays available in every project type (SRC-15#p45).
