# Architecture

```mermaid
flowchart TB
  subgraph hw["Arduino and ESP32 only"]
    LIS[drivers/Lis3dh] & OLED[drivers/OledDisplay] & SLP[drivers/SleepControl]
    APP[app/NudglingApp: loop, console, power]
  end
  subgraph core["src/core: portable C++, no Arduino"]
    MNT[Mounting] --> MOT[Motion] --> PET[Pet]
    PET --> BEH[Behavior] --> EYE[Eyes] --> CAN[Canvas]
    PER[Personality] --> BEH
    EXP[Expression] --> PER & EYE
    BEH --> POW[Power]
  end
  LIS --> APP --> MNT
  CAN --> APP --> OLED
  POW --> APP --> SLP
  TST[unit tests] -.-> core
  WEB[browser simulator] -.-> core
```

| Module | Does | Does not |
|---|---|---|
| `Canvas` | Holds pixels | Know about displays |
| `Expression` | Describes faces as data | Contain code |
| `Eyes` | Morphs, blinks, looks, draws | Decide what to feel |
| `Motion` | Turns samples into events | Know what they mean |
| `Personality` | Says how to feel about events, as data | Keep state |
| `Behavior` | Chooses faces, tracks mood and patience | Read sensors or draw |
| `Power` | Decides how deeply to sleep | Touch registers |
| `Pet` | Connects the above | Know about hardware |
| `NudglingApp` | Connects `Pet` to real parts | Contain behaviour |

## Two rules

**Time is an argument.** Nothing in the core reads a clock. Tests can therefore run ten minutes of pet life in milliseconds, and the simulator can fast-forward.

**Randomness has a seed.** The same seed and input give the same frames, so bugs can be reproduced.

## Mood

```mermaid
stateDiagram-v2
  [*] --> Idle
  Idle --> Reacting: event
  Reacting --> Idle: finished
  Idle --> Drowsy: quiet for 60 s
  Drowsy --> Reacting: event
  Drowsy --> Asleep: quiet for 90 s
  Asleep --> Reacting: event (plays Wake)
```

A reaction shows one face and then, optionally, a second. A new event interrupts it only if its priority is at least as high. Shakes are counted: the third within 12 seconds annoys the sunny personality, and the fifth makes it angry. Being held keeps the pet awake. Being put down does not wake it.

## Motion detection

Samples arrive at 100 Hz. A low-pass filter separates gravity from movement.

| Event | Rule (defaults) |
|---|---|
| Shake | 4 swings above 0.75 g in 900 ms, each opposing the last one. Works along any axis. |
| Tap | The LIS3DH's click engine, sampling at 400 Hz, latches a hit. The detector removes ringing and ignores hits while the pet is being handled. |
| Double tap | A second tap within 320 ms. A single tap is therefore reported 320 ms late. |
| Pick up | After 0.9 s of stillness: movement above 0.09 g, or a turn of more than 14°, lasting 180 ms |
| Put down | 0.9 s of stillness after being held |
| Orientation | Gravity above 0.8 g along an axis. Two axes cannot qualify together, so it does not flicker. |

## Sleep

| Mode | Display | CPU | Wakes on |
|---|---|---|---|
| Active | Bright, 40 fps | 80 MHz | |
| Dimmed | Dim, 15 fps | 80 MHz | Any event |
| Light sleep | Off | Suspended, memory kept | INT1, or the timer that starts deep sleep |
| Deep sleep | Off | Off, restarts | INT1 |

Before sleeping, the LIS3DH switches to 25 Hz low-power mode, with a high-pass filter that removes gravity. Any movement above 0.10 g sets INT1 high until it is read. After deep sleep, the chip restarts, sees why, and plays the same wake-up reaction. The personality survives in RTC memory.

The pet does not sleep if it could not wake again: without a sensor, without an INT1 pin, or, by default, while a computer is connected. If INT1 is on a pin that cannot wake the chip from deep sleep, it uses light sleep only.

## Resources

ESP32-C3 build of the full pet: 379 kB of flash (29%) and 18 kB of static RAM (5.5%). Most of that is the Arduino core.
