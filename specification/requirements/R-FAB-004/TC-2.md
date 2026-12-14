---
id: TC-2
title: Only the tree changes
verifies: [C3, C4]
---

Qt Test.

**Given** the same project with a Gantry body selected and the filter print,
**when** the test counts visible bodies in the view, reads the selection and undo history, and sets a bought body to print,
**then** 5 bodies are visible, the selection and history did not change with the filter, and the changed body appears in the tree.
