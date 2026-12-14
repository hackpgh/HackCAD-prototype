**Requirement.** Every finished change, undo and redo is added to a journal before the app reports it as done. After a crash the project is rebuilt from the last recovery copy (or the saved file) plus the journal, including the undo list. A half-written last entry is ignored. If an entry cannot be replayed, recovery stops just before it and says how many changes were left out. At the first start after a crash, the app asks before anything else: "Restore", "Open last saved version" or "Decide later". Choosing the saved version opens it exactly as saved and deletes the recovery data; deciding later keeps it. A project that is simply open in another HackCAD window is not treated as crashed.

**Rationale.** Autosave alone can lose up to a minute. The journal closes that gap (SRC-15#p57).

**Verification.** A GoogleTest harness that kills a child process, and a Qt Test of the dialog.
