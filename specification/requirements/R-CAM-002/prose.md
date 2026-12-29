**Requirement.** The blank is the part plus a margin, a stock-library item or another body. Its size is compared with the machine's travel before the job is created. This compares sizes only: HackCAD does not know where the blank sits on the machine.

- The toolpath engine must offer three kinds of stock: the part's bounding box plus a margin in X and Y, an item from the stock library, centred below the part, and a chosen body.
- The toolpath engine must default the margin to 12.7 mm (1/2 in) in projects that use inches and 10 mm in others, and must refuse a negative margin.
- The toolpath engine must refuse a blank that does not contain the part on every side, naming the side and the shortfall.
- The toolpath engine must refuse to create a job whose blank is larger than the machine's X or Y travel, giving both sizes, where a blank as large as the travel fits, and must not turn the blank by itself to make it fit.
- The toolpath engine must allow a job on a profile that has no travel yet, with the fit reported as unknown, never as fitting.
- The app window must keep Create job unavailable while the blank does not hold the part or does not fit the machine, with the reason beside the size.
- The viewport must draw the blank as a translucent outline around the part.

**Rationale.** The first crash a novice meets is a blank that does not fit. The margin defaults come from the router table tutorial (SRC-20#p18); the metric default is assumed.

A piece of stock is as thick as the library says. Plywood sold as 3/4 in is 23/32 in thick, so a part of 3/4 in does not fit into it and is refused with the shortfall. The Shapeoko's profile says 406 mm, so a blank of exactly 16 in (406.4 mm) is refused; the message then shows both sizes with enough places to tell them apart.

**Verification.** GoogleTest with the router table's numbers and with oversized, undersized and unknown cases; Qt Test for the dialog's states. The 20 × 14 in top gives a 21 × 15 in blank that fits, and an oversized blank cannot become a job.
