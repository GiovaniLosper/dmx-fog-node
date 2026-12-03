# DMX Fog Node: walkthrough

> **Prototype.** Compiles for ESP32, but not yet tested on real hardware. Bench test it fully before it goes
> anywhere near a set.

## 1. What it does

```
phone -> Wi-Fi -> ESP32 -> isolated RS-485 -> DMX cable -> fog / haze machine
                    ^
              physical arm switch
```

- Single or repeating fog bursts, capped at 10 s with at least 5 s rest.
- Haze fan speed on a second channel.
- One controlling device at a time. Any device on the network can press **STOP**.

## 2. Try it without hardware

Open `web/index.html` in a browser. Tick the simulated arm switch, select **Take control and arm**,
then **Fire burst**. Untick the switch and the node disarms. Ticking it again does not re-arm.

![Narrow screen](mobile.png)

## 3. Parts

- ESP32 DevKit board
- **Isolated** 3.3 V RS-485 transceiver module
- XLR socket and DMX cable to suit your machine, plus a 120 ohm terminator
- Maintained on/off arm switch or key switch
- Hardwired emergency stop for the machine's power

## 4. Wiring

| From | To |
|---|---|
| ESP32 GPIO17 | RS-485 module DI (may be labelled TXD) |
| ESP32 3V3 and GND | Module logic-side VCC and GND |
| Module DE and RE (if present) | 3V3, so it always transmits |
| Module A (D+) | XLR pin 3 |
| Module B (D-) | XLR pin 2 |
| Module isolated ground | XLR pin 1 |
| ESP32 GPIO27 | Arm switch, other side to GND |

Module makers do not label A and B consistently. If the machine ignores the signal, check the data
sheet. Fit the terminator across pins 2 and 3 at the far end of the cable.

The switch reads **closed = armed**, so a broken wire reads as safe.

## 5. Load the firmware

Compile checked on 3 December 2026 with arduino-cli 1.6.0, esp32 core 4.0.0, board **ESP32 Dev Module**.

1. Install the Arduino IDE and the **esp32** boards package by Espressif.
2. In `firmware/fog_node/`, copy `secrets.example.h` to `secrets.h` and set a password. The build
   fails until you change it.
3. Open `fog_node.ino`, choose **ESP32 Dev Module** and upload.
4. Set the machine's DMX address so fog is channel 1 and fan is channel 2, or change `FOG_CHANNEL`
   and `FAN_CHANNEL`. Check the machine's channel chart.
5. Join the `FogNode` Wi-Fi and browse to `http://192.168.4.1`.

## 6. When it disarms

| Event | Result |
|---|---|
| Power-on or reboot | Starts disarmed |
| Arm switch opens | Disarms, all channels zero |
| No heartbeat from the controlling page for 2 s | Disarms |
| **STOP** on any device | Disarms |
| Program loop hangs | Watchdog reboots into the disarmed state |

Nothing re-arms by itself. Phones pause pages when locked, which also disarms.

## 7. Safety

- Software is **not** an emergency stop. Fit a hardwired stop that cuts the machine's power without
  relying on the ESP32. Have mains wiring done by a qualified electrician, with earth leakage
  protection.
- Set the machine to switch **off when DMX is lost**. If the ESP32 stops sending, the machine's own
  setting decides what happens.
- Follow your production's rules for atmospherics: ventilation, smoke detector arrangements and
  warnings to cast and crew.
- Check radio use with the pyrotechnic supervisor and armourer before using Wi-Fi on set.
- This project is for fog and haze. Do not use it to fire detonators, squibs or any pyrotechnic.

## 8. Bench test before use

Do these with a DMX tester or a dimmer and lamp, then repeat with the machine.

- [ ] Powers up with all channels at zero
- [ ] Cannot arm with the switch open or the switch wire disconnected
- [ ] Opening the switch during a burst zeroes the output
- [ ] Turning off the phone's Wi-Fi during a burst zeroes the output within about 2 s
- [ ] Power cycling the ESP32 during a burst leaves the machine off
- [ ] Unplugging the DMX cable during a burst leaves the machine off
- [ ] The hardwired stop kills the machine with the ESP32 still running

## 9. How the code is laid out

| File | Purpose |
|---|---|
| `firmware/fog_node/link.h` | Arming, single controller, heartbeat timeout |
| `firmware/fog_node/fog.h` | Burst timing limits and the DMX frame |
| `firmware/fog_node/fog_node.ino` | Pins, DMX output, Wi-Fi and web API |
| `web/index.html` | Control page and browser simulation |
| `tools/embed.py` | Rebuilds `page.h` after editing the page |
| `tests/test.cpp` | Tests for arming, burst limits and DMX output |

The simulation is a separate JavaScript copy of the rules, so it does not prove the firmware works.

## 10. Limitations

- No RDM, and only two channels are used.
- A slow or misbehaving Wi-Fi client could delay the loop and make DMX stutter.
- The Wi-Fi password is the only access control, and traffic is plain HTTP.
