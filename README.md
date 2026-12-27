# Low-Voltage Analog Input Reader (LVAI)

LVAI reads six single-ended analog voltages, 0-10 V, into an Arduino
Nano. Each channel is the same circuit, built around one MCP6004 quad
op-amp, with two trimmers that set the input window (offset and gain),
and the firmware samples the channels in the time domain or runs an FFT.
Three terminals give 5 V to sensors.

**Board:** S, 70 × 100 mm · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_LVAI/)

## Connections

Two-position Phoenix Contact PT 1,5/2-5,0-H screw terminals (1935161, 5 mm)
on the right-hand edge, top to bottom: 0.2-2.5 mm² (26-14 AWG) wire, 5 mm
strip length, rated 17.5 A. In each block pin 2 is the upper terminal and
pin 1 the lower. The silkscreen marks the channel terminals CH0-CH5 and the
supply terminals 5V and GND. The bus socket on this board is J2.

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J3 | CH0 / CH1 | pin 2 CH0 input, pin 1 CH1 input |
| J4 | CH2 / CH3 | pin 2 CH2 input, pin 1 CH3 input |
| J5 | CH4 / CH5 | pin 2 CH4 input, pin 1 CH5 input |
| J6 | 5V / GND | sensor supply: pin 2 5 V (through F1), pin 1 GND |
| J7 | 5V / GND | sensor supply: pin 2 5 V (through F1), pin 1 GND |
| J8 | 5V / GND | sensor supply: pin 2 5 V (through F1), pin 1 GND |
| J1 | 5V BUS, NOT QWIIC (back) | JST SH, 4 pin, bottom edge: pin 1 GND, 2 +5V, 3 I2C_DAT, 4 I2C_CLK |

J1 has the Qwiic plug and pin order, but it is not 3.3 V Qwiic: its supply
pin is +5V, and SDA and SCL are the slot bus lines, untranslated. Do not plug
in a 3.3 V Qwiic module.

The inputs are referenced to the slice's GND, pin 1 of J6-J8.

**Never put 12 V or 24 V on a 5V terminal (J6-J8).** These are outputs, joined to the slice's own +5 V
through F1. A higher voltage there reaches the Nano and the op-amps before F1 trips.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | (E-stop) | E-stop input, LOW = stop, through the buffer U8 |
| D3 | INT | bus INT |
| D4 | SYNC | bus SYNC |
| D5 | LED | WS2812B status LED |
| A3 | CH0_AI | CH0, `CH0(A3)` in the firmware; trimmers RV1 (offset), RV2 (gain) |
| A7 | CH1_AI | CH1, `CH1(A7)`; RV3, RV4 |
| A2 | CH2_AI | CH2, `CH2(A2)`; RV5, RV6 |
| A6 | CH3_AI | CH3, `CH3(A6)`; RV7, RV8 |
| A1 | CH4_AI | CH4, `CH4(A1)`; RV9, RV10 |
| A0 | CH5_AI | CH5, `CH5(A0)`; RV11, RV12 |
| A4 / A5 | I2C_DAT / I2C_CLK | bus I2C |

## Status

- Built: not yet built. The silkscreen title reads
  `BREAD Slice / Low-Voltage Analog / Input Reader / SLC_LVAI / G3 r1 11-2026`.
- Assembly: snap the JLC panel's rails off and sand the edge before soldering
  the hand parts; a break-off tab sits partly in front of D1, and one in front
  of J1's mounting pad next to pin 4, so hold J1 while snapping that rail.
  The hand parts are A1, D1, J2-J8, RV1-RV12 (Bourns 3296W-1-103LF) and U2-U7
  (MCP6004-I/P, in DIP-14 sockets), all on the front.
- Tested: no bench records yet. The first power-up is in [Testing](docs/testing.md). One channel is checked in simulation:
  `python3 hardware/sim/check.py` from the repo root, with `kicad-cli`
  and `ngspice` on PATH and Microchip's MCP6001 model fetched as the
  script's header describes.
- Known issues:
  [#2](https://github.com/feastorg/Slice_LVAI/issues/2) (bipolar inputs,
  for a later revision),
  [#7](https://github.com/feastorg/Slice_LVAI/issues/7) (core v1
  follow-ups: the input parts of build option B and the Nano-to-U7 gap).

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

Firmware: [`firmware/LVAI.ino`](firmware/LVAI.ino). It samples the
enabled channels in the time domain (16 samples) or runs a 64-point FFT
and prints the peak frequency, and joins the bus at I2C address 23, the
default in `slice.yaml`. It answers nothing on the bus yet. Build it with
`pio run` in `firmware/`; `make -C test/host` there runs its host tests, after
`pio pkg install`. It has not run on a board.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U8 keeps
such a sketch from holding the other Slices at run, but this Slice would no longer see a stop.
Do not run example sketches that use pins 2 to 5: D3, D4 and D5 are INT, SYNC and the status LED.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

