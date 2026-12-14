**Requirement.** A document changes only through commands. Each committed command is written as JSON with a schema number (starting at 1), a type, its arguments and an ID, and is added to the document's command log. Running the written form again gives the same document. A command with an unknown type, a newer schema number or unsuitable arguments is refused with an error that names the field, and nothing changes. After each command the document announces which entities were added, changed or removed. Previews, selections and camera moves are not commands and leave no log entry.

**Rationale.** Undo, redo, autosave and crash recovery all reuse this one log (SRC-15#p45). If any change bypassed it, all four would be wrong at once.

**Verification.** GoogleTest rebuilds documents from their logs and compares them, and feeds in faulty commands.
