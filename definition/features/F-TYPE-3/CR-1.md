---
id: F-TYPE-3.CR-1
target: F-TYPE-3
kind: revision
version: 0.4.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): groups of tools shown side by side can be shrunk to their names, kept per member (C6, AC6)"
from: de737ec4f0e4
to: 8f261c012c1f
---

## Clauses

@ meta.source
- [SRC-15#p21, SRC-15#p23, SRC-15#p34, SRC-15#p35, SRC-16#p2, SRC-16#p3, SRC-16#p4, SRC-16#p33, SRC-18#p29]
+ [SRC-15#p21, SRC-15#p23, SRC-15#p34, SRC-15#p35, SRC-16#p2, SRC-16#p3, SRC-16#p4, SRC-16#p33, SRC-18#p29, SRC-34]
@ C6 insert after C5
+ When several groups of tools are showing side by side, the member can shrink the groups they are not using to their names, keeping the group they work with in full, and the choice is kept for them. Must.
@ AC6 insert after AC5
+ With all tools showing in a narrow window, a member can shrink every group except Electronics to its name so that all Electronics tools are on the bar, and the groups stay shrunk in the next project they open (SRC-34) (UC-2).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Done when.** Four workspaces appear in a machining project and Print joins once a body is to be printed; selection and undo survive a change of workspace; a face offers sketch, push-pull, fillet and hole; and typing "gear" finds the gear pair tool in any project.
+
+**Shrinking groups (SRC-34).** When every tool shows, grouped by craft, the bar overflows on a laptop. A member can shrink the groups they are not using down to their names and keep the one they care about in full; the choice follows the member.
```
