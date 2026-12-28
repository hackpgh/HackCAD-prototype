---
id: R-SKT-042
title: Text in a sketch becomes outlines
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 42
source: [F-SKT-9.C1, F-SKT-9.C2, F-SKT-9.AC1, F-SKT-9.AC2, F-SKT-9.AC3]
constrained_by: [A-DOC-1, A-EVAL-1, A-KERN-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-011, R-SKT-022]
design: [SCR-SKETCH-05]
hash: 65f6079a572c
pins: [specification@0.21.3]
---

C1: A-KERN-1 MUST turn one line of text in a chosen font and height into closed outlines, with inner outlines, such as that of O, as holes.
C2: A-KERN-1 MUST take the height as the height of a capital H in the font.
C3: A-SOLV-1 MUST treat a text as one rigid item with an anchor point and a rotation, which accept constraints and dimensions.
C4: A-DOC-1 MUST keep the words, the font's name, the height and the alignment, so that the text can be edited later, and store the outlines with them.
C5: A-DOC-1 MUST use the stored outlines when the font is not installed, and change them only when the member edits the text.
C6: A-EVAL-1 MUST rebuild the features that use a text's regions when its words change, and use all the regions of the new text.
C7: A-UI-1 MUST disable OK while the words are empty.
C8: A-UI-1 MUST draw a character that the font lacks in the built-in font, and name the character under the field.
C9: A-UI-1 MUST offer at least one built-in font that is the same on every computer, before the installed ones.
C10: A-UI-1 MUST accept a parameter or a formula for the height.
V1: The outlines of STOP are counted and measured, edited, and reopened on a computer without the font.
<!-- file: TC-1.md -->
---
id: TC-1
title: STOP
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** the built-in font and a height of 10.

**When** STOP is turned into outlines.

**Then** there are six closed outlines, of which the inner ones of O and P are holes, and the T is 10 high within 0.01.
<!-- file: TC-2.md -->
---
id: TC-2
title: Place it like a shape
verifies: [C3, C10]
---

Framework: GoogleTest.

**Given** the parameter label_h = 6, and a text START with its anchor at its centre and =label_h as its height.

**When** the anchor is dimensioned 20 from the left edge, the text is turned by 90°, and label_h becomes 8.

**Then** the anchor is at 20, the letters run upwards, and they are 8 high.
<!-- file: TC-3.md -->
---
id: TC-3
title: Correct the words
verifies: [C4, C6]
---

Framework: GoogleTest.

**Given** the text STOP, engraved 0.25 mm deep.

**When** the words become HOLD.

**Then** the engraving shows four letters, and its volume is the area of HOLD's outlines times 0.25 within 0.1%.
<!-- file: TC-4.md -->
---
id: TC-4
title: A computer without the font
verifies: [C4, C5]
---

Framework: GoogleTest.

**Given** a project saved with a text in a test font that is then removed.

**When** the project is opened, rebuilt and saved.

**Then** the outlines are bit-identical, and the words and the font's name are kept.
<!-- file: TC-5.md -->
---
id: TC-5
title: The panel's limits
verifies: [C7, C8, C9]
---

Framework: Qt Test.

**Given** the Text panel, and a test font without the letter ß.

**When** the words are empty; then "Maß" is typed in the test font; then the font list is opened.

**Then** OK is disabled at first; then the panel reads "ß isn't in this font; shown in the built-in font"; the built-in font is the first in the list.
<!-- file: prose.md -->
**Requirement.** With the Text tool, click in the sketch, type a line of words, pick a font and set a height. The letters become closed outlines that can be engraved, raised or cut like any other region; the middle of an O is a hole. The height is that of a capital letter, and it can be a parameter. A text has one anchor point and can be dimensioned, aligned and turned as one piece.

The words stay editable. Double-click them, change STOP to HOLD, and whatever was made from them changes as well. The outlines are stored in the project, so it looks the same on a computer without that font; picking another font is then the way to change the words. At least one font comes with HackCAD and is the same everywhere. A character that the font lacks is drawn in the built-in font and pointed out.

That the height is measured on a capital letter, and the handling of missing fonts, are assumed. Equation curves are not part of this.

**Rationale.** SRC-23 labels a control panel with STOP, START, HOLD and HOME. If words were only outlines, every correction would mean starting again. Stored outlines keep shared projects the same on lab computers.

**Verification.** The outlines of STOP are counted and measured, edited, and reopened on a computer without the font.

- TC-1 (GoogleTest): STOP.
- TC-2 (GoogleTest): Place it like a shape.
- TC-3 (GoogleTest): Correct the words.
- TC-4 (GoogleTest): A computer without the font.
- TC-5 (Qt Test): The panel's limits.
