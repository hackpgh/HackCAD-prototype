One placed copy of something: a part, a library item, a board, a linked file or a sub-assembly. It stores where it sits and how it was inserted, never the geometry (SRC-15#p45, SRC-15#p47).

A sub-assembly has an ID and a name of its own, and its members name it as their parent. Placing it again adds one instance, and what is changed in it changes at every place. A part in it is then seen more than once, and each of these is told by its way there, such as `inst-4/inst-2`; a face on it is that way and the name that the face has in the part.

 Flat positioning rules such as "centre on the case window" are kept here too, with the direction they act in: the case drives the part, or the part drives the case (SRC-15#p48).
