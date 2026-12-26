---
id: M-LIB-2
title: Space library records
status: active
version: 0.21.1
rev: 0
page: ARCH.2
slot: entities
order: 20
level: entity
realizes: [F-LIB-3]
hash: 024f8610509c
---

F1: setting: askForApproval · optional — in the approved folder of the space, in `approval.settings`; off when the file is not there
F2: request: Request · optional — a part waiting for approval: the part file and, beside it, owner, date sent, state (waiting or returned) and reason
F3: earlier: list<Part> · optional — each replaced version of a part of the space, by id and version
F4: suggestion: Suggestion · optional — numbered per part: author, date, text, state (open, taken or closed), reply and an optional changed copy of the part
F5: sample: Sample · optional — a folder with the project file, a picture and title, description, owner, project type, date and what it includes; in the member's folder or the space's
F6: sampleRequest: Sample · optional — a sample waiting for approval in the space, with state and reason
R1: part: → M-LIB-1 (0..*) — the part that a request, an earlier version or a suggestion is about
I1: A file of another member MUST be read as data only, and a faulty one MUST NOT stop the others from being shown
