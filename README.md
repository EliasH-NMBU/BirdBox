# BirdBox

A small box that plays a random bird song when someone walks up to it. An ESP32 watches an
HC-SR04 ultrasonic distance sensor; when someone comes closer than 1.5 m, a DFPlayer Mini
plays a random MP3 from its microSD card into a powered speaker. After each song the box stays
quiet for 45 s, so it doesn't chirp nonstop at someone standing in front of it.

## Parts

| Part | Notes |
|---|---|
| ESP32 DevKit (ESP32-WROOM-32D) | the brain |
| HC-SR04 ultrasonic sensor | 5 V; range about 2 cm – 4 m, ~15° cone |
| DFPlayer Mini MP3 module | plays MP3s from microSD |
| microSD card | FAT32, 32 GB or smaller |
| Würth speaker 0837900150 | 5 W, built-in Li-ion battery (3.7 V, 2000 mAh), aux in, 5 V / 0.5 A input |
| PJ-392A 3.5 mm panel-mount jack | aux connection from the DFPlayer to the speaker |
| Buck converter module (12 V in → 3.3 V / 5 V / 12 V out) | 5 V output limited to **800 mA** |
| 12 V DC power supply | |
| Resistors: 1 kΩ ×2, 2 kΩ ×1 | DFPlayer RX series resistor, HC-SR04 echo divider |
| Capacitor: 100–470 µF electrolytic | across the DFPlayer's 5 V and GND, against hiss and clicks |

## Wiring

Everything shares one ground.

```
12 V supply ─► buck module ── 5 V ─┬─► ESP32 5V (VIN) pin
                                   ├─► DFPlayer VCC (pin 1)
                                   ├─► HC-SR04 VCC
                                   └─► speaker 5 V input (optional, see Power)
```

| From | To | Notes |
|---|---|---|
| ESP32 VIN | buck module 5 V | powers the board |
| ESP32 GND | buck module GND | the shared ground |
| HC-SR04 Echo | ESP32 D34 (GPIO 34) **through a divider** | Echo to 1 kΩ to D34, then 2 kΩ from D34 to GND. The ESP32 is not 5 V tolerant. |
| DFPlayer TX (pin 3) | ESP32 D35 (GPIO 35) | |
| DFPlayer BUSY (pin 16) | ESP32 D32 (GPIO 32) | LOW while playing |
| HC-SR04 Trig | ESP32 D33 (GPIO 33) | 3.3 V is enough to trigger it |
| DFPlayer RX (pin 2) | ESP32 D25 (GPIO 25) **through 1 kΩ** | reduces noise and odd behaviour |
| DFPlayer DAC_L (pin 5) | jack tip | line-level audio |
| DFPlayer DAC_R (pin 4) | jack ring | |
| DFPlayer GND (pin 7) | jack sleeve | |

### ESP32 pins

All connections are on one side of the ESP32 DevKit: the side that starts with EN, VP, VN and
ends with GND and VIN. Pins are used in order from the top. The input-only pins D34 and D35 take
the two signals coming in.

```
   EN
   VP   (GPIO 36)   not used: input-only, can glitch
   VN   (GPIO 39)   not used: input-only, can glitch
   D34  ◄── HC-SR04 Echo (through divider)
   D35  ◄── DFPlayer TX
   D32  ◄── DFPlayer BUSY
   D33  ──► HC-SR04 Trig
   D25  ──► 1 kΩ ──► DFPlayer RX
   D26
   D27
   D14              not used: toggles during boot
   D12              not used: boot strapping pin
   D13
   GND  ─── shared ground
   VIN  ◄── 5 V from the buck module
```

This is the 30-pin DevKit, where VIN and GND are at the bottom of this side. The 38-pin
DevKitC has the same order with a few extra pins: 3V3 above EN, and D2, D3 and CMD between D13
and the last pin, which is labelled 5V instead of VIN. Leave D2, D3 and CMD unconnected, because
the board's flash memory uses them.

### DFPlayer Mini pins

Most DFPlayer boards, including the MP3-TF-16P V3.0 clones, have no pin labels. Look at the side
with the microSD slot and turn the board so the slot is at the bottom (the card goes in from the
bottom edge) and the small parts and the LED are along the top. Pin 1 (VCC) is then top left,
usually a square pad:

