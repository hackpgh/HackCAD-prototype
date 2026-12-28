**Requirement.** For a hole or a shaft up to 120 mm, the member picks a purpose or a code:

| Purpose | Code | Use |
|---|---|---|
| Loose running | H11/c11 | dirty or rough machinery |
| Free running | H9/d9 | turns fast, precision not needed |
| Running | H8/f7 | turns and stays centred |
| Sliding | H7/g6 | slides by hand, almost no play |
| Locating | H7/h6 | fits together by hand, comes apart |
| Locating, light tap | H7/k6 | needs a tap, comes apart |
| Locating, tight | H7/n6 | needs a press, can come apart |
| Press | H7/p6 | pressed, stays |
| Heavy press | H7/s6 | pressed or shrunk on, permanent |

The limits appear at once: a 22 mm bore with H7 may measure 22.000 to 22.021 mm. For a pair the smallest and largest gap is shown; for 22 mm H7/g6 that is 0.007 to 0.041 mm. Inch sizes are converted and shown with four decimals. Fits are offered only on round features, and only for sizes in the table.

Check values in micrometres, from ISO 286-2 (upper / lower):

| Size | H7 | g6 | h6 |
|---|---|---|---|
| 3–6 | +12 / 0 | −4 / −12 | 0 / −8 |
| 6–10 | +15 / 0 | −5 / −14 | 0 / −9 |
| 10–18 | +18 / 0 | −6 / −17 | 0 / −11 |
| 18–30 | +21 / 0 | −7 / −20 | 0 / −13 |
| 30–50 | +25 / 0 | −9 / −25 | 0 / −16 |

A fit can be typed over: the panel then says "Your own values" with what the code would give, and one press takes the fit back. If a size grows out of the table later, its code stays, without limits, and the panel says why.

**Where the values come from.** They are in `data/fits/iso-286.json`, typed in from IS 919 (Part 2):1993, the Indian edition that is identical with ISO 286-2:1988, read on 2026-12-28 at https://law.resource.org/pub/in/bis/S01/is.919.2.1993.pdf. They were compared with the tables of ANSI B4.2-1978 (R1994) at https://faculty.ksu.edu.sa/sites/default/files/fits_si_tables_ansi_b4.2-1978_r1994_1.pdf. Of 1188 values two differ, and both are misprints of that copy, as its own fit columns and the rows beside them show: d9 at 1 mm (0.995 for 0.955) and d9 at 12 mm (11.956 for 11.950). Every zone is also exactly as wide as its grade allows. The edition of 2010 calls itself technically revised and was not read, so TC-M1 stays open.

**Rationale.** The first value, Ø22 H7 = 22.000 to 22.021, is in SRC-22#p15. The choice of codes and the limit of 120 mm are assumed. Holes K, M, N and P need a further rule (delta) and are left out, as are all other codes.

**Verification.** GoogleTest on the check values; a manual check on the full table.
