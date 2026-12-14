---
id: TC-4
title: One that fails, and files that exist
verifies: [C8, C9]
---

Framework: Qt Test.

**Given** the table with a fifth row that cannot be built, and a folder that holds bin-2x1x3.stl.

**When** STL is exported, Cancel is chosen at the question, and then Replace on a second try.

**Then** after Cancel the folder is unchanged; after Replace four files are written, and the result names the fifth variant with its reason.
