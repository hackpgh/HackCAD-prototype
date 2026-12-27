---
id: TC-4
title: All or none, and the last folder
verifies: [C7, C8]
---

GoogleTest and Qt Test. Automated: core test `process_export.reasons`; shell test `process_export_dialog_test.stoppedByCancel`. That the last export's quality and the printer's slicer are used is not tested.

**Given** the mill stand,
**when** the export is stopped while the files are made, and a group cannot be written,
**then** nothing is written after a stop, and the group that fails leaves no file of its own while the others are written.
