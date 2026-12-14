**Requirement.** Every finished change, undo and redo is added to a journal before the app reports it as done. After a crash the project is rebuilt from the last recovery copy (or the saved file) plus the journal, including the undo list. A half-written last entry is ignored. If an entry cannot be replayed, recovery stops just before it and says how many changes were left out. At the first start after a crash, the app asks before anything else: "Restore", "Open last saved version" or "Decide later". Choosing the saved version opens it exactly as saved and deletes the recovery data; deciding later keeps it. A project that is simply open in another HackCAD window is not treated as crashed.

The journal is replayed from the saved file, or from the new project, because that brings back every undo step since. When the file is missing or is not the same any more, or the journal is damaged, the newest recovery copy is the start; the undo list then begins at that copy. In the first minute after a change there is no copy yet, so if the file disappears in that time too, there is nothing to rebuild from.

"Handed to the operating system" protects against a crash of HackCAD, not against a power cut: after one, the last changes may be missing, but those up to the last recovery copy are on the disk.

**Rationale.** Autosave alone can lose up to a minute. The journal closes that gap (SRC-15#p57).

**Verification.** A GoogleTest harness that kills a child process, and a Qt Test of the dialog.
