**Requirement.** Plan set puts everything for the shop in one PDF, on Letter or Tabloid:

1. **Overall:** front, side and top, with the outer sizes.
2. **Exploded:** parts numbered in build order.
3. **One sheet per part** that is cut, with its dimensions and how many to make, as in the cut list. Equal parts share a sheet.
4. **Joinery details:** each kind of joint, enlarged.
5. **Cut list.**
6. **Sheet layout,** when plywood or another sheet is used.

Dimensions are fractions to 1/32 in. Parts with curves can have a full-size template, spread over pages; it is ticked at first. The member can leave sheets out or change their order, and the choice is remembered. The sheets are drawn from the model each time. If Test fit still has open reports, the window says so, but the plans can be exported. A part with a failed step has no page and is not in the cut list; the window and the printed cut list name it. The same goes for a drawn part that is not placed in Assembly while others are.

What is a curved edge: an arc or curve in the outline of the part, seen on its broad side, or on a narrow side when it is longer than twice the thickness. Holes, pockets and small rounded corners are none. Bought and reference bodies have no page, no template and no line in the cut list; they can be seen in the overall and the exploded sheet. Sizes that find no room beside a part are counted in a line on its sheet.

**Rationale.** The contents combine SRC-15#p6 (overview, a page per part, cut list, templates) with the coffee table's set of four sheets (SRC-26#p18): overall, exploded, leg and joinery. The four are the full set with the rest left out.

**Verification.** GoogleTest on the pages and their texts; Qt Test for the window and for the PDF, which is read back and measured. No page was printed on paper.
