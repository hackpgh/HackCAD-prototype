**Requirement.** A hole carries its thread, fit or countersink. Those decide which operations it gets, and their sizes come from the model.

- The toolpath engine must create these sequences: plain hole, spot and drill; tapped hole, spot, tap drill and tap; countersunk hole, drill and countersink; counterbored hole, drill and counterbore pocket; hole with a fit, drill undersize and helical bore.
- The toolpath engine must group holes of the same type and size into one operation per step.
- The toolpath engine must withdraw the drill to 2 mm above the stock after every peck of at most three diameters when the hole is deeper than three diameters.
- The toolpath engine must aim a fitted bore at the middle of its limits and finish with a spring pass of 0.1 mm.
- The toolpath engine must tap at a feed equal to the pitch x spindle speed, and must refuse to tap on a machine whose profile does not declare tapping support.
- The toolpath engine must refuse a drill whose diameter differs from the hole by more than 0.05 mm unless the member accepts it, and must state the difference in size.
- The toolpath engine must cut a hole with a flat bit along a helix when no drill of its size is owned and the flat bit is smaller than the hole.

**Rationale.** "You choose tools and passes; the sizes come from the model" (SRC-22#p15). Tapping with the wrong feed, or on a spindle that cannot keep time, breaks the tap in the work. **Assumed:** the peck depth, the 2 mm withdrawal, the 0.05 mm tolerance, and tapping support as a profile field that is off in both shipped profiles.

**Verification.** GoogleTest with the side plate's holes and with machines that cannot tap. The side plate's hole group turns into spot, drill and Tap M5, and its bore measures within Ø22 H7.
