---
id: R-CAM-040.CR-3
target: R-CAM-040
kind: revision
version: pending
date: 2026-12-30
issue: "#425"
summary: "as built (#425): a setup starts from the blank as the setups before leave it, and says what has to be cut first"
from: b7d18e1f55b3
to: 5d8fad826bd2
---

## Clauses

@ meta.design
- [SCR-CAM-02.E2, SCR-CAM-02.S1]
+ [SCR-CAM-01.S8, SCR-CAM-02.E2, SCR-CAM-02.S1]
@ meta.requires
- [R-CAM-002, R-CAM-003, R-CAM-010]
+ [R-CAM-002, R-CAM-003, R-CAM-010, R-CAM-015]
@ C6 insert after C5
+ A-CAM-1 MUST start every setup from the blank as the facings and pockets over its whole face that are switched on in the setups before leave it, and MUST use this blank for the depths, the paths, the heights above the blank, the check of the bit's length, the zero and the messages of the setup; within a setup the blank at its start stays the reference.
@ C7 insert after C6
+ A-UI-1 MUST say in a setup that starts from a thinner blank which operations have to be cut first, how much each takes off and how thick the blank is then.
@ C8 insert after C7
+ A-UI-1 MUST say when an earlier setup cuts away the face or the point that the zero of a setup lies on, and when a facing takes off tabs of an earlier setup or a part of their height.
@ V2 insert after V1
+ No bit goes deeper into the part than planned, moves quickly through material or cuts lower under the blank than allowed, when the setups are cut in their order.

## Files

```diff
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,13 @@
+---
+id: TC-10
+title: The zero lay on wood that is gone
+verifies: [C8]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a zero on the top of the blank, or a picked point on it, and a setup before that cuts this face away.
+
+**When** the later setup is worked out.
+
+**Then** it says which operation cuts the zero away and that another place or the underside can be chosen; with the zero at a face that stays it says nothing.
--- /dev/null
+++ b/TC-11.md
@@ -0,0 +1,13 @@
+---
+id: TC-11
+title: A facing takes the tabs off
+verifies: [C8]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** an outline with tabs in the first setup and a facing from the other side in the second.
+
+**When** the facing goes as deep as the tabs, or into a part of their height.
+
+**Then** the second setup says that what the tabs hold comes loose, or how much of their height is left; a facing that does not get to them says nothing.
--- /dev/null
+++ b/TC-12.md
@@ -0,0 +1,13 @@
+---
+id: TC-12
+title: Projects without a cut over the whole face stay as they are
+verifies: [C6, C7]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a job with two setups in which nothing faces the blank, and one whose first setup has only pockets inside the face.
+
+**When** the paths and shown depths of the second setup are worked out.
+
+**Then** they are the ones of the whole blank, and there is no message.
--- /dev/null
+++ b/TC-13.md
@@ -0,0 +1,13 @@
+---
+id: TC-13
+title: The window shows what is left
+verifies: [C6, C7]
+---
+
+**Runner.** Qt Test (shell)
+
+**Given** a table top in a blank 1/4 in thicker above it, with an outline in a second setup from below.
+
+**When** facing is added in the first setup and then switched off.
+
+**Then** with the second setup chosen the blank in the view is 3/4 in thick and the line says to face first, also below the depth of the outline; with the first setup chosen, or the facing off, the blank is 1 in thick and the line is gone.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: An outline after a facing in the setup before
+verifies: [C6, V2]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a blank that is 3 mm thicker than the part, faced in the first setup, and the outline in the second setup, for each way of turning the blank and with the zero on top and at the underside.
+
+**When** the blank is cut in the order of the setups.
+
+**Then** the outline ends 0.5 mm below the thinner blank, its shown depth and the moves above it count from the new top, and no move meets the part or goes lower.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: Random setups swept through the blank
+verifies: [C6, C7, C8, V2]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** random parts in random blanks with two or three setups, random flips, zeros, facings that are on or off, pockets, holes and outlines.
+
+**When** the bit of every path is moved through a model of the blank that keeps what the setups before left.
+
+**Then** the blank is as thick as each setup says, no cut goes into the part, no quick move meets material, nothing cuts deeper under the blank than 0.5 mm or the typed distance, and where the zero was cut away the setup says so.
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,13 @@
+---
+id: TC-9
+title: What changes a setup before is noticed
+verifies: [C6, C7]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a job with a facing in the first setup and an outline in the second, whose paths are made.
+
+**When** the depth of the facing changes, it is switched off, it or its setup is deleted, or the setups change places.
+
+**Then** the key of the job changes, the paths of the later setup are made again for the new blank, and the message names what has to be cut now; a change that leaves the blank as it is changes no path of the other setup.
--- a/prose.md
+++ b/prose.md
@@ -6,5 +6,8 @@
 - A depth that does not reach the part, goes deeper than the hole, or differs from what a screw head or the width of a line asks for must be refused with the reason.
+- A setup must start from the blank as the setups before it leave it. When facing in Setup A takes 3 mm off a blank of 18 mm, Setup B counts on 15 mm.
+- The program cannot know what was really cut. It must say what it assumes: what has to be cut first and how thick the blank is then.
+- It must say when the zero of a setup lay on wood that is gone by then, and when a facing takes the tabs off that hold a part.
 
-**Rationale.** The top of the blank can be measured before anything is cut, with a caliper or the touch plate, and most setups have their zero there. The top of the part lies inside the wood until the blank is faced. A facing is as deep as what it takes off, which would be 0 or less from the top of the part. In a setup from below, the side that lies up is the top. How deep a bit reaches counts from the blank as well. The part stays the reference for what is kept, because a pocket belongs to the part and not to the board that was bought.
+**Rationale.** The top of the blank can be measured before anything is cut, with a caliper or the touch plate, and most setups have their zero there. The top of the part lies inside the wood until the blank is faced. A facing is as deep as what it takes off, which would be 0 or less from the top of the part. In a setup from below, the side that lies up is the top. A setup before may have made the blank thinner. Without knowing that, a cut from the other side with its zero on top went deeper than planned by what was faced off, into the table. Only what clears the whole face counts, because only then does the blank lie differently or end elsewhere. A pocket beside standing wood does not change where the blank ends. How deep a bit reaches counts from the blank as well. The part stays the reference for what is kept, because a pocket belongs to the part and not to the board that was bought.
 
-**Verification.** GoogleTest with random parts, blanks, setups, kinds of cut and units, which types each shown number back; Qt Test for the panel.
+**Verification.** GoogleTest with random parts, blanks, setups, kinds of cut and units, which types each shown number back. A second test sweeps the bit through a model of the blank over all setups, with random parts, blanks, zeros, flips and orders; Qt Test for the panel.
```
