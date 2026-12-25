---
id: F-LIB-3.CR-1
target: F-LIB-3
kind: revision
version: pending
date: 2026-12-25
issue: 341
summary: approval for the space library is off until a space turns it on, in Settings (#341, SRC-45)
from: e8836192b039
to: a0db8c623978
---

## Clauses

@ meta.source
- [SRC-15#p18, SRC-15#p29, SRC-15#p48, SRC-15#p51, SRC-15#p58, SRC-16#p15, SRC-18#p31, SRC-18#p40, SRC-24#p25, SRC-25#p17]
+ [SRC-45, SRC-15#p18, SRC-15#p29, SRC-15#p48, SRC-15#p51, SRC-15#p58, SRC-16#p15, SRC-18#p31, SRC-18#p40, SRC-24#p25, SRC-25#p17]
@ AC3 edit
~ A part [-sent-]{+published+} to the space library{+ is on its shelf for other members at once; in a space that has turned approval on, it+} waits for the admin's approval before [-other members-]{+they+} see it (UC-1) [-(SRC-16#p15).-]{+(SRC-45, SRC-16#p15).+}
@ N1 edit
~ The sources disagree: the tutorial shows a published part on the shared shelf at once (SRC-25#p17), the UX design has it wait for approval (SRC-16#p15). [-Approval-]{+The shelf at once+} is followed [-here-]{+here:+} [-and-]{+the+} [-can-]{+space library is expected to+} be [-switched-]{+an open network share. Approval is+} off [-by-]{+until+} [-the-]{+a+} [-space.-]{+space turns it on, for example a business (SRC-45).+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**Change.** A part can be published with a chosen set of open settings and the rest locked, to the member's own library or to the space's library on the network drive. The space library is looked after by an admin, who approves what others see. Whole projects can be published as samples on the start screen. Shared parts show their owner, and others can suggest changes. Nothing shared can contain program code, and projects keep a copy of what they use, so they work offline.
+**Change.** A part can be published with a chosen set of open settings and the rest locked, to the member's own library or to the space's library on the network drive. What is published there is on the shelf at once, since most spaces simply share a network folder. A space that wants control can turn approval on; an admin then approves what others see. Whole projects can be published as samples on the start screen. Shared parts show their owner, and others can suggest changes. Nothing shared can contain program code, and projects keep a copy of what they use, so they work offline.
--- a/usecases/UC-1.md
+++ b/usecases/UC-1.md
@@ -11,2 +11,2 @@
 
-**Outcome:** after approval the part is on a shared shelf with its open settings, its picture and its owner.
+**Outcome:** the part, after approval if the space asks for it, is on a shared shelf with its open settings, its picture and its owner.
```
