---
id: TC-4
title: Nothing is lost on the way
verifies: [C7, C8]
---

Qt Test, shell, with a recovery folder.

**Given** a project "cube" with unsaved changes, a good project file, a damaged one, and a project restored after a crash.
**When** the good file is opened with "Cancel" and then with "Don't save"; the damaged one is opened with "Don't save"; "cube" is saved into a folder that does not exist and then elsewhere; it is saved as `block`, where `block.hackcad` is another file; and the restored project is closed with "Cancel", closed with "Don't save", and, restored once more, saved.
**Then** "cube" and its recovery data stay after "Cancel" and after the damaged file, with a message naming the reason; the good file opens only after "Don't save"; the failed save names its reason and offers "Save as…"; the place is asked for again and the other file is unchanged; and the recovery data of the restored project lasts until "Don't save" or the save.
