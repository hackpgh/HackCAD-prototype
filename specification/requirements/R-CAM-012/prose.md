**Requirement.** After an edit only the affected toolpaths are made again, in the background. The earlier simulation stops counting at once, before the new paths are ready.

- The toolpath engine must make the affected 2.5D toolpaths again within 2 s of an edit, for the router table job on the minimum hardware.
- The toolpath engine must make again only operations whose inputs changed.
- The toolpath engine must cancel a calculation when a newer edit arrives, and must not publish a result from a cancelled calculation.
- The toolpath engine must mark the job's simulation and its posted files out of date at the moment that the edit is committed.
- The toolpath engine must mark an operation whose path could not be made as a problem, and must not keep showing or posting its earlier path.

**Rationale.** Stale toolpaths that look valid are dangerous. The 2 s budget is from SRC-15#p56.

**Verification.** GoogleTest with a fake clock and slow calculations; a performance test in CI on the router table job. No sequence of edits leaves an old path that looks current.
