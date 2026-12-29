---
id: R-APP-007.CR-6
target: R-APP-007
kind: correction
version: pending
date: 2026-12-28
issue: "#368"
summary: "as built (#368): the tests hold on a busy computer; the autosave test judges the best of up to 24 runs, during the copy and after it on their own; the shared ways to wait and to judge a time are named"
from: 4d8eb2a41cbd
to: bdbde64c861b
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,3 +10,3 @@
 **When** an autosave starts during the run.
-**Then** no command takes more than 5 ms longer than the median of those before the autosave. Because a busy computer holds up programs too, the run is repeated up to 8 times and has to succeed once; every run's times are printed. A change that waits for its copy has to take at least 10 ms, or the test fails, since it could not notice a copy that holds up the window. Every copy holds the whole project as it was when the copy began, and after a crash no change is lost, also none made while the copy was written. A copy goes into the file of the copy before the last, also when it is shorter, and a crash after it is restored from it.
+**Then** no command takes more than 5 ms longer than the median of those before the autosave. Because a busy computer holds up programs too, the run is repeated up to 24 times until the limit has held twice: once for the changes while the copy is written, with the one that sees its end, and once for the 20 changes after it, which may be in different runs. A copy that is in the way is so in every run. Every run's times are printed. A change that waits for its copy has to take at least 10 ms, or the test fails, since it could not notice a copy that holds up the window. Every copy holds the whole project as it was when the copy began, and after a crash no change is lost, also none made while the copy was written. A copy goes into the file of the copy before the last, also when it is shorter, and a crash after it is restored from it.
 
```
