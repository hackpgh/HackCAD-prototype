**Requirement.** Each tutorial step becomes one Qt Test script. It finds controls by their object name, clicks, drags and types as a person would, waits until the model has finished rebuilding, and then checks the result by asking the core with `hc_query` (R-APP-916), which must exist before the scripts can read a result. Steps of one tutorial build on each other: the script for step 5 first replays steps 1 to 4, or opens the project those steps saved. Scripts are named after tutorial and step, such as `acceptance.S7.01`, and can be run one by one or all together.

The first scripts cover step 1 of three tutorials: the bins (S7: a 3D print project `bit-bins` with no tool sets), the camera slider (S2: `cam-slider`, 3D print, with Motion and Electronics) and the flying toaster (S8: `flying-toaster`, 3D print, with Motion and Electronics, millimetres).

**Rationale.** The nine tutorials are the acceptance tests of the whole plan (SRC-29#p1). Acting through the window and checking through the core finds both kinds of fault: a button that does nothing, and a model that is wrong. The test names and the 30-second limit are assumed.

**Verification.** The three scripts pass on all three systems. Broken versions of the app make them fail with a message that names the step and the control.
