**Requirement.** The status bar always shows whether the project is saved and which units and precision it uses. It sums up the selection, such as "1 face · 1,600 mm²". It also has room for one message from the active workspace and shows how long the last rebuild took, for 5 seconds (assumed). Ctrl/Cmd+S saves; a new project asks for a place once and suggests its name. Closing with unsaved changes asks "Save changes to ‹name›?" with Save, Don't save and Cancel. Cancel, or a failed save, keeps the project open. A read-only or locked file offers "Save as…".

Undoing back to the saved state counts as saved, so the app does not ask needlessly.

**Rationale.** Members should never wonder whether their work is safe.

**Verification.** Qt Test on the real window.
