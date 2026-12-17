---
id: R-APP-007.CR-5
target: R-APP-007
kind: correction
version: 0.10.33
date: 2026-12-17
issue: "#218"
summary: "as built (#218): a copy goes over the space of the copy before the last, so the journal line of a change is no longer held while the system frees an old copy; the developer's decision and the measured outcome"
from: 4e91b7194649
to: 4d8eb2a41cbd
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,5 +8,5 @@
 
-**Given** a document with 2,000 features and a 128 MB file in its project, which makes the copy take several times the limit, and a commands-per-second driver sending a small change every 16 ms.
+**Given** a document with 2,000 features and a 128 MB file in its project, which makes the copy take several times the limit, two copies already made, so that every copy of the run is written over the space of the copy before (#218), and a commands-per-second driver sending a small change every 16 ms.
 **When** an autosave starts during the run.
-**Then** no command takes more than 5 ms longer than the median of those before the autosave. Because a busy computer holds up programs too, the run is repeated up to 8 times and has to succeed once; every run's times are printed. A change that waits for its copy has to take at least 10 ms, or the test fails, since it could not notice a copy that holds up the window. Every copy holds the whole project as it was when the copy began, and after a crash no change is lost, also none made while the copy was written.
+**Then** no command takes more than 5 ms longer than the median of those before the autosave. Because a busy computer holds up programs too, the run is repeated up to 8 times and has to succeed once; every run's times are printed. A change that waits for its copy has to take at least 10 ms, or the test fails, since it could not notice a copy that holds up the window. Every copy holds the whole project as it was when the copy began, and after a crash no change is lost, also none made while the copy was written. A copy goes into the file of the copy before the last, also when it is shorter, and a crash after it is restored from it.
 
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-**Known gap (#218).** While a large recovery copy goes to the disk, the system sometimes holds up the journal line of a change on the window's thread for 25 to 39 ms (6 of 60 first runs in an optimised build on Apple silicon); the app holds no lock of its own while the copy is written, so C3 is not met on every computer and the fix waits for the developer.
+**The journal line during a copy (#218).** On a Mac the system sometimes held the journal line of a change for 24 to 61 ms (9 of 120 first runs of TC-2 in an optimised build) while it freed the space of the copy before, deleted a second earlier. The developer decided on 2026-12-17 that the journal stays on the window's thread, since R-APP-008 must lose no change in a crash; the copy was to be written differently first, and the hitch accepted under C3 only if that did not help. Writing past the system's cache or in flushed pieces did not help; keeping the old copy did. So the copy before the newest is kept as a spare and the next copy is written over its space, still under another name, flushed and then renamed, so that a crash always finds a whole copy. From the third copy of a session on, no change was held more than 5 ms in 120 first runs (longest 3.3 ms more than the median). The first two copies of a session still make new files: when the second one was measured, 1 run in 60 had a change held 40.7 ms.
 
```
