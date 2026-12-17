---
id: R-TYPE-011
title: Show or hide toolbar pictures
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 11
source: [F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3, F-TYPE-5.AC4, F-TYPE-5.C1, F-TYPE-5.C2, F-TYPE-5.C3, SRC-16#p11, SRC-16#p33, SRC-28#p22]
constrained_by: [A-UI-1]
design: [SCR-SHELL-05.E3, SCR-SHELL-05.E4, SCR-SHELL-05.E5, SCR-SHELL-05.E6, SCR-SHELL-05.I4, SCR-SHELL-05.I5, FL-SHELL-06]
requires: [R-TYPE-006, R-TYPE-009]
hash: e0442c89e941
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show each tool as a card with picture, name and description while pictures are shown, on the Model, sketch and tool-set toolbars.
C2: A-UI-1 MUST show compact buttons while pictures are hidden, and the same card after the pointer has rested on a button for 500 ms.
C3: A-UI-1 MUST show pictures by default while guided mode is on and hide them while it is off, until the member uses "Show pictures" or "Hide pictures"; from then on the member's choice applies.
C4: A-UI-1 MUST offer once, when every tool on the visible bar has been used at least 20 times, to hide the pictures, and never again after an answer.
C5: A-UI-1 MUST NOT switch between the two views by itself.
C6: A-UI-1 MUST apply the same choice to the history timeline.
V1: The choice is the same after a restart and for each toolbar.
<!-- file: TC-1.md -->
---
id: TC-1
title: Defaults and choice
verifies: [C1, C2, C3]
---

Qt Test, shell.

**Given** a new member.
**When** the toolbar is read; guided mode is turned off and on; "Hide pictures" is clicked; guided mode is turned off and on; and the pointer rests on Fillet for 400 ms and then 600 ms.
**Then** cards show at first, buttons with guided mode off, cards again; after the click, buttons in every case; and Fillet's card shows after 500 ms, not at 400 ms.
<!-- file: TC-2.md -->
---
id: TC-2
title: One offer
verifies: [C4, C5]
---

Qt Test, shell.

**Given** pictures shown and every tool on the bar used 20 times except one used 19 times.
**When** that one is used; "Keep them" is clicked; and every tool is used 20 more times.
**Then** the offer shows once, after the 20th use; the cards stay; and no second offer shows.
<!-- file: TC-3.md -->
---
id: TC-3
title: The timeline follows
verifies: [C6]
---

Qt Test, shell.

**Given** a project with three features and pictures shown.
**When** "Hide pictures" is clicked and the app is restarted.
**Then** the toolbar and the timeline are both compact, before and after the restart.
<!-- file: prose.md -->
**Requirement.** With pictures shown, each tool is a card with a before-and-after picture, its name and a short description; the bar is about 76 px taller. With pictures hidden, tools are compact buttons, and resting the pointer on one for half a second shows the same card. Pictures show by default with guided mode on. Once a member has clicked "Show pictures" or "Hide pictures", that choice applies on every toolbar and on the history timeline. When every tool on the visible bar has been used 20 times, the app offers once to hide the pictures. It never asks again and never switches by itself.

**Rationale.** Pictures explain a tool faster than words, but cost room that experienced members want (UF-109).

**Verification.** Qt Test with a simulated use count.
