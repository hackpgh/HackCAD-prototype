Puts parts together. An instance is only a reference to a part, library item, board or sub-assembly, plus a transform, so a 500-part assembly stays light (SRC-15#p45). Joints (fastened, revolute, slider, cylindrical, planar, ball) are solved by a small rigid-body solver that finds where every instance sits and how it can still move.

Flat placement, such as a button that must line up with a case opening, is a different problem and goes to the sketch solver with each part as a rigid body (SRC-15#p46). The result of either is a transform and a state in plain words: Placed, Partly placed or Free.

The component also answers questions about the whole: what overlaps, what order it explodes in, and what to buy, print and cut, grouped by fabrication process. The 16 ms target for a dragged joint is assumed from the sketch budget; the sources ask only that 500 parts stay interactive (SRC-15#p21).
