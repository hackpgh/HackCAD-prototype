**Problem.** A scratch-built machine has hundreds of parts, many repeated (SRC-15#p13). Copies that drift apart, or a view that slows down, make large projects impractical.

**Change.** Each placed part is a light reference to one source, so an edit shows everywhere. Groups of parts fold into sub-assemblies that behave as one part.

**What it covers.**

- Parts, library components, boards and linked files are placed in an assembly as instances of one source (AS-1, Must).
- Instances can be grouped into named sub-assemblies that move as one and can be used more than once (MX-5, Must).
- Assemblies of 500 or more parts stay interactive (MX-5, Must).
- Folded sub-assemblies are drawn in simplified form while the member works elsewhere (SRC-22#p16, step 14, Must).

**Done when.**

- Changing a part changes every place it is used, and each place keeps its position (UC-1).
- The gantry is built as one sub-assembly with two side plates from the same part, one turned 180°, and moves as a unit (SRC-22#p16, step 14) (UC-2).
- An assembly of 500 parts can be turned, selected and dragged without noticeable delay (UC-2).
- An assembly cannot be placed inside itself, directly or through another; the attempt is refused with the reason (UC-2).
