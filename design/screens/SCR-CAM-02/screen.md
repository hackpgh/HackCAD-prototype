---
id: SCR-CAM-02
title: Operation panel
status: active
version: pending
rev: 9
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-2, F-CAM-3 (E3 E4 E5 E6 E9 S2 S4), F-CAM-7 (E8)]
satisfies: [F-CAM-2.AC3, F-CAM-2.AC4, F-CAM-2.AC6, F-CAM-3.AC1, F-CAM-3.AC2, F-CAM-3.AC3, F-CAM-3.AC4, F-CAM-7.AC4]
hash: 3dd8ae9d6be1
pins: [definition@0.12.4]
refs: [SCR-CAM-06]
---

E1: Name and kind of cut | operation | The first field chooses the kind and the second gives it a name, which is such as "Pocket" until one is typed; one line below explains the kind in plain words, such as clearing a closed shape down to a flat floor
E2: What the cut asks and its depth | operation | The depth, and for each kind what its bit has to do: narrowest place, inside corner, hole, screw head, angle or line width. Use selection takes the faces that are selected in the view, a line says how many shapes the cut has, and the sizes come from the model; a typed value replaces the model's for this operation, and Reset to model gives it back. The depth, shown and typed, counts from the top of the blank as it lies on the machine; a line below it says so and, where the part begins lower, by how much and how deep the cut is in the part, such as "Counted from the top of the blank as it lies on the machine. The part begins 1/4 in lower, so this is 3/8 in into the part."; it also says when the bit goes on below the blank, that a V-carve goes less deep where the shape is narrow, and what has to be cut first when a setup before makes the blank thinner, or that its thickness is not certain and has to be measured. The depth of a countersink and of engraved lines follows from their width and the angle of the bit and is only to be read. A contour also has its side (Outside, Inside, On the line), a pocket and a facing their stepover, a facing also its number of passes, and a drilled, bored or tapped hole how far the bit goes on below the blank where the hole goes through. A drill of another size than the hole is named with the difference, such as "The hole is 0.236 in wide and this drill 1/4 in: 0.014 in too wide.", and makes no path until "Use this drill all the same" is ticked; another bit takes the tick away
E3: Recommended bit | tool library | Picture, shop name such as "1/4 in flat upcut", and below it drawer and kind, such as "B3 · 1/4 in flat upcut", with "Use this tool" and "Choose another"
E4: Why line | recommendation | One sentence that names the limit that decided, such as "It is the largest bit that fits the narrowest place, 3/4 in wide, and it reaches the depth of 3/8 in; upcut flutes lift the chips out."
E5: How fast | presets, bit, material and machine | "Gentle", "Normal" and "Fast", and below them always shown and editable: spindle speed, feed, plunge feed and depth per pass (for a tap the feed follows from its pitch and the spindle speed), with the number of passes and the chip load; "Normal" takes the chip load of the bit for the material, "Gentle" 0.7 times and "Fast" 1.25 times it; a feed above the published one says so below it, such as "Fast: 25 % above the published feed, which is 100.1 in/min at this spindle speed."; a value held back says "Limited by the machine" and which; a number that nobody published is asked for; below them where the numbers come from, and that nobody has cut with them yet
E6: Missing bit card | recommendation | "No 82° countersink at least 0.385 in wide in the space library.", for each bit that could stand in its effect, such as "A 90° V-bit leaves the screw head about 0.01 in proud.", with "Use 90° V-bit · Safe choice", "Choose from the library", where any bit can be taken, and "Add bit"
E7: Tabs | contour only | On, number, width and height; the app spaces them evenly and out of the corners. Without tabs a line says that the part comes loose. Dragging them along the outline is not built
E8: Cannot reach | geometry and bit | Amber line and marks in the viewport where the bit does not fit, with the narrowest width, and Use a smaller bit, which looks for one that gets in
E9: Material | job | What the bit cuts, for all cuts of the job: as the stock, or one of the materials that the bits have numbers for; without one there is no feed
E10: OK and Cancel | operation | Add cut for a new one, Save for one that exists, and Cancel; an operation can be kept without a bit and then needs one
S1: state ready: a bit is chosen and the path is made → path drawn, and depth from the top of the blank, number of layers and time for this operation shown
S2: state needs a bit: nothing suitable → E6 replaces E3
S3: state problem: no safe path → red reason, such as "The slot is 5 mm wide and this bit is 6.35 mm"
S4: state no published number: the bit has no chip load for the material → no feed is shown and the panel asks for the chip load; without a published depth it asks for a depth and says to start shallow
I1: entry: Plan a cut, or an operation of the setup list opened by double-click, Enter or its menu; a cut of the toolbar, with what is selected in the view
I2: Enter applies; Escape restores the values from before the panel was opened
I3: After a substitution, "Tool numbers skip from T4 to T6" offers Renumber tools in the job list
I4: Another preset takes the typed numbers away; an emptied number is worked out again; one that the machine cannot do is refused with its limit, and the last one stays
I5: Choose another and Add bit open SCR-CAM-06; Add bit with the sizes that the cut needs filled in
A1: Presets are one radio group; its name is read with the resulting feed and unit
A2: The safe choice is marked by a word, not only by colour
