---
title: "Testing Instructions"
description: "First power-up and first checks for the low-voltage analog input slice."
---

# Testing

The board is not built, so nothing has been measured. If a step fails, switch off, do what it says, and
repeat it before you go on. Values marked "calculated" are mine.

- **You need** a Nano with the sketch of `firmware/`, which has not run on a board yet, and two 1 × 15
  sockets for it, soldered in its place; two bench supplies with a current limit and an output switch, one
  for 12 V and a **second** that goes from 0 to 4.5 V, and to 10 V only if a sensor needs it in step 12; a
  meter; an oscilloscope; 22 Ω, 5 W; the **stop lead**, a wire with 1 kΩ and a switch in it; a small
  screwdriver for the trimmers; and at the end a Loaf with its e-stop wired.
- **What can hurt:** nothing protects against reversed polarity on J2. The `5V` terminals of J6 to J8 are
  outputs, joined to the Nano's supply, and each sits beside a `GND`: **more than 5 V there destroys the
  Nano and U2 to U7.** The 20 mA limit does not prevent that: the board takes less, so the rail follows the
  supply. **Up to step 11 the second supply never goes above 4.5 V. Set it with the meter before you clip it
  on.** This board drives nothing, so nothing starts when the stop is released.
- **"Switch off"** means: the second supply, then USB out, then the 12 V. Wait until +5V reads under 1 V.
- **If something smokes or gets hot: the 12 V first, at the supply's output switch (in the Loaf, the Loaf's
  supply), then USB.**
- **Where to clip.** GND is J2 pins 1, 5 and 10 and the `GND` terminals of J6 to J8. +5V is the `5V`
  terminal of J6. The oscilloscope's ground is earthed and goes to GND only. The second supply's minus
  always goes to GND, so an earth link in it does no harm.

## Before power

1. **Look.** Lay the board on something that does not conduct. The Nano and U2 to U7 are out of their
   sockets. D1 shines out over the nearest board edge, and its pin 1 is at the end nearer the bus socket.
2. **Measure,** meter on ohms, everything unplugged. A climbing reading can take a minute.

   | Red lead | Black lead | Good | If not |
   | --- | --- | --- | --- |
   | J2 pin 2 (12V) | GND | climbs above 10 kΩ | near 0: a short near U1 or C1 |
   | J6 `5V` | GND | 1.4 to 1.9 kΩ: six trimmers side by side | near 0: a short near U1, L1 or D1. Open: F1 |
   | U1 pin 1 (back, at `*`), on the pin itself | J6 `5V` | under 5 Ω, F1 included | solder it: without it +5V can rise far above 5 V |
   | each of `CH0` to `CH5` | GND | 43 to 45 kΩ | that channel's two 22 kΩ, or a clamp diode |

3. **Set the trimmers,** at the empty sockets of U2 to U7 (U2 is CH0, U3 is CH1, and so on). Turn each GAIN
   fully counter-clockwise: pin 9 to pin 11 reads 10 to 12 kΩ. Turn each OFFSET fully clockwise: pin 3 to
   pin 11 reads under 150 Ω. With the notch toward the bus socket, pin 1 is at the lower left, pin 7 at the
   lower right, pin 8 above it and pin 14 at the upper left. The trimmers have no hard stop: stop when the
   reading no longer moves.
   - It moves the wrong way or not at all: that trimmer is turned round or badly soldered.

## First power

Off the Loaf, J1 and J3 to J8 empty, sockets empty. 12 V supply: minus to J2 pin 1 ("GND"), plus to J2 pin 2
("12V"), **limit 0.1 A**. Put the wires on with the output off, and check the polarity with the meter first.
Pin 3, beside the plus, is the bus clock: 12 V must not touch it.

4. Set 6 V and switch on: +5V stays near 0 V. Raise it slowly to 12 V: +5V comes at 7.1 to 8.1 V and reads
   4.9 to 5.1 V. The supply shows under 10 mA (calculated). Lower it: +5V goes at 6.1 to 7.4 V.
   - +5V above 5.3 V: the 12 V off at once, then check U1's pin 1. Supply at its limit: back to step 2.
   - +5V missing or late: check R45, R46, U1 and L1.
5. **The six channels, without the Nano.** Switch off. Put U2 to U7 in, all with the notch toward the bus
   socket: turned round, they short +5V. Second supply at 2.5 V, limit 20 mA: minus to J6 `GND`, plus to
   `CH0`. Look twice that it is not on `5V`. Switch on. In the Nano's socket, on the terminals' side,
   counted from the end away from "USB", CH0 is the 9th hole. It reads 2.4 to 2.6 V, and the other channels
   under 0.05 V.
   - Then move the plus, and read: `CH1` the 5th hole, `CH2` the 10th, `CH3` the 6th, `CH4` the 11th, `CH5`
     the 12th. Each time also at 0 V and at 4.5 V: under 0.05 V, and 4.3 to 4.7 V.
   - 12 V supply at its limit: a chip is turned round. One channel wrong: its chip first, swapped with a
     good one, then its clamp diodes on the back.
