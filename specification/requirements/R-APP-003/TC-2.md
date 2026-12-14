---
id: TC-2
title: Every message fits the schema
verifies: [C2]
---

GoogleTest, core.

**Given** the published schema, and one example of every command type and event type the core registers.
**When** each is validated, then one example with a required field removed.
**Then** all examples are valid, each reduced one is not, and no registered type lacks an example; `hc_schema_version` equals the version in the schema file.
