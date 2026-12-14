---
id: UC-CAM-04
title: Set up an unknown machine
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
persona: [all]
serves: [F-CAM-6]
realizes: [F-CAM-6.UC-1]
satisfies: [F-CAM-6.AC1, F-CAM-6.AC2, F-CAM-6.AC3, F-CAM-6.AC4]
screens: [DLG-CAM-04]
flow: FL-CAM-02
source: [SRC-15#p10, SRC-16#p27]
hash: 6157348c130d
pins: [definition@0.2.0]
---

G1: Make a trusted profile for a machine with unknown specifications (SRC-15's UC-19).
P1: The member can jog the machine and read its position.
T1: The member chooses New machine in Job setup or Settings, or Finish setup on an incomplete profile.
S1: The member starts from the generic template or copies a known machine (DLG-CAM-04).
S2: The member enters travel with the help of the jog guide, then maximum feeds, spindle range and spindle control.
S3: The member chooses how bits are changed, how Z is measured again afterwards, and whether there is a probe.
S4: The member saves the air-cut test, runs it, and ticks what the machine did.
S5: The member clicks Save to space library.
X1: S2 — a travel value is empty or zero → Next stays unavailable and the field says what to measure.
X2: S4 — an axis moved the wrong way → the wizard flips that axis and offers the test again.
X3: S4 — the square measured wrong by 5% or less → the wizard corrects that axis's scale and offers the test again.
X4: S4 — the square measured wrong by more than 5% → the wizard says that the units are probably wrong and goes back to units.
X5: S3 — the bit-change commands are not known → the profile is saved as Not ready and cannot post.
O1: The profile is saved with who confirmed it and when; it is Ready only if every required value is present and the test passed.
<!-- file: prose.md -->
The Genmitsu arrives in this flow at step 2, because its profile ships without travel, and stops at X5 until its bit-change commands are supplied.
