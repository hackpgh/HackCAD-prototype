---
id: R-CAM-040.CR-5
target: R-CAM-040
kind: correction
version: pending
date: 2026-12-30
issue: "#427"
summary: "as built (#427): all cuts of the setups before count together; where the thickness cannot be told the setup says so and asks to measure"
from: bd74bb111801
to: ff372a5368fe
---

## Clauses

@ C6 edit
~ A-CAM-1 MUST start every setup from the blank as [-the-]{+all+} [-facings-]{+cuts+} [-and pockets over its whole face-]{+together+} that are switched on{+ and have a path+} in the setups before leave it,{+ where the highest material that is left on a side is where the blank ends,+} and MUST use this blank for the depths, the paths, the heights above the blank, the check of the bit's length, the zero and the messages of the setup; within a setup the blank at its start stays the reference.
@ C7 edit
~ A-UI-1 MUST say in a setup that starts from a thinner blank which operations have to be cut first, how much [-each-]{+each,+} [-takes-]{+or several of them together, take+} off and how thick the blank is then.
@ C8 edit
~ A-UI-1 MUST say when an earlier setup cuts [-away-]{+away, or may cut away,+} the face or the point that the zero of a setup lies on, and when a facing takes off tabs of an earlier setup or a part of their height.
@ C9 insert after C8
+ A-CAM-1 MUST, when it cannot be told how thick the blank is in a setup, count on the thickness with which no cut gets deeper than planned, and A-UI-1 MUST say then why it is not certain, on which thickness the setup counts, how thin or thick the blank may be instead, and to measure it before cutting.

## Files

