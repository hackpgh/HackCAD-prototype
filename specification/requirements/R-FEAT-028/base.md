---
id: R-FEAT-028
title: Raise or engrave text and artwork
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 28
requires: [R-FEAT-027, R-FEAT-006]
source: [F-FEAT-11.AC1, F-FEAT-11.AC2, F-FEAT-11.C2]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, A-NAME-1, A-FILE-1]
design: [SCR-MODEL-14.E2, SCR-MODEL-14.E4, SCR-MODEL-14.S3, SCR-MODEL-14.I2, SCR-MODEL-14.A1]
hash: 70e8358e8d2b
pins: [specification@0.21.3]
---

C1: A-EVAL-1 MUST raise or sink closed outlines from text, a drawing or a sketch by a height or depth measured at right angles to the face.
C2: A-EVAL-1 MUST wrap outlines onto cylinders and cones without changing their lengths, and project them onto other curved faces.
C3: A-EVAL-1 MUST keep the inner parts of letters such as O and A open, and unite letters that overlap.
C4: A-FILE-1 MUST store text, font name, height and the outlines, and A-EVAL-1 MUST use the stored outlines when the font is missing.
C5: A-NAME-1 MUST give the raised or sunk faces of each text step a common role, so that they can have their own colour.
C6: A-UI-1 MUST warn when a stroke is thinner than the printer's nozzle or the chosen bit, and name the thinnest one.
C7: A-EVAL-1 MUST return an error when a depth goes through the body, unless Through is chosen.
V1: The toaster's lettering and the panel labels are measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: TOAST and panel labels
verifies: [C1, C3, C5]
---

GoogleTest.

**Given** the toaster's flat front, the text TOAST in a bundled font, 12 mm high; and a 3 mm acrylic panel with the label X−.

**When** the first is raised by 0.6 mm, the second engraved by 0.01 in.

**Then** the bounding box grows by 0.6 mm; O and A have holes; all raised faces have one common role; the label's floor lies 0.254 mm below the face.
<!-- file: TC-2.md -->
---
id: TC-2
title: Round a cylinder
verifies: [C2]
---

GoogleTest.

**Given** a Ø50 cylinder and a 40 mm wide rectangle as artwork.

**When** it is raised by 1 mm.

**Then** it covers 91.67° (± 0.05°) of the circumference and its outer face has a radius of 26 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Missing font and editing
verifies: [C4]
---

GoogleTest and Qt Test.

**Given** a project with text in a font that the second computer does not have.

**When** it is opened there; then the text is edited to TOASTER.

**Then** the solid is unchanged on opening; on editing, the member is told that the font is missing and which one is used instead.
<!-- file: TC-4.md -->
---
id: TC-4
title: Thin strokes and deep text
verifies: [C6, C7]
---

Qt Test.

**Given** text with strokes of 0.3 mm, a 0.4 mm nozzle, and a 2 mm plate.

**When** it is engraved 0.5 mm and then 2 mm deep.

**Then** a warning names 0.3 mm; the second is refused with "This goes through the part".
<!-- file: prose.md -->
**Requirement.** Text, drawings and sketches can be raised from a face or sunk into it, by an amount measured at right angles to the surface. On cylinders and cones the artwork is wrapped without stretching; on other curved faces it is projected. Letters keep their holes, and overlapping letters become one shape. The text stays editable by double-click. The outlines are stored with it, so a project looks the same on a computer without that font, and the member is told that the font is missing. All faces of one text can be coloured together. Strokes thinner than the nozzle or bit get a warning, for example "Lines thinner than 0.4 mm may not print". A depth that would go through the part is refused unless it is meant to.

**Rationale.** Labels and lettering finish a part (SRC-23#p12, SRC-24#p22). Fonts differ between the three systems, so the outlines must travel with the file.

**Verification.** Heights, depths and a missing font.
