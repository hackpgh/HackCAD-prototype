---
id: TC-6
title: Without joints, and what is meant to be inside
verifies: [C1, C2, C4]
---

GoogleTest and Qt Test. Automated: shell test `viewport_test_fit_test.says_what_it_needs_without_joints`; core tests `test_fit.a_hundredth_of_an_inch_is_the_limit`, `two_boards_without_a_joint_overlap`, `a_reference_in_a_part_is_an_overlap`, `no_kind_of_joint_reports_itself` and `a_cabinet_as_designed_fits`. The footprint exception and the distance of parts more than 2 in apart are not tested.

**Given** parts without a joint; a tenon joint moved 0.009 in and 0.012 in; and every kind of joint and a cabinet with drawers as they are made,
**when** they are tested,
**then** without a joint the tool reads "Join two parts to test the fit" and lists nothing; 0.009 in is no gap and 0.012 in is one; and no joint reports itself or its screws.
