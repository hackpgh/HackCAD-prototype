**Requirement.** HackCAD measures how long the finished part takes to follow the sketch. If one rebuild takes longer than 1 second, the solid is rebuilt only when the member lets go or types a value, and the hint bar says "Large part: it rebuilds when you let go". The sketch stays as smooth as before. HackCAD returns to rebuilding on a pause when two rebuilds in a row take less than half a second (assumed) or when the sketch is opened again.

**Rationale.** On large models a constant background rebuild helps nobody, and members should know why the picture waits (SRC-28#p8, SRC-29#p10).

**Verification.** A delay is added to one step in a test build; the toaster model is used for the performance check.
