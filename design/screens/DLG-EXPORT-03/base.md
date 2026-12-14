---
id: DLG-EXPORT-03
title: PDF options
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
serves: [F-XCH-4]
satisfies: [F-XCH-4.AC1, F-XCH-4.AC2, F-XCH-4.AC5]
over: SCR-SHELL-02
source: [SRC-16#p17, SRC-16#p18, SRC-15#p52, SRC-20#p17]
hash: 56c93ea4ffc7
pins: [definition@0.2.0]
---

E1: "Sheets" choice "This sheet" / "All sheets" | the drawing | all at first; one PDF with a page per sheet
E2: Page preview with the scale, such as "1:4 on Letter" | the sheets | arrows move through pages
E3: Line "Print at Actual size to keep the scale" | — | always shown
E4: "Export PDF" button | — | —
S1: state no sheets: → "There's no drawing yet" with "New drawing"
S2: state dimension to review: a dimension lost its edge → amber "1 dimension needs a look" with "Show me"; exporting is still possible
S3: state cannot write: the PDF is open in another program → "Close ‹file› in the other program, or save under another name"
I1: entry: PDF in DLG-EXPORT-01, or "Export PDF" in the Drawing workspace
A1: page number and scale are announced when the page changes
<!-- file: prose.md -->
The PDF is a faithful copy of the sheets at true scale. The only thing that can spoil it is the print dialog's "fit to page", so the advice is always visible.
