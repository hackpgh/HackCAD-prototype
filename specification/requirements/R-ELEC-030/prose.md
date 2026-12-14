**Requirement.** The start screen's gallery has a finished Handheld project: a controller board that is pin-mapped and routed, a front and back shell, caps, a display and a battery pocket. A member opens it as a copy and changes it.

Its parameters are the face style (Switch-like or Deck-like), the screen size and the positions of the controls. The outlines of board and case both follow them, so making the face 10 mm wider makes both 10 mm wider. The sample as shipped has no design errors, nothing unrouted and no collisions. After a change that moves controls, some traces may need routing again, and the design check says so.

**Rationale.** Most members will not build a handheld from an empty project; the tutorial's review calls this sample the biggest single win (SRC-19#p27).

**Verification.** A core test rebuilds the sample with changed parameters in CI. A shell test opens it from the gallery.
