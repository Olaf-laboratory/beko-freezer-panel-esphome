# Beko freezer panel bus

Measured on a **Beko RFSA210K40WN** (upright freezer with drawers). The display panel inside the top of the
cabinet has **two 74HC595 shift registers**, transistors, touch-key ICs and **no microcontroller** – everything
is driven by the main board over a 6-wire cable.

## Connector (panel side, pads 1–6 from the left, see `panel-connector.jpg`)
| Pad | Wire | Average voltage* | Function |
|---|---|---|---|
| 1 | red | 5 V | supply |
| 2 | black | 0 V | GND |
| 3 | green | 0 V | touch-key return (pulses while Set / Quick is touched) |
| 4 | brown | 0.58 V | LATCH – high while a frame is shifted (~260 µs) |
| 5 | grey | 4.2 V | DATA (mostly 1) |
| 6 | blue | 0.24 V | CLOCK |

\* multimeter DC reading while running – the fast lines only show an average.

The freezer keeps cooling with the panel unplugged – the panel is only display and keys.

## Frames
* **16 clock pulses per frame**, clock ≈ 62 kHz, data valid on the rising edge, MSB first.
* **≈ 480 frames per second**, one every ≈ 2 ms.
* The **low byte** is a walking zero: `FE, FD, FB, F7, EF, DF, BF, 7F` – it scans the touch keys
  (the green wire returns the key state).
* Only in the frame with low byte **`FE`** the **high byte = indicator LEDs, active LOW**.
  In the other seven frames the high byte is `FF`.

Example idle sequence (`frame = high:low`): `FEFE FFFD FFFB FFF7 FFEF FFDF FFBF FF7F …`

## LED byte (high byte of the `xxFE` frame, 0 = LED on)
The "−18" on the panel is **not a digit display** – it is a back-lit print; one LED lights the selected value.

| Bit | Mask (LED on) | Byte (only this LED) | Meaning |
|---|---|---|---|
| 0 | `01` | `FE` | −18 °C |
| 1 | `02` | `FD` | −20 °C |
| 2 | `04` | `FB` | −22 °C |
| 3 | `08` | `F7` | −24 °C |
| 4 | `10` | `EF` | "!" warning **or** unknown (not confirmed) |
| 5 | `20` | `DF` | Quick freeze (e.g. `DE` = −18 + Quick) |
| 6 | `40` | `BF` | "!" warning **or** unknown (not confirmed) |
| 7 | `80` | – | not used |

Pressing **Set** cycles −18 → −20 → −22 → −24 → −18 (`FE → FD → FB → F7 → FE`).

After power-on the board runs a **lamp test**: byte `80` (all LEDs on) for ~4 s, then `FF` (all off) for ~2 s,
then the normal state. The firmware ignores `80`.

## Open questions
* Which of bit 4 / bit 6 is the "!" LED – the firmware reports both as *Warning* and logs the byte.
  Please open an issue with the log line if your freezer shows the "!".
* Sending key presses (Set / Quick) from the ESP – not done, the ESP only listens.
