---
id: TC-5
title: Actions are pinned and may only read
verifies: [C8]
---

**Given** a workflow that uses an action by a tag, and one that uses an action without an entry in `docs/dependencies.md`.
**When** the tests `build.dependency_check`, `dependency_record` and `build.workflow` run.
**Then** both workflows are refused by name; the project's own workflow passes, and its only permission is `contents: read`.
