---
id: TC-1
title: Traces and connections
verifies: [C1, C2, C3, C9]
---

GoogleTest.
Given two pads of net D9, when a trace with one bend is drawn between them, then D9 has no airwire and the trace is locked.
When the trace ends in free space or on a pad of net A0, then it is refused.
When the trace is deleted, then one airwire for D9 is back.
When a part with a trace on its pad is moved by 5 mm, then the trace has the same points and the airwire of the connection is shown.
