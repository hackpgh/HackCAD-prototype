**Requirement.** Rebuilding never runs on the thread that calls the core, so the window stays responsive. When a newer edit arrives, the running job for that document is stopped: before its next step, or within 100 ms if a step is in progress and the kernel allows it (assumed); a long kernel call finishes first, and its result is thrown away. Steps that were already finished stay in the cache. The shell is told when a job starts, when each step is done, and when the job ends or is cancelled, always with the job number and the document revision. A rebuild is published as a whole: the shell shows the old model until the complete new one is ready.

**Rationale.** Dragging produces many edits a second. Only the last one matters, and showing half-finished results would look like a broken model (SRC-15#p42, SRC-15#p45).

**Verification.** A test sends 50 edits in quick succession and looks at the events and the published models.
