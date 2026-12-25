---
id: DLG-EXPORT-03.CR-2
target: DLG-EXPORT-03
kind: correction
version: pending
date: 2026-12-25
issue: "#70"
summary: "as built (#70): the PDF options, the ways to them, and Qt's PDF writer"
pins: [definition@0.11.2]
from: 3402ebb6e6a3
to: 2484cc3f5b33
---

## Clauses

@ E1 edit
~ "Sheets" choice "This sheet" / "All sheets" | the drawing | all at first; one PDF with a page per [-sheet-]{+sheet; "This sheet" is the one open in Drawing, named in its tooltip+}
@ E2 edit
~ Page preview with the scale, such as "1:4 on Letter" | the sheets | arrows move through [-pages-]{+pages, from the first; the page is drawn as the file will have it+}
@ E4 replace
- "Export PDF" button | — | —
+ "Export PDF" button | — | the default button; asks where to save, writes the file and closes the dialog; disabled, with the reason as its tooltip, until every page is drawn
@ S1 edit
~ state no sheets: → "There's no drawing yet" with "New [-drawing"-]{+drawing", which opens DLG-DRAW-01; E1 and E2 are not there+}
@ S2 edit
~ state dimension to review: a dimension lost its edge → amber "1 dimension needs a [-look"-]{+look", or "3 dimensions need a look",+} with "Show [-me";-]{+me", which closes the dialog and selects the first of them on its sheet;+} exporting is still [-possible-]{+possible, without them; one whose edge only looks alike counts too+}
@ S3 edit
~ state cannot write: the PDF is open in another program → "Close ‹file› in the other program, or save under another [-name"-]{+name"; when the folder takes no files, "Nothing can be saved in ‹folder›. Choose another folder"; the dialog stays open+}
@ I1 edit
~ entry: PDF in DLG-EXPORT-01,[- or-] "Export PDF" in the Drawing [-workspace-]{+workspace, Ctrl/Cmd+E or File ▸ Export while Drawing is open, or "Export PDF" in command search+}

## Files

(none)
