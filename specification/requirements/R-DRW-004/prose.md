**Requirement.** Click one straight edge for its length, a circle for its diameter, an arc for its radius, two parallel edges or two points for a distance, or two other edges for an angle. The value is that of the real part, at any scale. It stays attached to the same edge when the model changes. If that edge disappears, the dimension turns amber with its last value, and is left out of exports until the member picks another edge or removes it. Sheets always use the Standard style, with 3.5 mm text. Numbers are fractions to 1/32 in for woodworking, three decimals for machining, and up to two decimals in millimetres otherwise. Isometric views cannot be dimensioned, because lengths in them are not true.

**Rationale.** Leaving amber dimensions out of exports is assumed: a wrong size on paper is worse than a missing one, and the export says how many were left out. Text height is assumed, from ISO 3098's series.

**Verification.** Qt Test for picking, GoogleTest for values and attachment.
