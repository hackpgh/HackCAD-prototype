---
id: F-ELEC-2.CR-3
target: F-ELEC-2
kind: correction
version: pending
date: 2027-01-01
issue: "#129"
summary: "As built (#129): the jumper of the night light is 0.2 in long, the shortest with room for its pads, and its board has 10 holes of 0.9 mm"
from: 5ecfac27ca9d
to: 96e5c2e406ba
---

## Clauses

@ AC7 edit
~ Turning the night light's open 5V connection into a jumper adds two pads [-0.3-]{+0.2+} in apart, makes all 10 connections and passes the design check (UC-3) (SRC-21#p12, step 10).

## Files

(none)
