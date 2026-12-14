**Requirement.** Feeds follow from the bit, the material and the machine. Gentle, Normal and Fast change how hard the bit works. The numbers are always visible, can be edited, and never go past what the machine allows.

- The toolpath engine must work out the feed as spindle speed x flutes x chip load, with the chip load from the tool's entry for the material, multiplied by 0.7 for Gentle, 1.0 for Normal and 1.25 for Fast, and must default to Normal.
- The toolpath engine must limit the spindle speed to the machine's range first and then work out the feed from the limited speed.
- The toolpath engine must limit the feed to the machine's maximum, and must report that the value was limited.
- The toolpath engine must set the plunge feed to 30% of the feed, and no higher than the machine's maximum Z feed.
- The toolpath engine must not supply a feed when the tool has no chip load for the material, and must ask for the missing chip load.
- The toolpath engine must refuse an edited feed, plunge or spindle speed that is not a finite number greater than zero or that is above the machine's limit, and must keep the last valid value.
- The app window must show the spindle speed, feed, plunge and chip load beside the preset, with their units.

**Rationale.** Plain words lead and the numbers stay on screen (UF-32, SRC-16#p32). The speed is limited before the feed so that a slow spindle does not push too much material past each flute. **Assumed:** the factors 0.7, 1.0 and 1.25 and the 30% plunge.

**Verification.** GoogleTest with worked numbers; Qt Test for what is shown. The three presets give three feeds in the ratio 0.7 : 1 : 1.25 until a machine limit is reached.