6. **Sensor supply.** Switch off, and take the second supply off. 22 Ω from J7 `5V` to `GND`, 12 V limit 0.3
   A. Switch on: 4.3 to 5.0 V on it. It gets hot (1 W). `5V` of J6 and J8 reads the same. Less: F1. Then
   switch off and take the 22 Ω off.

## USB and 12 V together

7. Put the Nano in, its USB socket over the word "USB". Look at the gap between it and U7 and write it down.
   Load the sketch with `pio run -t upload` in `firmware/`, the 12 V still off. +5V reads 4.3 to 5.0 V.
   - Less, or something warm: USB out, back to step 2.
8. Oscilloscope on +5V, single shot, trigger at 5.3 V. Switch the 12 V on with USB in: the peak stays under
   5.5 V, and +5V then reads 4.9 to 5.1 V. This once: normally the 12 V comes first. Switch the 12 V off,
   wait 10 s, and repeat with the trigger halfway between the two readings of +5V: it must fire, or the
   first result proves nothing. Take the oscilloscope off.
   - Above 5.5 V: check R45 and R46, and until then never have USB and 12 V on together.

## Functions and e-stop

From here on: 12 V on first, then USB, then the second supply. `pio device monitor` in `firmware/`, 115200.
A reset loses the settings. After a start the sketch prints `RESET,`, the cause, and `ESTOP,1`, as the line
is open.

9. **Counts.** Second supply as in step 5, plus to `CH0`. Send `2,2`: CH0 comes 16 lines at a time. At 0 V
   it reads 0 to 10, and at 2.5 V within 25 of 1023 × 2.5 / (+5V as measured), which is 512 at 5.00 V. Send
   `2,1` to stop.
   - Then `1,0,1,0,0,0,0`, the plus on `CH1`, and `2,2`: only CH1 is printed. The same for the others, the 1
     one place further each time.
   - Wrong here, but right in step 5: the plus is on another terminal, or a pin of the Nano has no contact.
10. **E-stop.** The LED is red so far. Switch off, and take the second supply off. The stop lead, closed,
    from J6 `5V` to J2 pin 6 ("ESTOP"), touching no other pin. It is the sixth from the top. Pin 9 has 12 V,
    and pin 3 is the bus clock. Switch on: green, and `ESTOP,0`. Open it: red and `ESTOP,1`, and the
    readings go on. Close it: green again.
    - LED dark: check D1. Always red: J2 pin 6 should read about 5 V. Check R43, U8 and R47. Always green:
      U8, R44.
    - In both cases switch off, and take the stop lead and the 12 V supply's wires off.
11. **In the Loaf.** The 12 V supply feeds the Loaf, limit 0.5 A, plug centre positive: measure it first.
    Seat the Slice with the Loaf off, no other Slice in it, and its stop pressed. Loaf on, then USB: red.
    Release the stop: green. +5V reads 4.9 to 5.1 V. Then USB out first, and the Loaf off.
12. **Trim** each channel for its sensor, with [Setting offset and
    gain](../README.md#setting-offset-and-gain), in the Loaf and with all sensors connected. Before you
    connect one, everything off, find its plus and minus with its datasheet: plus to `5V`, minus to `GND`,
    output to its `CH`. Then switch on, and `5V` still reads 4 V or more, or the sensors take too much.
    `1,1,1,1,1,1,1` and `2,2` print all six, 16 lines each, CH0 first.
    - To apply Vlow and Vhigh from the second supply: everything off, minus to J8 `GND`, plus to the
      channel, and tighten both before you switch on. Above 5 V, look twice that the plus is on `CH`, and
      set it back to 0 V before you move it.

**A board that passes this page is still not ready for** voltages below 0 V or above 10 V: the clamps are
there for a mistake and are not tested here. Also not tested: a short on a `5V` terminal, the FFT, J1, INT,
SYNC, the bus (the sketch answers nothing on it) and the watchdog.

## Results

| What (step first) | Expected | Read | Date |
| --- | --- | --- | --- |
| Board number, sketch commit, instruments | | | |
| 2: `5V` to GND / `CH0` to `CH5` to GND | 1.4 to 1.9 kΩ / 43 to 45 kΩ | | |
| 4: +5V comes, reads, goes | 7.1 to 8.1 V, 4.9 to 5.1 V, 6.1 to 7.4 V | | |
| 5: CH0 to CH5 at 0 / 2.5 / 4.5 V | under 0.05 / 2.4 to 2.6 / 4.3 to 4.7 V | | |
| 6: `5V` with 22 Ω | 4.3 to 5.0 V | | |
| 7: gap between the Nano and U7 | more than 0 mm | | |
| 8: peak on +5V | under 5.5 V | | |
| 9: counts at 0 V / 2.5 V, CH0 to CH5 | 0 to 10 / 512 ± 25 at 5.00 V | | |
| 10 and 11: as written | yes | | |
