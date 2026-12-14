**Requirement.** Parts and assemblies are written as STEP, in the AP242 form by default (default assumed) or AP214, in millimetres and with exact surfaces. A part used several times is written once and placed several times, with names and colours. Reference bodies are left out. A thread that is shown only as a texture becomes a plain cylinder, and the app says so.

**Rationale.** STEP is how a part gets to a machinist or another CAD program without losing precision.

**Verification.** GoogleTest round trips, and opening in another program.
