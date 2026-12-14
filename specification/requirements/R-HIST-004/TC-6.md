---
id: TC-6
title: Scheme version and golden names
verifies: [C11]
---

GoogleTest on macOS, Linux and Windows.

**Given** a document saved with scheme version 1, a test scheme version 2 with a migration, and the stored list of names of the Gridfinity bin.

**When** the document is opened with version 2, and the bin is evaluated on each system.

**Then** all references of the document are found after the migration, and the bin's names equal the stored list on all three systems.
