**Requirement.** Drawing sheets export as PDF with true vector lines. Each page has exactly the size of the sheet: A4, A3, Letter or Tabloid, upright or sideways. Sizes are true to the sheet's scale within 0.1 mm over 100 mm (tolerance assumed). All sheets go into one file in order. Fonts are embedded, so the text is searchable and looks the same everywhere. Dimensions always use the plain Standard style, even for a member who works in the Guided style. The file asks the viewer to print at actual size. Visible edges are solid and hidden ones dashed, with line widths that do not change with the scale.

**Rationale.** Members measure printed plans with a ruler (SRC-15#p52).

**Verification.** CI parses the PDF and measures it; a person measures a print.

The PDF options show the pages before anything is written, so that a member sees the scale and what is left out.
