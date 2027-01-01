**Requirement.** For a join between two parts (a dovetail, a peg and socket, a lid's lip), select the joint and choose Interface sketch. The sketch lies on the plane where the parts meet and belongs to the joint. Draw the shape once and say which part adds it; the other has it cut. The two can be swapped.

The cut is larger than the shape by the fit clearance on every side, and deeper by the same amount (the extra depth is assumed). The fit is picked as Clearance, Running, Slip or Press, with the number from the printer or machine profile, or typed in the field Per side. Change the shape, the depth or the fit, and both parts follow. Each part's history shows the join as a step of its own.

If one side cannot be built, for example because the cut would break through, the preview is red with the reason and nothing is applied.

**Rationale.** UF-90 is a Must. The parts match because there is only one shape; two sketches with equal numbers would drift apart at the first change. Fits use the same profile values as every other fit.

**Verification.** A dovetail is drawn once; both parts' volumes and the gap between them are measured, before and after a change.

- TC-1 (GoogleTest): A dovetail with 0.2 mm.
- TC-2 (GoogleTest): One change, two parts.
- TC-3 (Qt Test): The named fits.
- TC-4 (GoogleTest): In the history, and with the joint.
- TC-5 (Qt Test): It does not fit.
