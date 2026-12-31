**Requirement.** The Electronics shelf has ready-made modules: ESP32 DevKit, ESP32-C3 SuperMini, TMC2209 and external stepper drivers, a 5 V buck converter, 1-channel relay module, DRV8833 motor driver, 4-axis FluidNC controller and an 8-LED WS2812B strip. Each has its real outline, mounting holes, ports, named pins, height and the source of its sizes, and says whether it runs warm.

A module dropped on a flat face can be inserted as Part + standoffs. The body gets a standoff (5 mm high to start) under every mounting hole. A module without holes gets four corner supports. The standoffs move with the module and go when it is deleted.

Design check then reports the smallest gap around each module, for example "3 mm clear around every part". It also says whether each port lines up with an opening to within 1 mm.

**Rationale.** Modules with their real holes mean that nothing has to be measured (SRC-27#p19). The ESP32-C3 SuperMini has no mounting holes on common versions, so the tutorial's standoffs are corner supports here. The heights and the 1 mm are assumed.

Measured parts are named by maker and version, because boards sold under the same name differ. A size that its source does not state is marked as our own in the part, never presented as measured.

**Verification.** Core tests insert modules with and without holes and measure the clearance. A shell test repeats step 19 of the flying toaster.
