#include <cassert>
#include <cstdio>
#include "../firmware/fog_node/fog.h"
#include "../firmware/fog_node/link.h"

int main() {
  Link l;                                          // arming rules
  assert(!l.armed && !l.arm(false, 0, 7) && !l.arm(true, 0, 0));
  assert(l.arm(true, 0, 7) && !l.arm(true, 1, 8));
  assert(!l.beat(8, 100) && l.beat(7, 100));
  l.tick(true, 2100); assert(l.armed);
  l.tick(true, 2101); assert(!l.armed && !l.beat(7, 2102));
  l.arm(true, 3000, 9); l.tick(false, 3001); l.tick(true, 3002); assert(!l.armed);
  l.arm(true, 0xFFFFFF00u, 5); l.tick(true, 0x100u); assert(l.armed);   // millis wrap

  Fog f;                                           // burst limits
  assert(!f.start(0, 0, 0, 50) && !f.start(0, 10001, 0, 50) && !f.start(0, 1000, 0, 101));
  assert(!f.start(0, 3000, 7999, 50));
  assert(f.start(0, 3000, 0, 50));
  f.tick(2999); assert(f.bursting);
  f.tick(3000); assert(!f.bursting && !f.running);
  assert(!f.start(7999, 1000, 0, 50) && f.start(8000, 1000, 0, 50));
  f.stop(8100); assert(!f.start(8200, 1000, 0, 50));

  Fog r;                                           // repeating
  assert(r.start(0, 1000, 6000, 100));
  r.tick(1000); assert(!r.bursting && r.running);
  r.tick(5999); assert(!r.bursting);
  r.tick(6000); assert(r.bursting);

  uint8_t frame[513];                              // DMX output
  r.fan = 40;
  buildFrame(frame, true, r, 1, 2); assert(frame[0] == 0 && frame[1] == 255 && frame[2] == 102);
  buildFrame(frame, false, r, 1, 2); for (int v : frame) assert(v == 0);
  buildFrame(frame, true, r, 0, 513); for (int v : frame) assert(v == 0);
  puts("fog node: all tests passed");
}
