**Requirement.** A study moves the mechanism through one cycle, or through chosen values over time, and plots any joint. The plot and the model always show the same moment.

- The motion engine must run One turn of motor as one full turn of the driven joint at its speed, solved at steps of at most 2 degrees and at most 0.1 s.
- The motion engine must plot any joint's value with its lowest, highest and range, in degrees or in the project's length unit.
- The app window must move the model to the scrubber's moment within 33 ms, and the plot's cursor with it, in both directions.
- The motion engine must store studies with the project as what was asked, without their results, and must mark a result out of date when a parameter, a joint or a part that it depends on changes.
- The motion engine must run the study again on request, and must show the curve of the last run that differs in a dashed line beside the new one, until the project is closed.
- The motion engine must stop at the last valid position and report the joint value when the mechanism cannot go on, and must not draw a curve past that position.
- The motion engine must let free joints be dragged outside a study with all linked parts following.
- The app window must tell several curves apart by line style and a label as well as colour, and must play in steps when the system asks for reduced motion.

**Rationale.** A result is never stored, so a project that is opened again cannot show one that is out of date as if it were true. The values are the toaster's (SRC-24#p18) and follow from the geometry: 42.6 and 51.0 degrees. The steps in time match the collision check of SRC-27#p22. The 2 degrees and 33 ms are assumed.

**Verification.** GoogleTest compares with the exact geometry; Qt Test for the scrubber. The flap reads 43 degrees with an 18 mm rocker and 51 degrees with 15 mm.