The sketch reads D2 on every loop pass and before each channel. The board drives no outputs, so a stop is only reported:
the status LED is red while D2 is LOW and green otherwise, and each change
prints `ESTOP,1` (stop) or `ESTOP,0` (released, after 25 ms HIGH) on serial.
The state is also printed once after boot.

Watchdog: a 1 s hardware watchdog resets the Nano if the loop hangs; the longest
loop pass, printing six channels in the time domain, takes 57 ms in simulation. A
reset loses the mode and the channel enables, so the readings stop, with only CH0 enabled,
until they are sent again. After each start the sketch prints an empty line, which
ends a number that the reset cut short, then `RESET,` and the cause, then the
e-stop state. The cause is `watchdog`, `power-on`, `brown-out`, `reset pin` or
`unknown`; behind optiboot, which hides it from the sketch, it is usually `unknown`.
Recovery works with the "New Bootloader" (optiboot) and with no bootloader. With
the old one (ATmegaBOOT) the Nano may keep resetting before it reaches the sketch,
until its power is cycled: I read that in the bootloader's source and have not
tested it.

Wait for each reply before the next serial line, otherwise bytes are lost: the
receive buffer holds 63, and the sketch takes one line per loop pass, which can
last 57 ms.

**A reading of 0 V can also be an unplugged input.** R4 (22 kΩ) pulls an open input
to GND, so it reads like a real 0 V. An input under the channel's offset reads 0
too. If the difference matters, use a sensor whose lowest output is above 0 V, and
set the offset below it.

### What the FFT can show

The sketch samples one channel at 1 kHz for 64 ms, prints its peak frequency, and
goes on to the next enabled channel, from CH0 up. One step of the FFT is 15.6 Hz.
A reading takes about 90 ms per channel, so all six take about 0.53 s.

**Every serial line, valid or not, starts it again at the first enabled channel.** A
controller that sends one more often than about every 90 ms never gets a reading, and
one that sends every 0.5 s never gets the sixth. Send `2,3` once and only read
after that.

| Input frequency | What is printed, in simulation |
| --- | --- |
| under 25 Hz | not usable: less than two steps |
| 25 to 40 Hz | within 3 Hz |
| 40 to 480 Hz | within 2.2 Hz for one clean tone. The filter in front of the ADC leaves 71 % of its amplitude at 159 Hz and 31 % at 480 Hz |
| above 500 Hz | folds back: 600 Hz reads as 400 Hz, 950 Hz as 50 Hz |

The filter is too gentle to keep the folded tones out: it leaves 26 % at 600 Hz and
16 % at 1 kHz. If the signal can hold such frequencies, filter it before the input.
A constant input prints `nan`, and noise without a tone prints a number that means
nothing.

### How a channel works

1. **Input divider and protection.** R2 and R4 (22 kΩ each) halve the
   terminal voltage; two BAS416 low-leakage diodes, to 5 V and to GND,
   limit the divided node in a fault (see Protection below).
2. **Offset.** A 10 kΩ trimmer sets a reference voltage, Voff (0-5 V),
   buffered by a follower.
3. **Difference stage.** With R3 = R5 = 10 kΩ it outputs Vin - Voff.
4. **Gain.** A non-inverting stage whose 10 kΩ trimmer sets
   G = 10 kΩ / R(wiper to GND), from 1 upwards.
5. **Low-pass filter.** 1 kΩ and 1 µF X7R (±10 %), fc = 1 / (2π · 1 kΩ ·
   1 µF) = 159 Hz nominal, buffered by a follower into the Nano's ADC.

The voltage at the Nano pin is G · (Vin - Voff). The op-amps stop just short of
the rails: about 1 mV to 4.98 V in simulation, 25 mV from each rail at most by the
MCP6004's datasheet. So a channel stops at about 1018 counts and never reaches
1023. At G = 1 a channel reads a window of input almost 5 V wide, from Voff; a
higher gain narrows the window.

### Inputs

