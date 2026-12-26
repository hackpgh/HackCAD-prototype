---
id: R-XCH-009
title: Drawing sheets to PDF
status: active
version: 0.21.1
rev: 2
page: REQ.XCH
slot: reqs
order: 9
source: [F-XCH-4.AC1, F-XCH-4.AC2, F-XCH-4.AC5, F-XCH-4.C6, SRC-15#p52, SRC-15#p59, SRC-16#p18, F-XCH-4.AC8]
constrained_by: [A-XCH-1, A-DRW-1]
design: [DLG-EXPORT-03, UC-EXPORT-04]
hash: ce3848c48580
pins: [specification@0.20.9]
refs: [A-UI-1, A-XCH-1]
---

C1: A-XCH-1 MUST write a PDF from a sheet's vector drawing, with no page content turned into an image other than pictures.
C2: A-XCH-1 MUST make each page exactly the sheet's size (A4, A3, Letter or Tabloid, upright or sideways) and draw at the sheet's scale, within 0.1 mm over 100 mm.
C3: A-XCH-1 MUST write one page per sheet, in order, into one file.
C4: A-XCH-1 MUST embed every font it uses, so that the text can be searched and looks the same without the font installed.
C5: A-XCH-1 MUST draw dimensions in the Standard style, whatever the member's setting is.
C6: A-XCH-1 MUST set the file to print at actual size in viewers that respect this setting.
C7: A-XCH-1 MUST use a solid line for visible edges and a dashed one for hidden edges, with line widths in mm that do not depend on the scale.
C8: A-UI-1 MUST offer in the PDF options "All sheets", which is preselected, and "This sheet", the one open in Drawing, and show each page as the file will have it, with its number and its scale and paper size.
C9: A-UI-1 MUST say in the PDF options how many dimensions are left out because they lost their edge, offer "Show me", which goes to the first of them, and still export.
C10: A-UI-1 MUST show for a project without a sheet "There's no drawing yet" with "New drawing", and keep "Export PDF" off.
C11: A-UI-1 MUST keep the options open and say why when the file cannot be written.
C12: A-UI-1 MUST open the PDF options with "Export PDF" and Ctrl/Cmd+E in Drawing, and with the format PDF of the export sheet.
V1: A 100 mm reference line measures 100 mm in the parsed PDF.
