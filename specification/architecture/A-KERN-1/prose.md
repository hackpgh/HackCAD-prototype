A thin layer around Open CASCADE (OCCT) 8, the only place in HackCAD that includes its headers. It offers the operations HackCAD needs in HackCAD's own terms: create, extrude, boolean, fillet, shell, draft, tessellate, hide lines, read and write STEP (SRC-17#p3).

The layer exists for two reasons. If a better kernel matures, it can replace OCCT here without changing features or shells. And every operation returns, with its result, the history of which input faces and edges became which output faces and edges, which persistent naming needs.

Kernel failures on fillets and booleans are a known high risk (SRC-15#p61), so each operation catches OCCT exceptions, checks that the result is valid, retries with a wider tolerance where that is safe, and otherwise returns a reason the user can act on, such as the largest fillet radius that still works.
