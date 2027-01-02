**Requirement.** On many displays the picture is not in the middle of the glass. Every display in the library knows the size of its picture and how far its centre is from the display's centre. Cutout, set to Displays, cuts a window as large as the picture and centred on it, and the window follows the display.

For a display that is not listed, Measure my display asks for seven calliper readings, one at a time: the display's width, height and thickness, the picture's width and height, and the distance from the display's left and top edges to the picture. HackCAD works out the offset and saves the display in the member's own library and adds it to the project. For a 121 × 76 mm display with a 108 × 65 mm picture that starts 8.6 mm from the left and 4.1 mm from the top, the picture is 2.1 mm right of centre and 1.4 mm above it. Readings that cannot be true are refused, with the amount.

The built-in library has three displays whose drawings give the place of the picture (all checked 2027-01-01): the [Raspberry Pi Touch Display, 7 inch](https://datasheets.raspberrypi.com/display/7-inch-display-mechanical-drawing.pdf), the bare [5 inch panel with 800 × 480 points](https://files.waveshare.com/upload/4/4a/5inch_HDMI_LCD%265inch_HDMI_LCD_B_panel_dimension.pdf) and the bare [0.96 inch OLED glass](https://cdn-shop.adafruit.com/datasheets/UG-2864HSWEG01.pdf). Driver boards, breakout boards, brackets and cables are not part of them. Others are left out because no drawing was found that says where the picture is, such as the Raspberry Pi Touch Display 2, or because every maker builds them differently, such as the small OLED boards with four pins: those are measured.

**What is not checked.** Whether the glass rests on the shell, and whether cables and boards behind the display have room.

**Rationale.** A window placed by the centre of the glass misses the picture, which was rated a high-severity problem (UF-57).

**Verification.** Core tests compute offsets and the window. Shell tests measure a display from start to end and cut windows for a display with Cutout.
