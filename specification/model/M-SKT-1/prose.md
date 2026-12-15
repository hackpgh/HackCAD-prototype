Flat geometry on a plane or face, held by constraints and dimensions. It is a feature type of its own (SRC-15#p47). A constraint carries its type, what it refers to, an optional value and whether it drives or only measures; its plain-words label is generated and not stored.

A sketch can be used again elsewhere in three ways: as a Copy, which is independent; Linked, which follows its source and cannot be edited there; or as a Reference overlay, which can be snapped to but is never exported. An interface sketch belongs to a joint and shapes both parts (SRC-15#p46, SRC-15#p48).

The attachment says what the sketch lies on, never where that is. While its face is lost, the sketch also keeps the plane it lay on last, so that it can be shown and found again. A projected sketch keeps the curved face it is meant for; the features that wrap or project the drawing use it.

The highest numbers ever given to an entity and to a constraint are saved when they are higher than any that is left, so that a number that was freed by a deletion is never given out again, also after the file is opened.
