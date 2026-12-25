**Requirement.** When a project file is damaged, HackCAD says so and why. If it still has an automatic copy of that project, it offers "Open last autosave" with the copy's date and time. The copy opens as a project without a file name, so saving asks for a place and never writes over the damaged file by itself. The automatic copy is kept until then.

HackCAD deletes the automatic copy after a normal save or close (R-APP-007 C4). So the offer is there when HackCAD or the computer stopped in the middle of work, and not for a file that was damaged long after it was closed.

**Rationale.** The start screen was designed with this choice, but no requirement had it (SRC-45). A disk or network drive that fails while saving is just the moment at which the copy is still there.

**Verification.** Qt Test with prepared files.
