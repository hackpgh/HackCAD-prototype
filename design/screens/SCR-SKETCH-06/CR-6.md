---
id: SCR-SKETCH-06.CR-6
target: SCR-SKETCH-06
kind: correction
version: pending
date: 2026-12-31
issue: "#106"
summary: "As built (#106): Linked is built; a loop is named by the step it comes from; chains in the tree and the history say the words on hover; the interface sketch panel has a field Per side and a swap arrow beside Cuts it"
pins: [definition@0.12.4]
from: 51c75c70a421
to: aa56defeea26
---

## Clauses

@ E5 edit
~ Choices with no sketch open | Use here ▸ Copy, Use here ▸ Linked | under the list while a card is selected and no sketch is open; [-Linked-]{+both+} [-is grey with the hover text "Linked copies are not built yet"; Copy asks-]{+ask+} for a face in the hint row, then [-places-]{+place+} the [-copy-]{+sketch+} as E6 [-says-]{+says; Linked keeps following its source (SCR-SKETCH-07)+}
@ E6 edit
~ Placement handles | the list Anchor (Centre of the outline, Centre of circle n, Point n, Origin), a Rotate 90° button, a Mirror button, OK | in the hint row while the copy is placed; the ghost follows the pointer by its anchor and snaps to the face's edges, their ends, its centre and its [-origin-]{+origin; a linked sketch that is placed again keeps its anchor, and the list is hidden+}
@ S3 edit
~ state would loop: [-a-]{+the+} [-link-]{+sketch is built, through any chain, from the step where it+} would [-point back to its own part's later steps-]{+go+} → [-the card-]{+Linked+} is grey for [-Linked,-]{+this card,+} with the hover text "This would make a loop: Sketch 4 is built from [-Plate"-]{+Extrude 1 in Plate"; Copy stays+}
@ S4 edit
~ state linked elsewhere: deleting a sketch that others link to → "3 parts link to this [-sketch",-]{+sketch"+} with{+ the names of the parts and what else is not built without it, and the buttons+} Unlink all and delete, and Cancel

## Files

(none)
