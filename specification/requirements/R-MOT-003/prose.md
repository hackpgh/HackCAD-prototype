**Requirement.** The member gives a ratio and Fine, Medium or Coarse. HackCAD finds whole tooth counts that mesh, and always offers a way on when the wish does not fit.

- The motion engine must use module 0.8 for Fine, 1.0 for Medium and 1.5 for Coarse, with a pressure angle of 20 degrees, and must take the backlash from the printer profile's running clearance.
- The motion engine must, when the distance is free, use the smallest pinion of 20 teeth or more that gives a whole number of teeth for the large gear, and when no pinion of up to 60 teeth does, the smallest one whose ratio is within 0.005 of it or else the nearest, and say both ratios.
- The motion engine must set the distance between centres to module x (teeth 1 + teeth 2) / 2.
- The motion engine must, when the distance is fixed by two shafts, use the tooth counts that meet both the distance and the ratio, and otherwise offer the two nearest ratios at this tooth size and every other tooth size that fits, without changing anything by itself.
- The motion engine must refuse a gear with fewer than 12 or more than 200 teeth, and a ratio that is not between 1 : 1 and 10 : 1 for one pair.
- The motion engine must let module, pressure angle (14.5 to 25 degrees), backlash and tooth counts be changed under More, and must keep both gears at the same module and pressure angle.
- The app window must keep the distance between centres fixed while the pinion is dragged around the large gear with the gear panel open.

**Rationale.** Ratio first, engineering terms later (UF-12). The 12 teeth are the printable minimum in SRC-27#p14. **Assumed:** the modules for Fine and Coarse, the 20-tooth start, the largest ratio and the 200 teeth.

**Verification.** GoogleTest with a table of ratios and distances. 3 : 1 at Medium gives 20 and 60 teeth, 40 mm apart.