```
              ┌─ LED, small parts ───┐
   1  VCC   ──┤ ■                  o ├──  BUSY    16
   2  RX    ──┤ o                  o ├──  USB-    15
   3  TX    ──┤ o   ┌──────────┐   o ├──  USB+    14
   4  DAC_R ──┤ o   │          │   o ├──  ADKEY2  13
   5  DAC_L ──┤ o   │  microSD │   o ├──  ADKEY1  12
   6  SPK1  ──┤ o   │   slot   │   o ├──  IO2     11
   7  GND   ──┤ o   │          │   o ├──  GND     10
   8  SPK2  ──┤ o   └──────────┘   o ├──  IO1      9
              └──────────────────────┘
```

Check the orientation with a multimeter before powering it. In continuity mode, the two GND pins
(7 and 10, second row from the bottom) beep against each other and against the metal shell of the
SD slot. If the beeping pair is in the second row from the top instead, the board is upside down.
Swapping VCC and GND destroys the module.

BirdBox uses pins 1 (VCC), 2 (RX), 3 (TX), 4 (DAC_R), 5 (DAC_L), 7 (GND) and 16 (BUSY).

Use the DFPlayer's **DAC_L / DAC_R** pins, not SPK1/SPK2. SPK1/SPK2 come from the DFPlayer's
own 3 W amplifier, made for a bare speaker; the Würth speaker has its own amplifier and expects
line level on its aux input.

### Finding the jack's lugs

The lug layout of PJ-392A jacks varies between sellers, so find out which lug is which before
soldering. You need a multimeter and any 3.5 mm stereo plug (a headphone or aux cable):

1. Push the plug fully into the jack.
2. Set the multimeter to continuity (the beep mode).
3. Hold one probe on a part of the plug and touch the other to each lug in turn:

   | Part of the plug | Signal | Connect to |
   |---|---|---|
   | Tip, the very end | left | DFPlayer DAC_L (pin 5) |
   | Ring, the band behind the tip | right | DFPlayer DAC_R (pin 4) |
   | Sleeve, the long part nearest the cable | ground | GND |

   On a cable with a plug at both ends, you can probe the *other* plug instead: tip to tip, ring
   to ring, sleeve to sleeve.

4. Mark each lug with a pen.

If a lug beeps against the tip or ring only with the plug *out*, it is a switch contact (used
to detect a plug). Leave it unconnected.

## Power

The buck module's 5 V output is limited to 800 mA.

| Load | Typical current |
|---|---|
| ESP32 (Wi-Fi off, which this firmware never turns on) | 50–80 mA, about 250 mA briefly at boot |
| DFPlayer (DAC output only, its amplifier unused) | 20–40 mA |
| HC-SR04 | 15 mA |
| Speaker 5 V input (charging its battery) | up to 500 mA |
| **Total** | **about 600–650 mA** |

That fits, but leaves little margin. Two ways to get more:

- Run the speaker on its own battery and charge it now and then, or
- Power the speaker from its own USB charger or a second 5 V buck module.

Battery speakers often switch themselves off after some minutes without sound. Check whether this
one does before mounting it. If it does, it needs to stay on external power, and a song may need
a short silent lead-in to wake it.

## SD card

1. Format the card as FAT32.
2. Make a folder called `mp3` at the top level.
3. Put the songs in it as `0001.mp3`, `0002.mp3`, `0003.mp3`, …; a name may continue after the
   four digits (`0001_blackbird.mp3`).
4. Copy the files in order: some DFPlayer clones play by copy order, not by name.

See [sounds/README.md](sounds/README.md) for where to find recordings and their licenses.

## Build and flash

With [PlatformIO](https://platformio.org/) (CLI, or the VS Code extension):

```bash
pio run -t upload        # build and flash the ESP32
pio device monitor       # see distances, triggers and songs at 115200 baud
```

## Settings

Everything you'd want to tune is in [include/config.h](include/config.h):

| Setting | Default | Meaning |
|---|---|---|
| `TRIGGER_DISTANCE_CM` | 150 | someone closer than this starts a song |
| `TRIGGER_CONFIRMATIONS` | 2 | close readings in a row needed, so one stray echo can't trigger it |
| `COOLDOWN_MS` | 45000 | quiet time after a song |
| `VOLUME` | 20 | DFPlayer volume, 0–30 |
| `TRACK_COUNT_FALLBACK` | 10 | number of songs, used if the DFPlayer can't report how many there are |

## How it works

Every 100 ms the ESP32 takes the median of three distance readings. Two close readings in a row
start a random song, never the same one twice in a row. The DFPlayer's BUSY pin tells the ESP32
when the song has ended; then the cooldown starts. A song that hasn't ended after 60 s is stopped.

## License

The code is under the MIT license ([LICENSE](LICENSE)). Bird recordings are not included; each
has its own license (see [sounds/README.md](sounds/README.md)).
