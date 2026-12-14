---
id: TC-3
title: Mill stand (S1 step 11)
verifies: [C6]
---

Qt Test.
Given the control pod wired with the E-stop through the relay, when Design check is clicked, then the E-stop row is OK and reads "The E-stop breaks the mill's power through the relay."
When the E-stop is rewired to a GPIO pin only, then the list is marked out of date; when it is run again, then the row is an error and clicking it selects the E-stop.
