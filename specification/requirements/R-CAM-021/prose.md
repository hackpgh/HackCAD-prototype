**Requirement.** The member watches the stock being removed, can go to any moment, and sees how long each setup takes.

- The viewport must play the stock removal of the router table job at 60 frames a second on the minimum hardware.
- The simulation must show the state at any scrubber position within 100 ms, equal to the state reached by playing up to it.
- The simulation must estimate each setup's run time from the feeds, the rapid speed, acceleration, spindle starts and 30 s for each bit change, within 10% of the reference simulator.
- The app window must offer play, pause, single steps and the speeds 1x, 10x, 50x and fit to 30 s, and must move in steps when the system asks for reduced motion.
- The simulation must start setup B from the stock that setup A left, turned over.

**Rationale.** The simulation is the preview for CAM (SRC-20#p23). The 60 frames a second are from SRC-15#p56. The 10%, the 100 ms and the 30 s are assumed.

**Verification.** A performance test in CI, GoogleTest for the time and the states, and Qt Test for the controls. Both setups of the router table play one after the other and show two run times.
