**Requirement.** Bits are stored with the geometry that the checks need, and with the name and drawer that a member needs to find them. The space's own bits are kept apart from the built-in list.

- The profile store must hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip load, depth per pass and spindle speed per material, shop name, drawer, and whether the bit is there.
- The profile store must refuse a tool with a diameter, a cutting length or a flute count that is not greater than zero, a cutting length greater than the reach, or an included angle outside 10 to 170 degrees, naming the field.
- The profile store must keep inch and metric sizes as entered, and must convert sizes without rounding for calculation.
- The profile store must mark each tool as owned by the space or not, and must keep working from the last copy when the space library's folder cannot be reached.
- The profile store must bring a starter set of bits from the published data of their makers, each with the source and the day it was read for its sizes and for its speeds, and must not show any of them as a bit that the space has.
- The profile store must let a member save, change and remove a bit in the space's library or in the member's own, a bit of the member coming before one of the space and that before the starter set, and a bit of the starter set that is saved keeping its ID.
- The profile store must leave out, not fill in, a chip load, a depth per pass or a spindle speed that no source gives, and must say so where it is asked for.
- The app window must show owned tools first with their shop name and drawer, filtered by type and size.

**Rationale.** The collision checks are only as good as the bit's reach and cutting length, so impossible values must be refused at the source. Shop names let a member match the bit in the drawer (SRC-15#p55). Nobody has listed the bits of the space yet, so the starter set (#91) is only something to pick from: a bit counts as owned when a member adds it after looking in the drawer.

**Verification.** GoogleTest covers validation and the offline copy; Qt Test covers the list. A bit with impossible geometry cannot be saved, and the space's bits are found with the network drive unplugged.
