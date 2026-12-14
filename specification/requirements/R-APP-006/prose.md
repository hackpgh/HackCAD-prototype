**Requirement.** Each change of the file format comes with one small, tested function that turns version N into version N + 1. An older file is upgraded in memory by running these in order. Before the first save in the new format, the original is kept beside the project as, for example, `bracket.v3.hackcad`; an existing copy is never overwritten. A file from a newer HackCAD is reported as such, with the version that wrote it, and opens only after the member agrees. What this version does not understand is kept (R-APP-005), and the file keeps its higher format number when saved.

Keeping a copy and asking for confirmation are assumed; the sources require migrations and the preservation of unknown fields.

**Rationale.** Members' files outlive app versions, and lab computers are not all updated on the same day.

**Verification.** GoogleTest with a stored sample file for every released format.
