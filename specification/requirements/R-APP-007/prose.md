**Requirement.** While a project has unsaved changes, a recovery copy is written every 60 seconds. It goes to the member's local application data folder, never to the project file. Writing happens in the background and holds up a change for at most 5 ms (assumed limit). The copy is deleted after a successful save or a normal close. The status bar shows the time of the last copy, or an amber warning with the reason if it could not be written.

That autosave uses a separate copy, rather than overwriting the project, is assumed. It lets a member try something and close without saving.

The app calls the core once a second, and the core decides whether a copy is due. A project that undo brought back to its saved state needs none. The journal of R-APP-008 is written to the same folder. The warning also appears when that cannot be written; the missing lines follow as soon as it is possible again.

**Rationale.** Autosave must protect work without making decisions for the member or interrupting a drag (AP-1).

**Verification.** GoogleTest with a controllable clock; Qt Test for the status bar.
