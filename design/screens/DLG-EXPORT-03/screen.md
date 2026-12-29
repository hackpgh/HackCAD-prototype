---
id: DLG-EXPORT-03
title: PDF options
status: active
version: pending
rev: 4
maturity: draft
area: EXPORT
serves: [F-XCH-4]
satisfies: [F-XCH-4.AC1, F-XCH-4.AC2, F-XCH-4.AC5, F-XCH-4.AC8]
over: SCR-SHELL-02
source: [SRC-16#p17, SRC-16#p18, SRC-15#p52, SRC-20#p17]
hash: 340990b0f526
pins: [definition@0.12.3]
refs: [DLG-DRAW-01, DLG-EXPORT-01]
---

E1: "Sheets" choice "This sheet" / "All sheets" | the drawing | all at first; one PDF with a page per sheet; "This sheet" is the one open in Drawing, named in its tooltip
E2: Page preview with the scale, such as "1:4 on Letter" | the sheets | arrows move through pages, from the first; the page is drawn as the file will have it
E3: Line "Print at Actual size to keep the scale" | — | always shown
E4: "Export PDF" button | — | the default button; asks where to save, writes the file, whose text can be searched, and closes the dialog; disabled, with the reason as its tooltip, until every page is drawn
S1: state no sheets: → "There's no drawing yet" with "New drawing", which opens DLG-DRAW-01; E1 and E2 are not there
S2: state dimension to review: a dimension lost its edge, or a geometric tolerance its face or datum → amber "1 dimension needs a look", "3 dimensions need a look", "1 tolerance needs a look" or "3 dimensions and tolerances need a look", with "Show me", which closes the dialog and selects the first of them on its sheet; exporting is still possible, without them; one whose edge only looks alike counts too
S3: state cannot write: the PDF is open in another program → "Close ‹file› in the other program, or save under another name"; when the folder takes no files, "Nothing can be saved in ‹folder›. Choose another folder"; the dialog stays open
I1: entry: PDF in DLG-EXPORT-01, "Export PDF" in the Drawing workspace, Ctrl/Cmd+E or File ▸ Export while Drawing is open, or "Export PDF" in command search
A1: page number and scale are announced when the page changes
