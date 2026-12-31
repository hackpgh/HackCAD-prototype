---
title: Safety checks and cables
---

# Safety checks and cables

What the Design check says about emergency stops, batteries and cables, and how cables and cable chains are kept, as the code on `main` is built
(#123). It implements R-ELEC-035 (E-stop rule and design check), R-ELEC-036 (battery) and R-ELEC-037 (cables and chains) on the panels SCR-ELEC-09
and SCR-ELEC-06. Room and ports of modules are on [Electronics modules](electronics-modules.md); the wires are on
[The wiring list and the pin map](wiring.md).

**These checks help to find mistakes. They do not certify a machine.** The panel says so too, and names what it did not look at. A list without a
problem does not mean that a machine is free of danger.

## What a member can do

- **E-stop.** Insert the E-stop button, a motor supply, the mill and a relay, and wire them. **Design check** says whether the E-stop breaks the power
  of each motor by itself or through the relay. It is an error when the E-stop only tells the controller, or when a motor has a way around it.
- **Battery.** The LiPo battery brings its pocket: ribs of 4 mm, 1 mm of room and two slots for a strap. The sizes of six packs that are sold can be
  chosen, any other can be typed. Tick the three points in the panel: protected cell, fuse fitted, no sharp edges near the pocket.
- **Cables.** In **Wiring**, choose a wire and click **Make a cable**: all wires between the two parts are then one cable. Type its thickness, and the
  smallest bend from its data sheet. **Add point** leads it around something.
- **Moving cables.** When a joint moves one end, the panel asks how the cable travels: **Free cable** or **Cable chain**. The length and the links of
  the chain are worked out. Cables and chains are in the parts list.

## The rule for the E-stop

`check_stops()` (`stop_rule.h`) follows the wires of the netlist. The library says what a pin does with power (`power` in its `electronic`), and
an E-stop has the rule `breaks_motor_power`.

```mermaid
flowchart LR
  supply[Motor supply] --> way{"Through the E-stop, or a relay\nwhose coil needs the E-stop?"}
  way -->|every way| ok[Breaks the power]
  way -->|one way is not| error[Error, with the motor]
  pin[Controller pin] --> tells{"E-stop reaches only pins?"}
  tells -->|yes| error2["Error: only tells the controller"]
```

Where the wiring does not say enough, the rule takes the worse case:

- a part of which nothing is known lets the current through;
- a controller drives every coil that it can reach;
- a relay keeps its first state until its coil is known to be without current;
- the ground is no way for the current of a motor, so an E-stop between motor and ground counts as passed by.

A motor without a known supply, or a supplied motor in a project without an E-stop, reads "Not checked".

## Batteries

`battery_check.h` measures the distance to boards and their parts: a touch is an error, less than 1 mm a warning. Screws, inserts and edges sharper
than 90° within 5 mm are warnings with their name. A part whose edges could not be searched is named as well. The ticks are kept with the battery by the command
`confirm_battery` and are gone when it is exchanged or gets another size.

## Cables and chains

- **A cable** is kept in the circuit: its two parts, thickness, smallest bend, way (`free` or `chain`) and points. Commands: `add_cable`, `edit_cable`,
  `delete_cable`.
- **The curve** (`cable_curve.h`) leaves each connector straight for 5 mm and has no corner. A larger smallest bend makes the straight part longer.
- **The check** (`cable_check.h`) looks at the curve as the parts stand and at both ends of the travel of each joint that moves it, one joint at a time.
- **A chain** has the smallest radius of 18, 28 and 38 mm that all its cables allow. Its length is half the travel plus π times the radius plus 20 mm, in
  links of 10 mm. If no radius is large enough, the cable is named and there is no chain.

## Sources

All were checked on 2026-12-31.

| What | Source |
|---|---|
| An E-stop cuts the energy, stays pressed in and works at all times; it backs up other safeguards | [Directive 2006/42/EC](https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32006L0042), Annex I, 1.2.4.1 and 1.2.4.3; [HSE L22](https://www.hse.gov.uk/pubns/priced/l22.pdf), paragraphs 175 to 178 |
| Length of a cable chain | Dynatect: [how to size a carrier](https://dynatect.com/resources/how-to-size-your-carrier/), [terminology](https://dynatect.com/resources/cable-carrier-terminology/) |
| The smallest bend is a property of the cable, and larger when it moves | [igus](https://toolbox.igus.com/motion-plastics-blog/what-is-a-cable-bend-radius-and-why-is-it-important/) |
| Sizes of batteries | [Adafruit 2011](https://www.adafruit.com/product/2011) and [328](https://www.adafruit.com/product/328), [Pimoroni](https://shop.pimoroni.com/products/lipo-battery-pack) |
| Do not crush, puncture or short a cell | [Adafruit guide](https://learn.adafruit.com/li-ion-and-lipoly-batteries) |

**No source was found** for: the chain radii 18, 28 and 38 mm, the limits of 1 mm and 5 mm at a battery, the 5 mm that a cable leaves a plug straight,
the size of the strap slots, how much a cell swells, and the sizes of the E-stop, the mill and the motor supply. These are HackCAD's own values; the
sizes can be typed. That an E-stop must not go through a program is this project's requirement; ISO 13850, NFPA 79 and OSHA 1910.144 could not be read.

## Known limits

- **Not checked at all:** a short circuit, a wrong voltage on a pin, and what a wire can carry.
- **E-stop:** whether it stays pressed in, what its contacts and the relay can carry, power that a controller gets over USB, and a motor that runs
  straight from a controller.
- **Battery:** its state and charging, room to swell, square edges, and anything sharp that is not in the model.
- **Cables:** the way of a chain through the model, two joints that move at once, and the first bit at each plug. A joint without a limit is named, as its
  ends are not known.
- The points of a cable are typed. They cannot be dragged in the view.
- There are no ready-made cables on the shelf: how far a cable may be bent is in its data sheet.
- Nothing was built or tried by hand, and no machine was wired with it.

## Tests

| Test | Covers |
|---|---|
| `tests/core/circuit/stop_rule_test.cpp` | `StopRule.*`: R-ELEC-035 |
| `tests/core/library/battery_check_test.cpp` | `BatteryCheck.*`: R-ELEC-036 |
| `tests/core/circuit/cable_test.cpp` | `circuit_cables.*`: R-ELEC-037 |
| `tests/shell/viewport_safety_test.cpp` | The E-stop of the mill, the ticks of a battery and the question about a moving cable, with mouse and keyboard |
| `tests/shell/assembly_bill_test.cpp` | Cables and chains in the printed parts list |
| `tests/shell/screens/elec_modules.cpp`, `elec_wiring.cpp` | The clauses of SCR-ELEC-09 and SCR-ELEC-06 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | The page: the E-stop rule, batteries, cables and cable chains (#123) |
