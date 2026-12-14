---
id: R-TYPE-002.CR-1
target: R-TYPE-002
kind: revision
version: 0.4.4
date: 2026-12-14
issue: 7
summary: "as built (#7): what a new type takes from the built-in type it is based on, and which files are read"
from: dc3aaca8b66f
to: b8845ec1d26f
---

## Clauses

@ C7 insert after C6
+ A-PROF-1 MUST take each key that a file with a new ID leaves out from the built-in type named by its `basedOn`, as shipped, and MUST treat such a file without a valid `basedOn` as faulty.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: What a new type is based on
+verifies: [C7]
+---
+
+GoogleTest, core.
+
+**Given** `print3d.json` that changes the name and the shelves of the built-in type, `jewelry.json` with the ID `jewelry`, based on `print3d`, and two files with new IDs, one without `basedOn` and one with a `basedOn` that is no built-in type.
+**When** the profiles are loaded.
+**Then** `jewelry` has the toolbar, shelves and units of the built-in `print3d`, and its ID as its name; the other two are ignored and reported with the key `basedOn`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Profiles are read from the app and then from the folder `profiles/` in the space's shared folder. A space file with the same ID replaces only the keys it contains, so a file that reorders the shelves changes nothing else. A file with a new ID adds a project type. Every file is checked. A faulty one is ignored as a whole, and the app names the file, the key and the reason. If the shared folder does not answer within 2 seconds (assumed), the built-in types are used. A project remembers its type and the built-in type that one was based on, so it opens on a computer without the space's files. Profiles are data and cannot run code.
+**Requirement.** Profiles are read from the app and then from the folder `profiles/` in the space's shared folder. A space file with the same ID replaces only the keys it contains, so a file that reorders the shelves changes nothing else. A file with a new ID adds a project type. It names one of the built-in types as `basedOn` and takes from it every key it does not have, as the app ships that type and not as another space file changed it; without a name it is shown by its ID. Only files ending in `.json` are read, hidden ones are passed over, and a space folder without `profiles/` simply has none. Every file is checked; one over 1 MB, or a second one with an ID already taken, is faulty too. A faulty one is ignored as a whole, and the app names the file, the key and the reason. If the shared folder does not answer within 2 seconds (assumed), the built-in types are used. A project remembers its type and the built-in type that one was based on, so it opens on a computer without the space's files. Profiles are data and cannot run code.
 
```
