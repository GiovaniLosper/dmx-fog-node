#pragma once
#include <stdint.h>

// Timed fog bursts with a hard length limit and an enforced rest between them.
struct Fog {
  static constexpr uint32_t MAX_BURST_MS = 10000;
  static constexpr uint32_t MIN_REST_MS = 5000;
  bool running = false, bursting = false, rested = true;
  uint8_t level = 0, fan = 0;
  uint32_t burstMs = 0, everyMs = 0, started = 0, ended = 0;

  // everyMs = 0 gives a single burst; otherwise it repeats at that interval.
  bool start(uint32_t now, uint32_t length, uint32_t every, uint8_t percent) {
    if (running || percent > 100 || length == 0 || length > MAX_BURST_MS) return false;
    if (every != 0 && (every < length + MIN_REST_MS || every > 600000)) return false;
    if (!rested && now - ended < MIN_REST_MS) return false;
    running = bursting = true;
    level = percent;
    burstMs = length;
    everyMs = every;
    started = now;
    return true;
  }
  void tick(uint32_t now) {
    if (!rested && now - ended >= MIN_REST_MS) rested = true;
    if (!running) return;
    if (bursting && now - started >= burstMs) {
      bursting = false;
      rested = false;
      ended = now;
      if (everyMs == 0) running = false;
    } else if (!bursting && now - started >= everyMs) {
      bursting = true;
      started = now;
    }
  }
  void stop(uint32_t now) {
    if (bursting) { rested = false; ended = now; }
    running = bursting = false;
    fan = 0;
  }
};

inline uint8_t toDmx(uint8_t percent) { return (percent * 255 + 50) / 100; }

// Fills channels 1..512 (frame[0] is the DMX start code). Disarmed means all zero.
inline void buildFrame(uint8_t (&frame)[513], bool armed, const Fog &fog, int fogChannel, int fanChannel) {
  for (int i = 0; i < 513; i++) frame[i] = 0;
  if (!armed) return;
  if (fog.bursting && fogChannel >= 1 && fogChannel <= 512) frame[fogChannel] = toDmx(fog.level);
  if (fanChannel >= 1 && fanChannel <= 512) frame[fanChannel] = toDmx(fog.fan);
}
