**Problem.** CAM programs usually make members select geometry again and enter depths the model already knows. Bore, tap and helical are unfamiliar terms (SRC-22#p22).

**Change.** Operations come from the features on the model and stay linked to them. Hole types bring their own operations, each with a one-line explanation, and toolpaths refresh as the model changes.

**What it covers.**

- Machining intent on a feature records the operation, the tool, the depth and the side, and is evaluated like any other feature (MX-2, Must).
- The operations are facing, pocket, contour with holding tabs, drill, bore, tap, countersink, engrave and V-carve (CM-2, Must).
- A hole's type chooses its operations, such as spot, drill and tap for a tapped hole (UF-45, Could).
- Every operation name carries a one-line explanation (UF-45, Could).
- Toolpaths follow the model: an edit regenerates them in under 2 s for 2.5D work (SRC-15#p56, Must).

**Done when.**

- The router table top's job opens with five operations made from the model, with no operation entered by hand (SRC-20#p19, step 17) (UC-1).
- The outline is cut last and leaves tabs that hold the part in the blank (SRC-20#p22, step 20) (UC-1).
- Picking the side plate's tapped-hole group creates spot, drill and Tap M5 operations (SRC-22#p15, step 13) (UC-2).
- The bearing bore is cut to the model's Ø22 H7 limits, 22.000 to 22.021 mm, with a 0.1 mm spring pass (SRC-22#p15, step 13) (UC-2).
- Changing a pocket's size or depth updates its toolpath in under 2 s, and the job shows that it must be simulated again (UC-3).
- A pocket with a corner or slot too narrow for the chosen bit says so and names the narrowest place, and never cuts outside the pocket (UC-1).
