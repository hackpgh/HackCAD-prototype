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
<!-- file: TC-1.md -->
---
id: TC-1
title: A log replays to the same document
verifies: [C1, C2]
---

GoogleTest, core.

**Given** an empty document, and the commands: create part "Box"; add an extrude feature 40 × 20 × 10 mm; rename the part to "Base"; set the extrude distance to 12 mm.
**When** each is executed, the log is written to JSON, and the JSON is executed on a second empty document.
**Then** both documents serialise to identical text, the log has exactly 4 entries, and each entry has `schema` 1, a `type`, `args` and a unique `id`.
<!-- file: TC-2.md -->
---
id: TC-2
title: Faulty commands change nothing
verifies: [C3]
---

GoogleTest, core.

**Given** the document from TC-1 and a copy of its serialised text.
**When** it is sent a command of type `does_not_exist`, then one with `schema` 999, then an extrude with the distance `"abc"`.
**Then** each returns an error, naming `type`, `schema` and `distance` in turn, and the text and the log length are unchanged after each.
<!-- file: TC-3.md -->
---
id: TC-3
title: Events name what changed; previews leave no trace
verifies: [C4, C5]
---

GoogleTest, core.

**Given** a document with part "Box" and no pending events.
**When** the extrude distance is previewed at 15, 16 and 17 mm, the part is selected, and then a command sets the distance to 17 mm.
**Then** the log grows by exactly 1, and the events after the command list the extrude feature as changed and nothing as added or removed.
<!-- file: prose.md -->
**Requirement.** A document changes only through commands. Each committed command is written as JSON with a schema number (starting at 1), a type, its arguments and an ID, and is added to the document's command log. Running the written form again gives the same document. A command with an unknown type, a newer schema number or unsuitable arguments is refused with an error that names the field, and nothing changes. After each command the document announces which entities were added, changed or removed. Previews, selections and camera moves are not commands and leave no log entry.

**Rationale.** Undo, redo, autosave and crash recovery all reuse this one log (SRC-15#p45). If any change bypassed it, all four would be wrong at once.

**Verification.** GoogleTest rebuilds documents from their logs and compares them, and feeds in faulty commands.
