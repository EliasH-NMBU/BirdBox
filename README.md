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
                                   ├─► DFPlayer VCC
                                   ├─► HC-SR04 VCC
                                   └─► speaker 5 V input (optional, see Power)
```

| From | To | Notes |
|---|---|---|
| HC-SR04 Trig | ESP32 GPIO 5 | 3.3 V is enough to trigger it |
| HC-SR04 Echo | ESP32 GPIO 18 **through a divider** | Echo is 1 kΩ to GPIO 18, then 2 kΩ from GPIO 18 to GND. The ESP32 is not 5 V tolerant. |
| DFPlayer TX | ESP32 GPIO 16 (RX2) | |
| DFPlayer RX | ESP32 GPIO 17 (TX2) **through 1 kΩ** | reduces noise and odd behaviour |
| DFPlayer BUSY | ESP32 GPIO 4 | LOW while playing |
| DFPlayer DAC_L | jack tip | line-level audio |
| DFPlayer DAC_R | jack ring | |
| DFPlayer GND | jack sleeve | |

Use the DFPlayer's **DAC_L / DAC_R** pins, not SPK1/SPK2. SPK1/SPK2 come from the DFPlayer's
own 3 W amplifier, made for a bare speaker; the Würth speaker has its own amplifier and expects
line level on its aux input. The pin layout of PJ-392A jacks varies between sellers, so find the
tip, ring and sleeve lugs with a multimeter before soldering.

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
