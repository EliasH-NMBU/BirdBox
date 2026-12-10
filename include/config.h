#pragma once

// ---- Pins (Arduino Uno) -----------------------------------------------------------------
// D0/D1 are reserved for the USB serial connection to the computer, so the DFPlayer link
// uses SoftwareSerial on D2/D3 instead of a second hardware port.
constexpr int PIN_DF_RX = 2;        // Uno receives   <- DFPlayer TX
constexpr int PIN_DF_TX = 3;        // Uno transmits  -> 1 kOhm -> DFPlayer RX
constexpr int PIN_BUSY = 4;         // DFPlayer BUSY: LOW while a track is playing
constexpr int PIN_TRIG = 5;         // HC-SR04 Trig
constexpr int PIN_ECHO = 6;         // HC-SR04 Echo: no divider needed, the Uno's logic is 5 V already

// ---- Behaviour -----------------------------------------------------------------------------
constexpr int TRIGGER_DISTANCE_CM = 20;       // someone closer than this starts a song
constexpr int TRIGGER_CONFIRMATIONS = 2;      // consecutive close readings needed (filters noise)
constexpr unsigned long MEASURE_INTERVAL_MS = 100;
constexpr unsigned long COOLDOWN_MS = 3000;   // quiet time after a song ends
constexpr unsigned long MAX_SONG_MS = 60000;  // safety stop if BUSY never goes high again

constexpr int VOLUME = 20;                    // DFPlayer volume, 0-30
constexpr int TRACK_COUNT_FALLBACK = 27;      // used if the DFPlayer can't report the file count
