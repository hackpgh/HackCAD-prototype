---
requirement: R-ELEC-035
title: E-stop safety rule and the electronics design check
status: implemented
version: 0.2.0
date: 2026-12-31
issue: 123
---

# R-ELEC-035 — E-stop safety rule and the electronics design check

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-31 | implemented | #123 | Design check follows the wires from each motor supply: an E-stop has to break the power itself or through a relay whose coil needs it; a stop that only tells the controller and a motor with a way around are errors; the panel says that it does not certify a machine and names what it did not look at; short circuits and wrong voltages on a pin are not checked | [Safety checks and cables](../narrative/architecture/safety-checks.md) |
