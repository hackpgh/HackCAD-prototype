---
id: R-VIEW-005.CR-1
target: R-VIEW-005
kind: revision
version: pending
date: 2026-12-25
issue: "#63"
summary: "as built (#63): references are listed while their sketch is open; free parts and see-through come with assemblies"
from: 991e67b5fec6
to: 041c27d35d89
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -9,3 +9,3 @@
 **Given** the two references "Case openings" (linked) and "Logo", and an open sketch.
-**When** B is pressed, "Case openings" is hidden with its eye button, "Logo" is copied into the sketch and then removed, and the pointer leaves the block.
+**When** B is pressed, "Case openings" is hidden with its eye button, "Logo" is copied into the sketch, which takes its reference away, and the pointer leaves the block.
 **Then** the list showed both with their source; the hidden one is no longer drawn and the pill reads "1 REF · 2 free"; the sketch has Logo's lines; and the block is collapsed at the end.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: What closes it
+verifies: [C3]
+---
+
+Qt Test, shell.
+
+**Given** one reference and the block open.
+**When** B is pressed; or the pill is clicked; or the pointer goes from the pill to the list and later leaves both; or the Line tool is started.
+**Then** each closes the block, except that going from the pill to the list does not; the pill stays.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: A source that goes
+verifies: [C2, C4, C7]
+---
+
+Qt Test, shell.
+
+**Given** a test source with a count and a section of its own, and a reference whose source sketch is deleted.
+**When** the owner of the test source is destroyed, and the list is opened.
+**Then** the count and the section of the test source are gone without a trace, and the reference reads "Source lost".
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-In stage S6 only references are reported. Free parts and see-through come with assemblies.
+**As built (#63).** Only references are reported, and only those of the open sketch. Free parts and see-through come with assemblies (C4 is partly met until then); any part of the app can already add its count and its list (C7). A reference whose source is gone reads "Source lost". Moving the pointer away closes the block after a moment, and neither that nor another tool changes what the member last chose. With only counts and no list, the pill is shown but there is nothing to open.
 
```
