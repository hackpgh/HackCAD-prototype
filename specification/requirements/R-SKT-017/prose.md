**Requirement.** The right panel lists every rule of the sketch as a sentence, such as "Top edge is horizontal" or "Left edge and right edge are parallel". The edges of a rectangle are called top, bottom, left and right; other items are called by their kind and order, such as "Line 2" or "Circle 1", until the member gives them a name.

Select something and the list shows only its rules. Hovering a row lights up what the rule ties together. The bin removes the rule, as Delete does, and one undo brings it back. The sentences come from templates, so they can be translated.

**Rationale.** SRC-18 calls not knowing which rules exist the members' biggest problem with FreeCAD. A sentence with names in it answers that; an icon with an index number does not.

**Verification.** The sentences of a sketch holding every constraint type are compared with the expected list.

- TC-1 (GoogleTest): A sentence for each rule.
- TC-2 (Qt Test): The list follows the selection.
- TC-3 (Qt Test): Remove and undo.
