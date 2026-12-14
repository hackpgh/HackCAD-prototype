**Requirement.** A part dropped near something that fits is shown in place with one key to accept. Parts that simply touch are held together. From the Model workspace, Make it move leads straight to the joint.

- The assembly solver must look for matches between the dropped part's connectors (shaft axes, hole patterns, faces) and geometry within 20 px of the pointer.
- The assembly solver must order suggestions by the number of matching holes, then the matching shaft diameter, then the nearest face, and must add each suggestion turned by 90 degrees about its axis where the part allows it.
- The app window must preview the first suggestion, accept it with Enter, go to the next with Tab, and leave the part where it is with Escape.
- The assembly solver must cut missing holes into the host only on acceptance and only in Footprint mode, in the same undo step as the joint.
- The assembly solver must add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be loose, and must remove the automatic joint when the member adds one of their own between the two parts.
- The app window must offer Make it move on every part in Model, and open Assembly with the Joint panel and the part already picked as the moving part.

**Rationale.** Members rarely place a part by numbers (SRC-16#p14), and look for joints in Model (UF-17). The distance of 20 px and the order are assumed.

**Verification.** GoogleTest for the order; Qt Test for keys and for Make it move. A NEMA 17 dropped on a bracket is seated with one key press.
