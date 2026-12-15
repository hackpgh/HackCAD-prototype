---
id: R-TYPE-008.CR-1
target: R-TYPE-008
kind: correction
version: 0.7.1
date: 2026-12-14
issue: 150
summary: "as built (#150): TC-1 says how the 100 ms of C2 is measured: window and search shown first, best of three times per text, times logged, a deliberately slowed search noticed"
from: f909ac8243c8
to: 2746546f5fb1
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -11 +11,7 @@
 **Then** each tool is the first result for its name; "fil" gives Fillet first; results show within 100 ms; and the project's type and tool sets are unchanged.
+
+How the 100 ms is measured (`CommandSearchTest::itIsFast`): the window and the open search are on the screen first, as they are
+before a member can type, so their first showing is not charged to a key. Then "e", "fil", "a s" and "qqq" are each set into an
+empty field three times, and each time runs from setting the text until the results are laid out and painted. The best of a
+text's three times must be under 100 ms, because a busy computer holds up the search as well; every time is written to the log.
+The same measurement of a search slowed by 110 ms on purpose must come out at 100 ms or more, so the test does notice a slow search.
```
