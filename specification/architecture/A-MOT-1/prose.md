Makes assemblies move. A link ties two joints together by a ratio (gear, belt, lead screw, rack), a drive turns one joint, and a study runs the mechanism through a cycle while recording any joint value and checking for collisions (SRC-15#p17, SRC-15#p22).

It also holds the calculations that go with a mechanism: belt length from pulley sizes and centres, gear centres from module and teeth, steps per millimetre and per degree from motor and microstepping, the type and swing of a four-bar linkage, and the lifted weight against a spring's range. These are plain functions with exact expected values in the tutorials, such as 80 steps/mm at 1/16 and a 1,370 mm belt loop for the camera slider.

A study reads the assembly and never changes it. Results are recomputed after a parameter change, not saved. The limit on ratio error is assumed.