- **Range:** 0-10 V, unipolar, referenced to the slice's GND (pin 1 of
  J6-J8). Bipolar inputs are planned for a later revision, see
  [#2](https://github.com/feastorg/Slice_LVAI/issues/2).
- **Input impedance:** 44 kΩ (R2 + R4).
- **Protection:** R2 limits the fault current. With +24 V on a terminal,
  D2 (BAS416 to 5 V) holds the divided node at about 5.75 V, 5.9 V at the
  BAS416's maximum forward voltage: inside the MCP6004's VDD + 1.0 V
  absolute maximum (Microchip DS20001733L), with 0.1 V to spare at that
  forward voltage and less in the cold. R2 then carries
  (24 - 5.75) / 22 kΩ = 0.83 mA. With -24 V the op-amp's own input diode
  conducts before D3 does and carries most of the current, 1.06 of
  1.08 mA in simulation, inside the MCP6004's ±2 mA input current limit.
  The clamps leak at most 5 nA (BAS416, 75 V, 25 °C), about 0.06 mV
  across the 11 kΩ source resistance of the divider. The clamps are
  revisited with the bipolar input (#2).

### Setting offset and gain

Each channel has two multi-turn trimmers, side by side: OFFSET on the left, GAIN on
the right. The channel number stands to the left of each pair. CH0, CH2 and CH4 are
the column nearer the input terminals; CH1, CH3 and CH5 are the column nearer the bus.

- **Offset** sets Voff = 5 V · R(wiper to GND) / 10 kΩ, the input voltage
  that reads as 0. Clockwise lowers Voff, so the reading goes up.
- **Gain** sets G = 10 kΩ / R(wiper to GND). The wiper at the top end
  gives G = 1, at 5 kΩ G = 2, at 1 kΩ G = 10. Clockwise raises G. Keep it away from
  the GND (clockwise) end, where the stage runs open loop.

The trimmers are ±10 % parts, but each works as a ratio, so its tolerance and
most of its ±100 ppm/°C drift cancel. The fixed resistors are 1 % parts: they
can move the scale and the offset by up to 2 % each, which the steps below
trim out. At G = 1 the window is therefore 4.9-5.1 V wide.

One channel shows a window of at most about 4.8 V with these steps. For a 0-5 V sensor
skip them: GAIN fully counter-clockwise, OFFSET fully clockwise. It then reads 0 to about
4.97 V. A 0-10 V signal does not fit in one channel: put it on two, one set for each half,
or divide it before the terminal.

To set a channel for an input window from Vlow to Vhigh:

1. Turn GAIN fully counter-clockwise (G = 1).
2. Apply Vlow. Turn OFFSET until the channel reads about 20 counts.
3. Apply Vhigh. Turn GAIN until the channel reads about 1000 counts.
4. The gain also multiplies the 20 counts at Vlow, so repeat steps 2 and 3 until both
   readings hold.
5. Check that an input halfway between lands near 510.

Do not trim to 0 or 1023: a channel that has run into its end reads the same for any
input beyond it. If Vlow is under 0.1 V, turn OFFSET fully clockwise in step 2
instead: 0 V then reads about 0.

The readings follow the slice's 5 V rail, which is the ADC's reference. **Trim with all sensors connected
and powered, on the supply the slice will use:** 300 mA more on J6-J8 lowers the rail by about 0.6 %
(AP63205 datasheet, Figure 6), and readings then rise by 6 counts at a 5 V input and 12 counts at 10 V.
Trim again after you add or remove a sensor.

### Accuracy

After trimming, expect a reading within about ±2 % of the window for a 0-5 V input, and ±3 % for a window
that ends at 10 V, over ±25 °C. This is a calculated worst case at G = 1, not measured:

| Source | 0-5 V window | 5-10 V window |
| --- | --- | --- |
| 5 V rail, ±1 % (4.95 to 5.05 V) | ±10 counts | ±20 counts |
| R2-R5 and their like, ±100 ppm/°C each | ±5 counts | ±5 counts |
| MCP6004 common-mode error, 60 dB at least | up to ±3 counts | up to ±3 counts |
| Nano's ADC, typical | ±2 counts | ±2 counts |

One count is 4.9 mV. The rail's error grows with the input voltage, not with the reading, so an offset does
not reduce it, and a gain above 1 multiplies the first three rows. If ±2 % is too much, compare with a
meter at the terminal, at the temperature and sensor load of the measurement.

### Sensor supply

J6, J7 and J8 give 5 V (pin 2) and GND (pin 1) for sensors. The three
outputs share F1, a resettable fuse (Bourns MF-MSMF030): 300 mA in total
(hold current at 23 °C, 200 mA at 60 °C); it trips by 600 mA and resets once
the fault is removed. The fuse adds up to 3 Ω in series, so expect up to
0.9 V less than 5 V at the full 300 mA. The outputs are fed from the slice's
5 V directly, not through the channels' trimmers. A short on one of them pulls the slice's
+5 V down until F1 trips, so the Nano resets.
