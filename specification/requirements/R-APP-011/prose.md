**Requirement.** The status bar always shows whether the project is saved and which units and precision it uses. It sums up the selection, such as "1 face · 1,600 mm²". It also has room for one message from the active workspace and shows how long the last rebuild took, for 5 seconds (assumed). Ctrl/Cmd+S saves; a new project asks for a place once and suggests its name. Closing with unsaved changes asks "Save changes to ‹name›?" with Save, Don't save and Cancel. Cancel, or a failed save, keeps the project open. A read-only or locked file offers "Save as…".

The same question comes before another project is created or opened. If that project cannot be opened, the old one stays open with its changes, even after "Don't save". A failed save says why and offers another place. When the app adds the ending `.hackcad` to a typed name and a file of that name is there already, it asks for the place again instead of replacing that file.

Undoing back to the saved state counts as saved, so the app does not ask needlessly.

**The summary counts solids (#252).** A sketch selected outside sketch mode is not a body: the summary counts it as nothing, so a sketch alone leaves it blank, as an empty selection does.

**Rationale.** Members should never wonder whether their work is safe.

**Verification.** Qt Test on the real window.
