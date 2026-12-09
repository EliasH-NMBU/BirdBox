#pragma once

// ---- Pins (ESP32 DevKit) -----------------------------------------------------------------
// Everything is on one side of the board: the side with EN, VP, VN, D34 ... D13, GND and VIN.
// GPIO 34 and 35 are input-only, so they take the two signals coming *in* (echo, DFPlayer TX).
// Avoided on this side: VP/VN (GPIO 36/39, input glitches when the ADC or radio powers up),
// GPIO 12 (a boot strapping pin: pulled high at boot it stops the board from starting)
// and GPIO 14 (toggles during boot).
constexpr int PIN_ECHO = 34;        // HC-SR04 Echo, through the 1k/2k voltage divider (5 V -> 3.3 V)
constexpr int PIN_DF_RX = 35;       // ESP32 receives   <- DFPlayer TX
constexpr int PIN_BUSY = 32;        // DFPlayer BUSY: LOW while a track is playing
constexpr int PIN_TRIG = 33;        // HC-SR04 Trig (3.3 V is enough to trigger it)
constexpr int PIN_DF_TX = 25;       // ESP32 transmits  -> 1 kOhm -> DFPlayer RX

// ---- Behaviour -----------------------------------------------------------------------------
constexpr int TRIGGER_DISTANCE_CM = 150;      // someone closer than this starts a song
constexpr int TRIGGER_CONFIRMATIONS = 2;      // consecutive close readings needed (filters noise)
constexpr unsigned long MEASURE_INTERVAL_MS = 100;
constexpr unsigned long COOLDOWN_MS = 45000;  // quiet time after a song ends
constexpr unsigned long MAX_SONG_MS = 60000;  // safety stop if BUSY never goes high again

constexpr int VOLUME = 20;                    // DFPlayer volume, 0-30
constexpr int TRACK_COUNT_FALLBACK = 10;      // used if the DFPlayer can't report the file count
