# Reaction Time and Sequence Memory Game

A ten-level memory game for the **PIC18F452** running at **8 MHz**. Watch the blue, red and green LEDs, then repeat the sequence using the matching buttons. The LCD shows how long it took to enter the full answer.

[Watch the demo](./VID_20261211_221229.mp4) · [View the C source](./Simon%20Memory%20Game.c) · [Open the Proteus project](./Simon%20Memory%20Game.pdsprj)



https://github.com/user-attachments/assets/05f4c5e7-ae2d-417e-8a7c-a5d26da641cc



## How to play

1. At `Simon Memory` / `Press Start`, press and release **Start** (RB4).
2. Watch the LEDs. Each level adds one pseudorandom color to the previous sequence. The same color can appear twice in a row.
3. When the LCD shows `Repeat Sequence` / `Your Turn!`, enter the colors in order. Release each button before pressing the next.
4. A correct answer advances to the next level. A wrong color or a timeout ends the game. The LCD shows the result and elapsed time for about 1.5 seconds.
5. After level 10, the game writes `YOU WIN!` / `All 10 Levels` and immediately returns to the start screen. The win message can be too brief to see.

**Replay** shares RB4 with Start. Press it during your turn to cancel and return to the start screen. A tap entirely during the level introduction, LED playback or result display is ignored. MCLR resets the controller.

## Timing and scoring

The level introduction lasts 1 second. Each LED lights for 500 ms, followed by a 250 ms gap, including after the final flash. The response timer starts after the LCD finishes writing the turn prompt. The limit applies to the **whole sequence**.

| Levels | Colors to enter | LED playback | Response limit |
| --- | ---: | ---: | ---: |
| 1–3 | 1–3 | 0.75–2.25 s | 3 s |
| 4–6 | 4–6 | 3.00–4.50 s | 5 s |
| 7–9 | 7–9 | 5.25–6.75 s | 7 s |
| 10 | 10 | 7.50 s | 8 s |

For example, level 3 takes 2.25 seconds to play back. The player then has 3 seconds to enter all three colors.

- **Clock.** Timer2 uses the 2 MHz instruction clock, a 1:4 prescaler, `PR2 = 249` and a 1:2 postscaler (`T2CON = 0x0D`). The interrupt increments `clock_ms` every 1 ms. Unsigned subtraction handles a counter rollover during a turn.
- **Button handling.** The firmware waits 20 ms and checks the same button again. This delay is included in the displayed time. After a confirmed press, all four buttons must be released before another press can register. Simultaneous presses are checked in the order blue, red, green, then Replay.
- **Deadline.** A correct final press must finish confirmation before the limit. A press in the last 20 ms can cross the deadline during the check. In that case a correct answer times out, while a wrong color can still show `WRONG!` and Replay can still cancel.
- **Display.** The LCD truncates elapsed time to hundredths of a second. The timer measures the complete response, including button confirmation, rather than the time to the first button press.

## Connections

| Component | PIC18F452 pins | Wiring |
| --- | --- | --- |
| Blue, red and green buttons | RB1, RB2, RB3 | Active low, each with a 10 kΩ pull-up and a switch to ground |
| Start / Replay | RB4 | Same active-low wiring |
| Blue, red and green LEDs | RD0, RD1, RD2 | Active high, each with a 330 Ω series resistor |
| 16×2 LCD control | RC0, RC1 | RS and Enable respectively, R/W grounded |
| LCD data | RD4–RD7 | D4–D7 in 4-bit mode |
| Reset | MCLR | Pull-up and reset switch to ground |
| Clock and power | OSC1, OSC2, VDD, VSS | 8 MHz crystal, regulated 5 V and common ground |

## Build and simulation

### Build the original source in mikroC

1. Create a **mikroC PRO for PIC** project for **PIC18F452** at **8.000 MHz**.
2. Add `Simon Memory Game.c` and enable the **Lcd** and **Conversions** libraries.
3. For the external crystal, use **HS** without PLL. Disable the watchdog and low-voltage programming. Build the project to produce a HEX file.

### Run in Proteus

1. Open `Simon Memory Game.pdsprj` and stop the simulation.
2. Open the PIC18F452 properties, browse to the desired HEX under **Program File**, and confirm **8 MHz**. The saved path may point to a different computer.
3. Start the simulation. Check that the LEDs are off and the LCD shows `Press Start`. Start level 1 and leave it unanswered to check for `TIME OUT!` at approximately 3 seconds.

### Simulation build

`MyProject.hex` is a separate simulation build of the original game logic from commit `40676ab`. It uses SDCC 4.2.0 and gputils with a compatibility layer for mikroC register syntax, LCD routines, delays and number formatting. The original C file is unchanged.

In gpsim at 8 MHz, this build completed all ten levels and 55 flashes. Tests also covered incorrect input, held buttons, Replay and all four timeout limits. This build has not been verified in Proteus or on the physical board. Keep the original board firmware for a known working hardware setup.
