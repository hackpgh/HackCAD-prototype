---
id: R-APP-004.CR-1
target: R-APP-004
kind: revision
version: 0.4.2
date: 2026-12-14
issue: 5
summary: "as built (#5): stored without compression, deflate is read; what is refused; parameters, shells, library parts and the cache are not there to test yet"
from: 8a52517f98a3
to: aca712b7521d
---

## Clauses

@ C7 insert after C6
+ A-FILE-1 MUST refuse an archive that has two entries with the same name, is split, or is larger than 4 GB.
@ C8 insert after C7
+ A-FILE-1 MUST store its own entries without compression, and read entries packed with deflate as well.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,4 +8,6 @@
 
-**Given** a project in mm with the parameter `wall = 2`, a 40 × 20 × 10 mm extrude and a 2 mm shell open at the top.
-**When** it is saved, unzipped for inspection, reopened, then reopened again after `cache/` is deleted, and again after one byte of a cache file is changed.
-**Then** the archive holds `manifest.json` with the format version, app version and `mm`, and `document.json` with the parameter and both features; all three reopened projects serialise to the saved text; and the body's volume is 3,392 mm³ (8,000 less a 36 × 16 × 8 mm hollow) within 0.001 %.
+**Given** a project in mm with two extrudes, 40 × 20 × 10 mm and 36 × 16 × 8 mm, under a file name with letters beyond ASCII.
+**When** it is saved, unzipped for inspection, reopened, then reopened again with an entry in `cache/` that another program made, after one byte of it is changed, and after it is deleted.
+**Then** the archive holds `manifest.json` with the format version, app version and `mm`, and `document.json` with both features; all reopened projects serialise to the saved text; and the volumes are 8,000 and 4,608 mm³ within 0.001 %.
+
+Not covered yet: a parameter (R-PRM-001), a shell feature (R-FEAT-013) and a cache that HackCAD makes itself (R-HIST-001), because there are none.
--- a/TC-2.md
+++ b/TC-2.md
@@ -11 +11,3 @@
 **Then** it opens without an error, the screw has the same volume, and `library/` holds one template.
+
+Not covered yet: there are no library parts. What is tested is that an entry in `library/` stays in the file when the project is opened, changed and saved. The whole case comes with R-LIB-004.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Archives of other programs, and damaged ones
+verifies: [C5, C7, C8]
+---
+
+GoogleTest, core; with the memory checks in the automatic builds.
+
+**Given** a project file that another program packed again with deflate; archives with the same entry twice, an index that gives the same bytes to several entries, or an encrypted entry; and 10,000 copies of good files with one to four random bytes changed, some with the end cut off.
+**When** each is read and its entries are unpacked.
+**Then** the first gives the same project as the original, the next three give an error, and no copy causes a crash, a memory error or more output than the limit.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,6 @@
 **Requirement.** A project is one zip file ending in `.hackcad`. It contains `manifest.json` (format version, app version, units, thumbnail reference), `document.json` (parameters, parts, features, sketches, assemblies, drawings), a `library/` folder with a copy of every library template used, and optionally a thumbnail and a shape cache. The project opens from these alone, so neither the library nor a network is needed. The cache is only a shortcut: if it is missing, damaged or old, shapes are rebuilt. A file that is not a zip, or lacks a readable manifest or document, is refused with a message naming the file and the missing part, and is left untouched. Files are shared between members, so entries that try to write outside the archive are rejected, and reading stops at 1 GB of unpacked JSON (limit assumed).
+
+Entries are stored without compression: autosave is quicker, and no library for zip files is needed. Other programs compress when they pack a project again, so reading deflate is built in.
+
+This HackCAD makes no thumbnail and no shape cache, and has no library parts, parameters or drawings yet. It keeps what it finds in `library/`, drops a cache when it saves, and leaves out of `document.json` what a project cannot have yet.
 
```
