**Requirement.** With the Text tool, click in the sketch, type a line of words, pick a font and set a height. The letters become closed outlines that can be engraved, raised or cut like any other region; the middle of an O is a hole. The height is that of a capital letter, and it can be a parameter. A text has one anchor point and can be dimensioned, aligned and turned as one piece.

The words stay editable. Double-click them, change STOP to HOLD, and whatever was made from them changes as well. The outlines are stored in the project, so it looks the same on a computer without that font; picking another font is then the way to change the words. At least one font comes with HackCAD and is the same everywhere. A character that the font lacks is drawn in the built-in font and pointed out.

That the height is measured on a capital letter, and the handling of missing fonts, are assumed. Equation curves are not part of this.

**As built (#80).** A text has a dashed construction line under it, from its anchor along the letters. Dimensions, rules and the angle go to that line, and deleting the text or the line deletes both. With Centre the anchor is the middle of the line of words. The font that comes with HackCAD is Inter Bold. The list of rules is hidden while the panel is open. The words are the name of the text in the sketch, such as Text · STOP. Copies that Mirror, Offset, a placed sketch or the library make have the line without the letters. Letters are set one after the other: pairs are not moved closer together, and scripts that join letters are not set correctly.

**Rationale.** SRC-23 labels a control panel with STOP, START, HOLD and HOME. If words were only outlines, every correction would mean starting again. Stored outlines keep shared projects the same on lab computers.

**Verification.** The outlines of STOP are counted and measured, edited, and reopened on a computer without the font.

- TC-1 (GoogleTest): STOP.
- TC-2 (GoogleTest): Place it like a shape.
- TC-3 (GoogleTest): Correct the words.
- TC-4 (GoogleTest): A computer without the font.
- TC-5 (Qt Test): The panel's limits.
