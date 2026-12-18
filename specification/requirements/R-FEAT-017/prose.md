**Requirement.** A thread is normally only recorded and drawn as a texture: the model stays light, and drawings and CAM know that the hole is tapped. "Modelled" cuts the real 60° helix, for parts that are printed with their thread, and widens it by the printer's clearance, half on each flank. Modelled threads work for pitches of 0.4 to 4 mm and up to 20 turns (assumed limits). If the pitch is less than twice the nozzle width, HackCAD warns that the thread may not print and suggests a heat-set insert; the hole is still made, and the step shows the warning like any other. Both kinds are also available on round shafts.

**Rationale.** A modelled thread makes hundreds of faces and slows everything that follows, so it is a choice and not the default (SRC-15#p16, SRC-16#p24).

**Verification.** Solid checks and measurements on a section.
