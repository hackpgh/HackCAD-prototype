---
id: TC-6
title: Scheme version and golden names
verifies: [C11]
---

GoogleTest `names.stored_ones_follow_a_new_rule`, and `corpus.the_names_of_the_bin_are_the_golden_ones` on macOS, Linux and Windows.

**Given** a document saved with scheme version 1, a test scheme version 2 with a migration, and the stored list of names of the Gridfinity bin.

**When** the document is opened with version 2, and the bin is evaluated on each system.

**Then** all references of the document are found after the migration, and the bin's names equal the stored list on all three systems.