```diff
--- a/TC-12.md
+++ b/TC-12.md
@@ -2,3 +2,3 @@
 id: TC-12
-title: Projects without a cut over the whole face stay as they are
+title: Projects whose cuts leave the face standing stay as they are
 verifies: [C6, C7]
--- /dev/null
+++ b/TC-14.md
@@ -0,0 +1,13 @@
+---
+id: TC-14
+title: Cuts that clear a face together
+verifies: [C6, C7, V2]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a part whose face two pockets clear to the same depth, both in setup A or one in A and one in B, and the same part with one facing of that depth.
+
+**When** an outline is planned in the next setup, with every flip and the zero on top and at the underside.
+
+**Then** the blank is as thick and the outline ends as deep as after the one facing, and the message names both pockets and says that they take it off together.
--- /dev/null
+++ b/TC-15.md
@@ -0,0 +1,13 @@
+---
+id: TC-15
+title: Two depths side by side
+verifies: [C6, C8]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a part with one half lower than the other, and a pocket on each half that clears it.
+
+**When** the next setup is worked out, not turned over and turned over.
+
+**Then** the blank is as thick as at the higher half, and the setup says when the zero lies where the lower half was cut.
--- /dev/null
+++ b/TC-16.md
@@ -0,0 +1,13 @@
+---
+id: TC-16
+title: A rest is left standing
+verifies: [C6, C9]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** cuts that leave a strip at one edge, a sliver between two cuts, a corner that the round bit does not get into, a frame all round the part, or a part that was cut loose from a higher frame.
+
+**When** the blank is turned over in the next setup.
+
+**Then** with a frame all round, the blank counts as thick as the frame and there is no message; with the narrow rest and the loose part the setup says why it is not certain, both thicknesses and to measure, and counts on the thin one with the zero on top and on the thick one with the zero at the underside.
--- /dev/null
+++ b/TC-17.md
@@ -0,0 +1,13 @@
+---
+id: TC-17
+title: A cut that has no path
+verifies: [C6, C9]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** two pockets that clear a face together, one of them without a bit, with a bit that is too short or switched off, and a setup after one that was not certain.
+
+**When** the next setup is worked out.
+
+**Then** the cut without a path is not counted on, the setup says that the thickness is not certain and which cut has no bit or no path, and what was not certain once stays so in later setups.
--- /dev/null
+++ b/TC-18.md
@@ -0,0 +1,13 @@
+---
+id: TC-18
+title: The zero where cuts meet or end
+verifies: [C8]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a pocket from one side and an outline from the other that meet, and a zero at the very edge of a cut.
+
+**When** the zero lies there in the next setup.
+
+**Then** the setup says that the blank is cut away there, or may be, and asks for another place or the underside.
--- /dev/null
+++ b/TC-19.md
@@ -0,0 +1,13 @@
+---
+id: TC-19
+title: Many cuts take no long time
+verifies: [C6, C7]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a blank of 1200 mm by 600 mm with two large cuts, and a job whose face eight pockets clear together.
+
+**When** what is left is worked out.
+
+**Then** it takes less than 5 s, and the message names three of the eight cuts and how many more there are.
--- a/TC-8.md
+++ b/TC-8.md
@@ -3,3 +3,3 @@
 title: Random setups swept through the blank
-verifies: [C6, C7, C8, V2]
+verifies: [C6, C7, C8, C9, V2]
 ---
@@ -8,3 +8,3 @@
 
-**Given** random parts in random blanks with two or three setups, random flips, zeros, facings that are on or off, pockets, holes and outlines.
+**Given** random parts in random blanks with two or three setups, random flips, zeros, facings that are on or off, pockets, holes and outlines; and random parts with steps on both sides in up to four setups, whose blank comes off in pieces by pockets that overlap, leave a rest, are off or have no bit.
 
@@ -12,2 +12,2 @@
 
-**Then** the blank is as thick as each setup says, no cut goes into the part, no quick move meets material, nothing cuts deeper under the blank than 0.5 mm or the typed distance, and where the zero was cut away the setup says so.
+**Then** the blank is as thick as each setup says, or the setup says that it is not certain and the thickness lies between the two that it names, no cut goes into the part, no quick move meets material, nothing cuts deeper under the blank than 0.5 mm or the typed distance, and where the zero was cut away the setup says so.
--- a/prose.md
+++ b/prose.md
@@ -6,8 +6,10 @@
 - A depth that does not reach the part, goes deeper than the hole, or differs from what a screw head or the width of a line asks for must be refused with the reason.
-- A setup must start from the blank as the setups before it leave it. When facing in setup A takes 3 mm off a blank of 18 mm, setup B counts on 15 mm.
+- A setup must start from the blank as the setups before it leave it. When facing in setup A takes 3 mm off a blank of 18 mm, setup B counts on 15 mm. It must count the same when two pockets clear that face together, in one setup or in two.
 - The program cannot know what was really cut. It must say what it assumes: what has to be cut first and how thick the blank is then.
+- Where cuts have different depths, the highest wood that is left must count, because the blank lies on it when it is turned over.
+- When only a narrow rest stands higher, when the part was cut loose from a higher frame, or when a cut has no bit or no path yet, the program cannot tell how thick the blank is where it lies. It must say so, name both thicknesses and ask to measure. It must then count on the safe one: the thin one with the zero on top, the thick one with the zero at the underside.
 - It must say when the zero of a setup lay on wood that is gone by then, and when a facing takes the tabs off that hold a part.
 
-**Rationale.** The top of the blank can be measured before anything is cut, with a caliper or the touch plate, and most setups have their zero there. The top of the part lies inside the wood until the blank is faced. A facing is as deep as what it takes off, which would be 0 or less from the top of the part. In a setup from below, the side that lies up is the top. A setup before may have made the blank thinner. Without knowing that, a cut from the other side with its zero on top went deeper than planned by what was faced off, into the table. Only what clears the whole face counts, because only then does the blank lie differently or end elsewhere. A pocket beside standing wood does not change where the blank ends. How deep a bit reaches counts from the blank as well. The part stays the reference for what is kept, because a pocket belongs to the part and not to the board that was bought.
+**Rationale.** The top of the blank can be measured before anything is cut, with a caliper or the touch plate, and most setups have their zero there. The top of the part lies inside the wood until the blank is faced. A facing is as deep as what it takes off, which would be 0 or less from the top of the part. In a setup from below, the side that lies up is the top. A setup before may have made the blank thinner. Without knowing that, a cut from the other side with its zero on top went deeper than planned by what was faced off, into the table. A side of the blank ends elsewhere only when nothing of it stands up to the old height any more, no matter how many cuts it took. A pocket beside standing wood does not change where the blank ends. A rest at one edge does, or does not, for it may break off or let the blank lie at a slant, so a guess there could send a bit into the table. How deep a bit reaches counts from the blank as well. The part stays the reference for what is kept, because a pocket belongs to the part and not to the board that was bought.
 
-**Verification.** GoogleTest with random parts, blanks, setups, kinds of cut and units, which types each shown number back. A second test sweeps the bit through a model of the blank over all setups, with random parts, blanks, zeros, flips and orders; Qt Test for the panel.
+**Verification.** GoogleTest with random parts, blanks, setups, kinds of cut and units, which types each shown number back. A second test sweeps the bit through a model of the blank over all setups, with random parts, blanks, zeros, flips, orders and cuts that overlap or clear a face only together; Qt Test for the panel.
```
