**Requirement.** If a part has a pocket or a blind hole whose depth cannot be seen in any view, the hint bar says "This part has hidden depths · Add a section". The button starts a section through the largest such feature. The suggestion goes away when a section shows the depth, or when the member dismisses it; on that sheet it does not come back.

**Rationale.** New members may not think of a section (UF-36, SRC-20#p27). This is a Could: it can be left out without harm to other work.

**Verification.** GoogleTest for finding depths, Qt Test for the hint.
