---
id: TC-4
title: Who waits and who is refused
verifies: [C7, C8, C9, C10, C12]
---

GoogleTest `hc_rebuild.nothing_waits_for_it`, `hc_rebuild.shapes_change_only_when_the_caller_asks`, `hc_rebuild.a_face_of_a_replaced_body_is_refused`, `eval_worker.an_outdated_result_is_dropped` and `eval_plan.holds_what_shapes_depend_on`.

**Given** a document whose rebuild is held by the test.

**When** an edit, undo, save, a sketch on a face, a projection and a wait of a few ms are asked for; then the rebuild is let go and ends, and a face of the old shape is named before the events are fetched.

**Then** the edit, undo and save succeed; the others give the status "busy" and change nothing. The mesh is the old one until the events are fetched, and naming the face is refused until then. Afterwards everything succeeds. An edit that changes no step brings no event of a rebuild.
