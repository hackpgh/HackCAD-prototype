**Requirement.** A dimension can have no tolerance, a ± value, separate plus and minus values, two limits, or a fit code. HackCAD always shows the smallest and largest size that result. The model itself keeps the plain size. If that size changes later, the plus and minus values stay; limits typed as two sizes are kept as their distance from the plain size. An upper limit below the lower one is refused. On drawings a tolerance looks like 22 ±0.05, or 22 with +0.02 above −0.01, or 22.05 above 21.95. It comes along when a dimension is imported, and can also be put on a dimension made on the sheet.

**Rationale.** Keeping the geometry at its plain size is usual: the machinist aims within the limits (SRC-22#p15). Keeping the deviations when the size changes is assumed.

**Verification.** GoogleTest for limits and texts, Qt Test for the panel.
