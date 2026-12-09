#pragma once

// ---- Pins (ESP32 DevKit / ESP32-WROOM-32D) -----------------------------------------------
constexpr int PIN_TRIG = 5;         // HC-SR04 Trig (3.3 V is enough to trigger it)
constexpr int PIN_ECHO = 18;        // HC-SR04 Echo, through the 1k/2k voltage divider (5 V -> 3.3 V)
constexpr int PIN_DF_RX = 16;       // ESP32 RX2  <- DFPlayer TX
constexpr int PIN_DF_TX = 17;       // ESP32 TX2  -> 1 kOhm -> DFPlayer RX
constexpr int PIN_DF_BUSY = 4;      // DFPlayer BUSY: LOW while a track is playing

// ---- Behaviour -----------------------------------------------------------------------------
constexpr int TRIGGER_DISTANCE_CM = 150;      // someone closer than this starts a song
constexpr int TRIGGER_CONFIRMATIONS = 2;      // consecutive close readings needed (filters noise)
constexpr unsigned long MEASURE_INTERVAL_MS = 100;
constexpr unsigned long COOLDOWN_MS = 45000;  // quiet time after a song ends
constexpr unsigned long MAX_SONG_MS = 60000;  // safety stop if BUSY never goes high again

constexpr int VOLUME = 20;                    // DFPlayer volume, 0-30
constexpr int TRACK_COUNT_FALLBACK = 10;      // used if the DFPlayer can't report the file count
