---
id: TC-2
title: Missing files and slow drives
verifies: [C2]
---

Qt Test, shell, with a file layer that answers for one folder only after 10 s.

**Given** a recent list with one deleted file and one on the slow folder.
**When** the start screen opens; then "Locate…" is used to pick the moved file.
**Then** the screen is usable within 1 s; the deleted one reads "File not found"; the slow one shows its name without a thumbnail until it answers; and the located file opens and its entry is corrected.
