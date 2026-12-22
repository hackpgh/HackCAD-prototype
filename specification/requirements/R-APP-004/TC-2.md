---
id: TC-2
title: Library parts travel in the file
verifies: [C3]
---

GoogleTest, core.

**Given** a project using the template "M3 × 10 socket screw" from a temporary library folder.
**When** the project is saved, the library folder is deleted, and the project is reopened.
**Then** it opens without an error, the screw has the same volume, and `library/` holds one template.

The template is kept with `library::keep`, as an insert will; the library's own test `library_kept.a_project_opens_without_its_library_folder` runs this case.
