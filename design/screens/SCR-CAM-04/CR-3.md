---
id: SCR-CAM-04.CR-3
target: SCR-CAM-04
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the files for the machine with a dry run first, every reason with a button, what was not checked, and a setup sheet that prints; the setup of a machine stays with #97"
pins: [definition@0.12.4]
from: 1b3a7c6ca467
to: 748b394fb675
---

## Clauses

@ E1 edit
~ Title | job{+ and files+} | Project, job, [-setup,-]{+machine,+} [-machine-]{+date+} and [-date,-]{+size of the blank,+} and a line for the member; [-file-]{+the+} [-names,-]{+files+} [-and-]{+in the order they run with their run times;+} "DRY RUN" in large letters when the files are dry-run files, [-come-]{+with "These files run in air above the blank,+} with the [-files-]{+spindle+} [-for-]{+off.+} [-the-]{+They+} [-machine-]{+cut+} [-(#96)-]{+nothing."+}
@ E2 edit
~ Zero picture | job | [-The-]{+For each setup the+} blank from above as it lies in the setup, with the zero marked, its edges named and the pins where they stand; [-the-]{+below+} [-clear-]{+it "Free+} space needed from [-zero-]{+the+} [-in-]{+zero"+} [-X,-]{+to+} [-Y-]{+the right, left, back+} and [-Z-]{+front,+} [-comes-]{+up+} [-with-]{+and+} [-#96-]{+down+}
@ E3 edit
~ Steps | [-job-]{+job, machine and files+} | Numbered, for each [-setup on a page of its own:-]{+setup:+} turn the blank and put it on the pins, fix it to the board, [-touch-]{+fit each bit from its drawer with the spindle+} off, {+touch off or let the machine measure, +}and [-each-]{+which+} [-cut-]{+file+} [-with-]{+runs which cuts; they follow the way the machine takes+} its [-bit; running a file comes with #96-]{+files+}
@ E5 edit
~ Bits | job tools | Number, [-shop-]{+name,+} [-name and drawer;-]{+drawer,+} spindle speed and how [-much-]{+far+} [-must-]{+it+} [-stick-]{+sticks+} out[- of the collet come with #96-]
@ E6 edit
~ Safety check | fixed text and profile | Eye and ear protection, clamps {+and screws +}clear of the path, emergency stop within [-reach,-]{+reach+} [-someone-]{+with+} [-else-]{+somebody at it for the whole run, another person+} present for a first run, [-and-]{+when the+} spindle {+is +}switched[- off-] by [-hand-]{+hand,+} [-where-]{+and that HackCAD cannot see the blank on+} the machine [-needs-]{+or+} [-it;-]{+the+} [-not built before #96, as nothing can be run yet-]{+clamps+}
@ E7 edit
~ Print | - | Letter or A4, with the pages shown and their [-number;-]{+number,+} Print [-comes-]{+and+} [-with-]{+Close;+} [-#96,-]{+it+} [-until-]{+says+} [-then-]{+whether+} the [-window-]{+sheet+} [-only-]{+belongs+} [-has-]{+to+} [-Close-]{+the files that were saved last+}
@ S1 edit
~ state too long: [-a-]{+the+} [-setup-]{+job+} does not fit one page → [-what does not fit-]{+it+} goes on on the next {+page, and every +}page{+ has its number+}
@ S2 edit
~ state blocked: the job cannot be [-posted, which is every job before #96-]{+posted+} →[- the sheet is shown with-] "NOT READY TO RUN" at the top of [-each-]{+the+} [-page,-]{+sheet, with what is in the way,+} and [-not-]{+Print+} [-printed-]{+is absent+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -6,69 +6,82 @@
 HStack(alignment: .top, spacing: 20) {
-  VStack(alignment: .leading, spacing: 20) {
+  VStack(alignment: .leading, spacing: 12) {
     HStack(alignment: .top, spacing: 8) {
-      VStack(alignment: .leading, spacing: 4) {
-        Text("Setup sheet · router-table-top · Job 1 · B").font(.title2).bold()
-        Text("Shapeoko 3 XL · 14 Dec 2026 · Member: ____________________")
-        Text("NOT READY TO RUN").font(.largeTitle).bold()
-        Text("There are no files for the machine yet. This sheet shows how the blank lies, how it is turned and where the pins are.")
+      VStack(alignment: .leading, spacing: 3) {
+        Text("Setup sheet · router-table-top · Job 1").font(.title2).bold()
+        Text("Shapeoko 3 XL · 14 Dec 2026 · Blank 21 × 15 in · Member: ____________________")
+        Text("DRY RUN").font(.largeTitle).bold()
+        Text("These files run in air above the blank, with the spindle off. They cut nothing.")
+        Text("Files, in this order").bold()
+        Text("1. router-table-top_A-DRYRUN.nc · 31 min")
+        Text("2. router-table-top_B-DRYRUN.nc · 18 min")
       }
-      .frame(maxWidth: .infinity).id("E1")
+      .frame(maxWidth: .infinity, alignment: .leading).id("E1")
       Callout(1)
     }
-    Divider()
+    Text("Setup A").bold()
     HStack(alignment: .top, spacing: 18) {
-      VStack(alignment: .leading, spacing: 6) {
-        HStack(spacing: 6) { Text("Zero").bold(); Callout(2) }
+      HStack(alignment: .top, spacing: 6) {
         VStack(alignment: .leading, spacing: 4) {
-          Image("SCR-CAM-04/zero.svg").resizable().frame(width: 330, height: 240)
-          Text("Clear space needed from zero: X 21 in, Y 15 in, Z 2 in")
+          Image("SCR-CAM-04/zero.svg").resizable().frame(width: 250, height: 182)
+          Text("Free space needed from the zero: 21 in to the right (+X), 0 in to the left (-X), 15 in to the back (+Y), 0 in to the front (-Y), 1.774 in up (+Z), 3/4 in down (-Z).").frame(width: 250, alignment: .leading)
         }
         .id("E2").ref("F-CAM-5.AC6")
+        Callout(2)
+      }
+      HStack(alignment: .top, spacing: 6) {
+        VStack(alignment: .leading, spacing: 6) {
+          Text("1. Fix the blank to the board. Keep clamps and screws away from what is cut and from the pin holes.")
+          Text("2. With the spindle off, fit T3, 1/8 in flat, from drawer B1; touch off X and Y at the zero in the picture, then touch off Z on the top of the blank. Run router-table-top_A-DRYRUN.nc. It runs: Pocket slots.")
+          Text("3. When the file stops for the bit: with the spindle off, fit T1, 1/4 in flat upcut, from drawer B3; touch off Z on the top of the blank again, and leave X and Y. Then go on. It runs: Bit opening, Pin holes.")
+        }
+        .frame(width: 420, alignment: .leading).id("E3")
+        Callout(3)
+      }
+    }
+    Text("Setup B").bold()
+    HStack(alignment: .top, spacing: 18) {
+      HStack(alignment: .top, spacing: 6) {
+        VStack(alignment: .leading, spacing: 4) {
+          Image("SCR-CAM-04/flip.svg").resizable().frame(width: 380, height: 129)
+          Text("Turn the blank over so that the front edge goes to the back.").bold()
+          Text("Pin holes line up")
+        }
+        .id("E4").ref("F-CAM-1.AC5")
+        Callout(4)
       }
       VStack(alignment: .leading, spacing: 6) {
-        HStack(spacing: 6) { Text("Steps").bold(); Callout(3) }
-        VStack(alignment: .leading, spacing: 9) {
-          Text("1. Take the blank off the board and put the pins into their holes in the board.")
-          Text("2. Turn the blank over so that the front edge goes to the back. Put it on the two pins.")
-          Text("3. Fix the blank to the board. Keep clamps and screws away from what is cut.")
-          Text("4. Touch off the bit at the zero that the picture shows.")
-          Text("5. Pocket · recess with T1, 1/4 in flat upcut")
-          Text("6. Outline with T1, 1/4 in flat upcut")
+        Text("1. Take the blank off the board and put the pins into their holes in the board.")
+        Text("2. Turn the blank over so that the front edge goes to the back. Put it on the two pins.")
+        Text("3. Fix the blank to the board. Keep clamps and screws away from what is cut.")
+        Text("4. With the spindle off, fit T1, 1/4 in flat upcut, from drawer B3; touch off X and Y at the zero in the picture, then touch off Z on the top of the blank. Run router-table-top_B-DRYRUN.nc. It runs: Pocket recess, Outline.")
+      }
+      .frame(maxWidth: .infinity, alignment: .leading)
+    }
+    HStack(alignment: .top, spacing: 18) {
+      HStack(alignment: .top, spacing: 6) {
+        VStack(alignment: .leading, spacing: 4) {
+          HStack { Text("Bit").frame(width: 34, alignment: .leading); Text("Name").frame(width: 118, alignment: .leading); Text("Drawer").frame(width: 52, alignment: .leading); Text("Speed").frame(width: 78, alignment: .leading); Text("Sticks out").frame(width: 66, alignment: .leading) }.bold()
+          ForEach([("T1", "1/4 in flat upcut", "B3", "18,000 rpm", "1 in"), ("T3", "1/8 in flat", "B1", "18,000 rpm", "7/8 in")]) { n, s, d, r, o in
+            HStack { Text(n).frame(width: 34, alignment: .leading); Text(s).frame(width: 118, alignment: .leading); Text(d).frame(width: 52, alignment: .leading); Text(r).frame(width: 78, alignment: .leading); Text(o).frame(width: 66, alignment: .leading) }
+          }
         }
-        .id("E3")
+        .id("E5")
+        Callout(5)
+      }
+      HStack(alignment: .top, spacing: 6) {
+        VStack(alignment: .leading, spacing: 4) {
+          Text("Safety check").bold()
+          Text("☐ Eye and ear protection on")
+          Text("☐ Clamps and screws clear of the path")
+          Text("☐ Emergency stop within reach, and somebody at it for the whole run")
+          Text("☐ Another person present for a first run")
+          Text("☐ Spindle switched off, and left off for the whole dry run")
+          Text("☐ HackCAD cannot see where the blank lies on the machine, or the clamps: look before you start")
+        }
+        .padding(8).frame(maxWidth: .infinity, alignment: .leading).border(.black, width: 2).id("E6")
+        Callout(6)
       }
     }
-    VStack(alignment: .leading, spacing: 6) {
-      HStack(spacing: 6) { Text("How to turn the blank").bold(); Callout(4) }
-      VStack(alignment: .leading, spacing: 4) {
-        Image("SCR-CAM-04/flip.svg").resizable().frame(width: 472, height: 160)
-        Text("Turn the blank over so that the front edge goes to the back.").bold()
-        Text("Pin holes line up")
-      }
-      .id("E4").ref("F-CAM-1.AC5")
-    }
-    VStack(alignment: .leading, spacing: 6) {
-      HStack(spacing: 6) { Text("Bits").bold(); Callout(5) }
-      VStack(alignment: .leading, spacing: 4) {
-        HStack { Text("Number").frame(width: 70, alignment: .leading); Text("Shop name").frame(width: 190, alignment: .leading); Text("Drawer").frame(width: 80, alignment: .leading); Text("Spindle speed").frame(width: 130, alignment: .leading); Text("Out of the collet").frame(width: 130, alignment: .leading) }.bold()
-        Divider()
-        ForEach([("T1", "1/4 in flat upcut", "B3", "18,000 rpm", "1 in"), ("T2", "60° V-bit", "A1", "18,000 rpm", "3/4 in"), ("T3", "1/8 in flat", "B1", "18,000 rpm", "7/8 in"), ("T5", "90° V-bit", "A2", "16,000 rpm", "3/4 in")]) { n, s, d, r, o in
-          HStack { Text(n).frame(width: 70, alignment: .leading); Text(s).frame(width: 190, alignment: .leading); Text(d).frame(width: 80, alignment: .leading); Text(r).frame(width: 130, alignment: .leading); Text(o).frame(width: 130, alignment: .leading) }
-        }
-      }
-      .id("E5")
-    }
-    HStack(alignment: .top, spacing: 8) {
-      VStack(alignment: .leading, spacing: 5) {
-        Text("Safety check").bold()
-        HStack(alignment: .top, spacing: 24) {
-          VStack(alignment: .leading, spacing: 5) { Text("☐ Eye and ear protection on"); Text("☐ Clamps clear of the path"); Text("☐ Emergency stop within reach") }
-          VStack(alignment: .leading, spacing: 5) { Text("☐ Someone else present for a first run"); Text("☐ Spindle switched off by hand") }
-        }
-      }
-      .padding(10).frame(maxWidth: .infinity, alignment: .leading).border(.black, width: 2).id("E6")
-      Callout(6)
-    }
   }
-  .padding(34).frame(width: 816, height: 1056, alignment: .top).foregroundStyle(.black).background(.white).border(.separator)
+  .padding(30).frame(width: 816, height: 1056, alignment: .top).foregroundStyle(.black).background(.white).border(.separator)
   VStack(alignment: .leading, spacing: 10) {
@@ -76,4 +89,5 @@
     VStack(alignment: .leading, spacing: 10) {
-      FormLayout { FormRow("Paper:") { ComboBox(items: ["Letter", "A4"], currentText: "Letter") } }
-      Text("2 pages").foregroundStyle(.secondary)
+      FormLayout { FormRow("Paper") { ComboBox(items: ["Letter", "A4"], currentText: "Letter") } }
+      Text("1 page")
+      Text("The sheet belongs to the files that you saved last.")
       HStack(spacing: 8) { PushButton("Print"); PushButton("Close", default: true) }
@@ -81,4 +95,8 @@
     .id("E7")
+    Divider()
+    StateCaption(text: "When the job cannot be posted, there is no Print and the sheet begins with:")
+    Text("NOT READY TO RUN").font(.title2).bold()
+    Text("This job has not been simulated to its end. Simulate it first.")
   }
-  .frame(width: 190)
+  .frame(width: 220)
 }
--- a/prose.md
+++ b/prose.md
@@ -1,3 +1,3 @@
-Carries the whole procedure to the machine, one page for each setup.
+Carries the whole procedure to the machine, on one page when the job fits: two setups and eight bits do.
 
-**As built (#94).** The sheet shows how the blank lies in each setup, where the zero and the pins are and how the blank is turned. It cannot be printed yet, because a page beside the machine must not look ready while there are no files to run. A setup has a page of its own, so that the member turns the page when the blank is turned. Speeds, file names, clear space and the safety check follow with the files for the machine (#96); the mockup already has room for them.
+**As built (#96).** The sheet is made from the same answer as the files, so the two cannot disagree. After files were saved it names those files, also when the names were changed because older ones were there. Before that it says that the files are not saved yet. A dry run and a real run have different sheets.
```
