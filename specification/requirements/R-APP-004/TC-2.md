---
id: TC-2
title: Library parts travel in the file
verifies: [C3]
---

GoogleTest, core.

**Given** a project using the template "M3 × 10 socket screw" from a temporary library folder.
**When** the project is saved, the library folder is deleted, and the project is reopened.
**Then** it opens without an error, the screw has the same volume, and `library/` holds one template.

Not covered yet: there are no library parts. What is tested is that an entry in `library/` stays in the file when the project is opened, changed and saved. The whole case comes with R-LIB-004.
