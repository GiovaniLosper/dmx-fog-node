# DMX Fog Node

An ESP32 that runs a DMX fog or haze machine from a phone: timed bursts, repeating bursts and fan
speed, with a physical arm switch and automatic disarm if the connection drops.

> **Status: prototype. Compiles for ESP32, but not yet tested on real hardware.** The control logic is unit
> tested on a computer and the page runs as a browser simulation.

![Control page in demo mode](docs/armed.png)

**[Read the walkthrough](docs/WALKTHROUGH.md)** for wiring, setup, testing and safety.

- Try the simulation: open `web/index.html` in a browser.
- Run the logic tests: `./run_tests.sh`

## Credits

Built with Claude (Anthropic) using Claude Code.
