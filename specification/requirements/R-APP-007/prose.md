**Requirement.** While a project has unsaved changes, a recovery copy is written every 60 seconds. It goes to the member's local application data folder, never to the project file. Writing happens in the background and holds up a change for at most 5 ms (assumed limit). The copy is deleted after a successful save or a normal close. The status bar shows the time of the last copy, or an amber warning with the reason if it could not be written.

That autosave uses a separate copy, rather than overwriting the project, is assumed. It lets a member try something and close without saving.

The app calls the core once a second, and the core decides whether a copy is due. A project that undo brought back to its saved state needs none. The journal of R-APP-008 is written to the same folder. The warning also appears when that cannot be written; the missing lines follow as soon as it is possible again.

**The journal line during a copy (#218).** On a Mac the system sometimes held the journal line of a change for 24 to 61 ms (9 of 120 first runs of TC-2 in an optimised build) while it freed the space of the copy before, deleted a second earlier. The developer decided on 2026-12-17 that the journal stays on the window's thread, since R-APP-008 must lose no change in a crash; the copy was to be written differently first, and the hitch accepted under C3 only if that did not help. Writing past the system's cache or in flushed pieces did not help; keeping the old copy did. So the copy before the newest is kept as a spare and the next copy is written over its space, still under another name, flushed and then renamed, so that a crash always finds a whole copy. From the third copy of a session on, no change was held more than 5 ms in 120 first runs (longest 3.3 ms more than the median). The first two copies of a session still make new files: when the second one was measured, 1 run in 60 had a change held 40.7 ms.

**Rationale.** Autosave must protect work without making decisions for the member or interrupting a drag (AP-1).

**Verification.** GoogleTest with a controllable clock; Qt Test for the status bar.
