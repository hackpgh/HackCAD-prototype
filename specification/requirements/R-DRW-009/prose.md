**Requirement.** A callout is written from the hole itself, so it cannot be mistyped. Examples:

| Hole | Callout |
|---|---|
| Four plain through holes of 6 mm | `4X ⌀6 THRU` |
| Tapped M5, 10 deep | `M5×0.8 ↧10` |
| 1/4-20 through | `1/4-20 UNC THRU` |
| ⌀6.6 with a ⌀11 counterbore 6 deep | `⌀6.6 THRU` then `⌴⌀11 ↧6` |
| ⌀0.190 in with an 82° countersink for a #10 flat head | `⌀0.190 THRU` then `⌵⌀0.385 × 82°` |
| Two slots 5 wide and 20 long over all, through | `2X 5 × 20 SLOT THRU` |

Equal holes share one callout with a count. Threads are drawn the simplified way: a thin three-quarter circle from above and thin lines from the side. The symbols ⌀ ↧ ⌴ ⌵ travel inside the exported file, so they print anywhere.

**Rationale.** Machinists read these without a legend. The notation is that of ASME Y14.5 and ISO 6410 for threads.

**Verification.** GoogleTest compares text; a capture covers the symbols.
