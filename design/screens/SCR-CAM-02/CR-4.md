---
id: SCR-CAM-02.CR-4
target: SCR-CAM-02
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: acb7f76a372b
to: 8334456a127a
---

## Clauses

@ E5 edit
~ How fast | presets, bit, material and machine | "Gentle", "Normal" and "Fast", and below them always shown and editable: spindle speed, feed, plunge feed and depth per pass, with the number of passes and the chip load;{+ "Normal" takes the chip load of the bit for the material, "Gentle" 0.7 times and "Fast" 1.25 times it;+} a feed above the published one says so below it, such as "Fast: 25 % above the published feed, which is 100.1 in/min at this spindle speed."; a value held back says "Limited by the machine" and which; a number that nobody published is asked for; below them where the numbers come from, and that nobody has cut with them yet

## Files

(none)
