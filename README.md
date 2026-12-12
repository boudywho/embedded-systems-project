# Reaction Time and Sequence Memory Game (PIC18F452)

A 10-level reaction time and sequence memory game built in C for the **PIC18F452** microcontroller (8 MHz) using **mikroC PRO for PIC**, complete with a **Proteus** simulation and demo video.

## Demo

[Watch the demo video](./reaction_memory_game_demo.mp4)

## Files

- `reaction_memory_game.c` — mikroC firmware handling the 10-level game loop, Timer2 1 ms tick ISR, non-blocking debounced inputs, Xorshift16 RNG, and 16×2 LCD UI
- `reaction_memory_game.pdsprj` — Proteus schematic (PIC18F452, 8 MHz crystal, LM016L 16×2 LCD, 3 LEDs, and 4 push buttons with external pull-up resistors)
- `reaction_memory_game_demo.mp4` — demo video of the game running

## Pinout

| Component | PIC18F452 Pin(s) | Notes |
| --- | --- | --- |
| 16×2 LCD (`LM016L`) | `RC0` (`RS`), `RC1` (`EN`), `RD4`–`RD7` (`D4`–`D7`) | 4-bit mode |
| LEDs | `RD0` (Blue), `RD1` (Red), `RD2` (Green) | Active high |
| Push Buttons | `RB1` (Blue), `RB2` (Red), `RB3` (Green), `RB4` (Start / Replay) | Active low, external pull-ups (`RBPU = 1`) |

## How It Works

- **Gameplay:** Press **Start / Replay** (`RB4`) to begin at Level 1. Each level appends one random color (Blue, Red, or Green) and flashes the full sequence (`500 ms` on, `250 ms` off per LED). Repeat the sequence before the timer expires to advance through all **10 levels**. Pressing `RB4` mid-game resets back to idle.
- **Timing & Timeouts:** Timer2 generates a `1 ms` interrupt (`8 MHz` crystal → `2 MHz` instruction clock, 1:4 prescaler, `PR2 = 249`, 1:2 postscaler) tracked atomically via `get_time_ms()`. Per-level time limits scale with sequence length:
  - Levels 1–3: `3.0 s`
  - Levels 4–6: `5.0 s`
  - Levels 7–9: `7.0 s`
  - Level 10: `8.0 s`
- **Input & RNG:** Buttons use `20 ms` software debouncing with non-blocking release detection so holding a button never stalls the timeout check. Each run seeds a 16-bit Xorshift generator from `clock_ms`, `TMR2`, and `PORTB`.
- **LCD Feedback:** Displays the current level, turn prompts, elapsed response time (`X.XX s`) on `Correct!`, `WRONG!`, or `TIME OUT!`, and a win screen after clearing Level 10.

## Running It

1. Open `reaction_memory_game.c` in **mikroC PRO for PIC** configured for **PIC18F452** at **8 MHz** (with the `Lcd` and `Conversions` libraries enabled) and compile to `.hex`.
2. Open `reaction_memory_game.pdsprj` in **Proteus**, load the generated `.hex` file into the PIC18F452, and run the simulation.
