# BirdBox

A small box that plays a random bird song when someone walks up to it. An Arduino Uno watches
an HC-SR04 ultrasonic distance sensor; when someone comes closer than 20 cm, a DFPlayer Mini
plays a random MP3 from its microSD card into a powered speaker. After each song the box stays
quiet for 3 s, so it doesn't chirp nonstop at someone standing in front of it.

This project originally ran on an ESP32. It moved to an Uno after a cheap 12 V→5 V buck
converter module repeatedly failed (no reverse-polarity or short-circuit protection at all) and
took an ESP32 and a DFPlayer with it along the way. The Uno's barrel jack accepts 7–12 V
directly and has its own onboard regulator (with reverse-polarity protection on most boards),
so the external buck converter is no longer needed.

## Parts

| Part | Notes |
|---|---|
| Arduino Uno (or compatible) | the brain |
| HC-SR04 ultrasonic sensor | 5 V; range about 2 cm – 4 m, ~15° cone |
| DFPlayer Mini MP3 module | plays MP3s from microSD |
| microSD card | FAT32, 32 GB or smaller |
| Würth speaker 0837900150 | 5 W, built-in Li-ion battery (3.7 V, 2000 mAh), aux in, 5 V / 0.5 A input |
| PJ-392A 3.5 mm panel-mount jack | aux connection from the DFPlayer to the speaker |
| 12 V DC power supply | feeds the Uno's barrel jack directly; no buck converter needed |
| Resistor: 1 kΩ | DFPlayer RX series resistor |
| Capacitor: 100–470 µF electrolytic | across the DFPlayer's 5 V and GND, against hiss and clicks |

## Wiring

Everything shares one ground. The speaker is charged separately (its own charger, on its own
schedule) and never draws power from the Uno — it only receives the aux audio signal and ground.
See [Power](#power) for why.

```
12 V supply ─► Uno barrel jack (DC-IN) ── Uno 5V pin ─┬─► DFPlayer VCC (pin 1)
                                                       └─► HC-SR04 VCC
```

| From | To | Notes |
|---|---|---|
| HC-SR04 Echo | Uno D6 | direct connection — the Uno's logic is 5 V already, no divider needed |
| DFPlayer TX (pin 3) | Uno D2 | SoftwareSerial RX |
| DFPlayer BUSY (pin 16) | Uno D4 | LOW while playing |
| HC-SR04 Trig | Uno D5 | |
| DFPlayer RX (pin 2) | Uno D3 **through 1 kΩ** | SoftwareSerial TX |
| DFPlayer DAC_L (pin 5) | jack tip | line-level audio |
| DFPlayer DAC_R (pin 4) | jack ring | |
| DFPlayer GND (pin 7) | jack sleeve | |

### Uno pins

D0 and D1 are reserved for the USB serial connection to the computer — leave them unconnected.
Everything else (D2–D6 here) is general purpose. Use the Uno's **5V** pin for the DFPlayer and
HC-SR04, not **VIN** — VIN is just the raw 12 V passthrough from the barrel jack, the same trap
that caused problems on the old ESP32 wiring.

```
   D0/D1   not used: reserved for USB serial
   D2  ◄── DFPlayer TX  (SoftwareSerial RX)
   D3  ──► 1 kΩ ──► DFPlayer RX  (SoftwareSerial TX)
   D4  ◄── DFPlayer BUSY
   D5  ──► HC-SR04 Trig
   D6  ◄── HC-SR04 Echo
   5V  ──► DFPlayer VCC, HC-SR04 VCC
   GND ─── shared ground
   VIN     NOT used for power distribution: raw 12 V passthrough, not the regulated rail
```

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

The Uno's onboard regulator is a small linear regulator, not a switching one: at 12 V in and 5 V
out, it dissipates the dropped 7 V as heat, proportional to current. Keep its load light and it
stays barely warm — which is why the speaker's charging current is kept off this rail entirely.

| Load | Typical current |
|---|---|
| Uno (ATmega328P) | 20–50 mA |
| DFPlayer (DAC output only, its amplifier unused) | 20–40 mA |
| HC-SR04 | 15 mA |
| **Total** | **about 60–105 mA** |

That's well within what the onboard regulator can handle without a heatsink. The speaker runs on
its own battery and is charged separately (its own charger, on its own schedule) — it only
receives the aux audio signal and ground from the DFPlayer, no power from the Uno at all.

Battery speakers often switch themselves off after some minutes without sound. Check whether this
one does before mounting it. If it does, a song may need a short silent lead-in to wake it.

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
pio run -t upload        # build and flash the Uno
pio device monitor       # see distances, triggers and songs at 115200 baud
```

Unlike the ESP32, the Uno's auto-reset circuit reliably puts it into upload mode on its own —
no BOOT-button dance needed.

## Settings

Everything you'd want to tune is in [include/config.h](include/config.h):

| Setting | Default | Meaning |
|---|---|---|
| `TRIGGER_DISTANCE_CM` | 20 | someone closer than this starts a song |
| `TRIGGER_CONFIRMATIONS` | 2 | close readings in a row needed, so one stray echo can't trigger it |
| `COOLDOWN_MS` | 3000 | quiet time after a song |
| `VOLUME` | 20 | DFPlayer volume, 0–30 |
| `TRACK_COUNT_FALLBACK` | 27 | number of songs, used if the DFPlayer can't report how many there are |

## How it works

Every 100 ms the Uno takes the median of three distance readings. Two close readings in a row
start a random song, never the same one twice in a row. The DFPlayer's BUSY pin tells the Uno
when the song has ended; then the cooldown starts. A song that hasn't ended after 60 s is stopped.

## License

The code is under the MIT license ([LICENSE](LICENSE)). Bird recordings are not included; each
has its own license (see [sounds/README.md](sounds/README.md)).
