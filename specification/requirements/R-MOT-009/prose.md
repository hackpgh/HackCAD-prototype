**Requirement.** While a study runs, parts are checked against each other, and against reference bodies such as a camera. A hit stops the playback, and a near miss is reported.

- The motion engine must check for collisions at least every 0.1 s of the study and at least every 2 mm of movement of any part, and must narrow the first contact down to 0.1 mm or 0.1 degrees.
- The motion engine must stop playback at the first contact and report both parts, the time and the joint values.
- The motion engine must include reference bodies unless the member turns them off, and must leave out pairs that a joint connects, that gears, a rack or a lead screw let work on each other, or that an intended fit holds in contact, and must say that parts connected by a joint are not compared.
- The motion engine must list a pair that shares volume before anything moves, and say that it is not followed.
- The motion engine must report each pair of parts that are not joined and come closer than 20 mm at the end of a joint's travel, or closer than 1 mm at any time, with the distance and the moment.
- The motion engine must check all of the study's time even after the first contact when the member asks for the complete list.
- The motion engine must report "not checked", and not "no collisions", when the check was cancelled or failed, or for a part that could not be checked.

**Rationale.** The check every 0.1 s is from SRC-27#p22. On its own it could step over a thin part at high speed, so a limit on distance is added. The 20 mm, which makes the 12 mm of the tutorial a warning, the 1 mm and the 2 mm are assumed.

**Verification.** GoogleTest with parts placed to collide, to pass by, and to be thin. The slider reports no collisions, and the camera 12 mm from the idler end at full travel.
