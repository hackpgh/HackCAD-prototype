---
id: SCR-ELEC-02.CR-3
target: SCR-ELEC-02
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: 2026a43cdd4d
to: e1c45120f67a
---

## Clauses

@ E1 edit
~ View switcher | Board · Breadboard · Schematic | as in [-SCR-ELEC-01-]{+SCR-ELEC-01. Not built yet (#128)+}
@ E7 edit
~ Route panel | the selected trace, via or keep-out area, or the traces that are drawn next | its net, Assist, Width, Layer on a two-layer board, Lock, Delete, and Via while [-drawing-]{+drawing. Assist is not built yet (#118)+}
@ E10 edit
~ Auto layout | "Whole board", "Selected parts" | runs the layout and opens [-SCR-ELEC-05-]{+SCR-ELEC-05. Not built yet (#131)+}
@ E11 edit
~ Overlap mark | traces of different nets that touch or come too close | red hatching over the overlap, with the fix chip of SCR-ELEC-05 beside [-it-]{+it. Not built yet (#132)+}
@ E12 edit
~ Case outline ghost | the case, or the template's case if there is none yet | violet dashed outline labelled REF around the board; not selectable for [-editing-]{+editing. Not built yet (#122)+}
@ E13 edit
~ Drive chip | parts positioned from or driving the case | "Case → Part" or "Part → Case"; clicking the arrow swaps the [-direction-]{+direction. Not built yet (#122)+}
@ E14 edit
~ Make jumper, Make trace | the selected trace, airwire, overlap or jumper | in the toolbar and the right-click menu; J is the shortcut for Make [-jumper-]{+jumper. Not built yet (#129)+}
@ E15 edit
~ Jumper panel | the selected jumper | length in inches ("0.3 in"), pad and drill size, and "Use 0 Ω [-resistor"-]{+resistor". Not built yet (#129)+}
@ E17 edit
~ Mill this board | — | opens the CAM tab with the job created; if the check finds errors it stays here and lists [-them-]{+them. Not built yet (#125)+}
@ E18 edit
~ Gap marks | gaps the bit cannot cut | amber outline with "0.28 mm gap, the bit needs 0.40 mm", and Choose a finer [-bit-]{+bit. Not built yet (#125)+}
@ E20 edit
~ KiCad suggestion | boards over 50 connections | "This board has 64 connections. KiCad is a better tool for it." with Link a KiCad file and Not [-now-]{+now. Not built yet (#117)+}
@ S4 edit
~ state assist failed: no path for the net → nothing changes, and the hint bar names the nets in the way: "No room for SDA. 5V and GND are in the way." with Make [-jumper-]{+jumper. Not built yet (#118)+}
@ S5 edit
~ state dragging a part: its traces stretch; after a pause they are re-routed and the old place of the part stays as a faint [-ghost-]{+ghost. As built the traces stay where they are; stretching and re-routing are not built yet (#132)+}
@ S6 edit
~ state overlap open: Mill this board is disabled, with "Clear 1 overlap [-first."-]{+first.". Not built yet (#132)+}
@ S7 edit
~ state linked board: the board comes from KiCad → every editing tool is disabled, and the panel of SCR-ELEC-04 is [-shown-]{+shown. Not built yet (#117)+}
@ S9 edit
~ state job out of date: the board changed after its milling job was made → Mill this board reads Update job, with "The milling job is older than the [-board."-]{+board.". Not built yet (#125)+}
@ I5 edit
~ Assist routes the selected net; clicking a bend afterwards lets the member move [-it-]{+it. Not built yet (#118)+}
@ I6 edit
~ drag a trace segment or a bend to move it, a double-click adds a bend; right-click a net ▸ Delete and re-route, Lock, Add a via here or Delete; Tidy routing re-routes every trace that is not [-locked-]{+locked. Tidy routing is not built yet (#118)+}
@ I8 edit
~ J turns the selection into a jumper; right-click a jumper ▸ Make trace turns it [-back-]{+back. Not built yet (#129)+}
@ I9 edit
~ with a part selected, Place from case, then click a screen window or button hole in the [-case-]{+case. Not built yet (#122)+}
@ I10 edit
~ any sketch or face outline can be shown as a reference over the board with Show as [-reference-]{+reference. Not built yet (#122)+}

## Files

(none)
