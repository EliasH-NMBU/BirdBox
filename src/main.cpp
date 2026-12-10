// BirdBox: plays a random bird song when someone comes close.
// HC-SR04 measures distance, a DFPlayer Mini plays MP3s from microSD into a powered speaker.
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

#include "config.h"

namespace {

DFRobotDFPlayerMini player;
SoftwareSerial dfSerial(PIN_DF_RX, PIN_DF_TX);

int trackCount = TRACK_COUNT_FALLBACK;
int lastTrack = 0;
int closeReadings = 0;
bool playing = false;
unsigned long songStartedAt = 0;
unsigned long quietUntil = 0;
unsigned long lastMeasureAt = 0;

// Distance in cm, or -1 when nothing echoes back (out of range or no object).
long readDistanceCm() {
    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    unsigned long echoUs = pulseIn(PIN_ECHO, HIGH, 30000);  // 30 ms ~ 5 m, beyond the sensor's range
    if (echoUs == 0) return -1;
    return static_cast<long>(echoUs / 58);
}

// Median of three readings, so a single stray echo can't trigger a song.
long readDistanceFiltered() {
    long r[3];
    for (long &value : r) {
        value = readDistanceCm();
        delay(15);
    }
    if (r[0] > r[1]) { long t = r[0]; r[0] = r[1]; r[1] = t; }
    if (r[1] > r[2]) { long t = r[1]; r[1] = r[2]; r[2] = t; }
    if (r[0] > r[1]) { long t = r[0]; r[0] = r[1]; r[1] = t; }
    return r[1];
}

int pickTrack() {
    if (trackCount <= 1) return 1;
    int track;
    do {
        track = random(1, trackCount + 1);
    } while (track == lastTrack);  // never the same song twice in a row
    return track;
}

bool busyPinSaysPlaying() { return digitalRead(PIN_BUSY) == LOW; }

void startSong() {
    int track = pickTrack();
    lastTrack = track;
    player.playMp3Folder(track);  // /mp3/0001.mp3, /mp3/0002.mp3, ...
    playing = true;
    songStartedAt = millis();
    Serial.print("Playing track ");
    Serial.println(track);
}

void finishSong() {
    playing = false;
    closeReadings = 0;
    quietUntil = millis() + COOLDOWN_MS;
    Serial.println("Song finished, cooling down");
}

}  // namespace

void setup() {
    Serial.begin(115200);
    pinMode(PIN_TRIG, OUTPUT);
    pinMode(PIN_ECHO, INPUT);
    pinMode(PIN_BUSY, INPUT_PULLUP);
    randomSeed(analogRead(A0));  // A0 is unused here; its floating noise seeds the RNG

    dfSerial.begin(9600);
    delay(1000);  // the DFPlayer needs a moment after power-up to read the SD card
    while (!player.begin(dfSerial)) {
        Serial.println("DFPlayer not found: check wiring and the SD card. Retrying...");
        delay(2000);
    }
    player.volume(VOLUME);

    int files = player.readFileCountsInFolder(0);  // not reliable on every DFPlayer clone
    if (files > 0) trackCount = files;
    Serial.print("BirdBox ready, ");
    Serial.print(trackCount);
    Serial.println(" songs");
}

void loop() {
    unsigned long now = millis();

    if (playing) {
        // BUSY goes LOW shortly after play starts; give it a moment before trusting it.
        bool settled = now - songStartedAt > 500;
        if ((settled && !busyPinSaysPlaying()) || now - songStartedAt > MAX_SONG_MS) {
            if (busyPinSaysPlaying()) player.stop();
            finishSong();
        }
        return;
    }

    if (now < quietUntil || now - lastMeasureAt < MEASURE_INTERVAL_MS) return;
    lastMeasureAt = now;

    long cm = readDistanceFiltered();
    Serial.print("dist=");
    Serial.print(cm);
    Serial.println(" cm");
    bool close = cm > 0 && cm < TRIGGER_DISTANCE_CM;
    closeReadings = close ? closeReadings + 1 : 0;
    if (closeReadings >= TRIGGER_CONFIRMATIONS) startSong();
}
