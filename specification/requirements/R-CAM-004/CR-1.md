---
id: R-CAM-004.CR-1
target: R-CAM-004
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: ddb6e538722b
to: 2c96bacb9c44
---

## Clauses

@ V1 edit
~ On a fresh installation the Shapeoko is [-Ready,-]{+Ready; a profile without travel+} and [-the-]{+bit-change+} [-Genmitsu-]{+commands+} is Not [-ready-]{+ready,+} with[- its travel and its bit-change commands-] both named.
@ C7 delete
- A-PROF-1 MUST ship "Genmitsu (HackPGH)" with one file per setup, bit changes during the job, bitsetter yes and probe yes, and with its travel, feeds, spindle range and bit-change block not set.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -2,3 +2,3 @@
 id: TC-2
-title: The Genmitsu ships not ready
+title: An incomplete machine is not ready
 verifies: [C3, C7, C8]
@@ -8,5 +8,5 @@
 
-**Given** a fresh profile library.
+**Given** a profile "Desk mill (test)" in the mode "one file per setup", with a bitsetter, and with no travel, feeds, spindle range or bit-change block.
 
-**When** "Genmitsu (HackPGH)" is read, then given travel 300 x 180 x 45 mm, feeds and a spindle range.
+**When** it is read, and then given travel 300 x 180 x 45 mm, feeds and a spindle range.
 
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** HackCAD ships two CNC profiles, the Shapeoko 3 XL and the space's Genmitsu. A profile is either Ready or Not ready. Readiness is always worked out from its contents, so nobody can simply tick it. The Shapeoko is Ready. The Genmitsu is Not ready: its travel has not been measured and the bit-change commands of the space's own controller are not known.
+**Requirement.** HackCAD ships one CNC profile, the Shapeoko 3 XL; other machines are added with the setup wizard (R-CAM-029). A profile is either Ready or Not ready. Readiness is always worked out from its contents, so nobody can simply tick it. The Shapeoko is Ready.
 
@@ -7,7 +7,6 @@
 - The profile store must ship "Shapeoko 3 XL" with travel 812 x 406 x 76 mm marked "published", one file per setup with a pause for each bit, Z touched off by hand at the pause, a spindle switched by hand, and no probe.
-- The profile store must ship "Genmitsu (HackPGH)" with one file per setup, bit changes during the job, bitsetter yes and probe yes, and with its travel, feeds, spindle range and bit-change block not set.
 - The profile store must list by name every value that keeps a profile from being Ready.
 
-**Rationale.** A guess here can drive a machine into its end stops. The developer decided that the Genmitsu must not post until its travel is entered, and that it changes bits during a job (SRC-31). The mill stand tutorial shows a library mill with 11.8 x 7.1 in of travel (SRC-23#p16); that figure is an example, has no Z, and is deliberately not filled in. **The Shapeoko's travel** is the smaller of two published listings, because no source document gives a measured value: 32 x 16 x 3 in (812.8 x 406.4 x 76.2 mm) at [SparkFun](https://www.sparkfun.com/shapeoko-xl-z-plus-no-router-69mm.html), against 33 x 16 x 3 in at [Easel](https://easel.com/partners/machines/carbide3d-shapeoko-3) (both checked 2026-12-14 through search results; no official Carbide 3D data sheet was found). **Assumed:** its hand-switched spindle and hand touch-off. All three must be confirmed on the space's machine before the stage S10 gate.
+**Rationale.** A guess here can drive a machine into its end stops. So a machine cannot be posted to until its travel and its bit-change commands are entered. The Genmitsu is left out until the space has written its controller (SRC-32). The mill stand tutorial shows a library mill with 11.8 x 7.1 in of travel (SRC-23#p16); that figure is an example, has no Z, and is deliberately not filled in. **The Shapeoko's travel** is the smaller of two published listings, because no source document gives a measured value: 32 x 16 x 3 in (812.8 x 406.4 x 76.2 mm) at [SparkFun](https://www.sparkfun.com/shapeoko-xl-z-plus-no-router-69mm.html), against 33 x 16 x 3 in at [Easel](https://easel.com/partners/machines/carbide3d-shapeoko-3) (both checked 2026-12-14 through search results; no official Carbide 3D data sheet was found). **Assumed:** its hand-switched spindle and hand touch-off. All three must be confirmed on the space's machine before the stage S10 gate.
 
-**Verification.** GoogleTest reads the shipped profiles and takes required values away one at a time. A manual check compares the Shapeoko's profile with the real machine. On a fresh installation the Shapeoko is Ready, and the Genmitsu is Not ready with its travel and its bit-change commands both named.
+**Verification.** GoogleTest reads the shipped profiles and takes required values away one at a time. A manual check compares the Shapeoko's profile with the real machine. On a fresh installation the Shapeoko is Ready, and a test profile without travel and bit-change commands is Not ready, with both named.
```
