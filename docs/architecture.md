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
  FAKE[app tests on a simulated board] -.-> hw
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
| `Power` | Decides how deeply to sleep, within what the app permits | Touch registers |
| `Pet` | Connects the above | Know about hardware |
| `NudglingApp` | Connects `Pet` to real parts, and decides whether sleep is safe | Contain behaviour |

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
| Double tap | A second tap within 320 ms, however late the samples arrive. A single tap is therefore reported 320 ms late. |
| Pick up | After 0.9 s of stillness: movement above 0.09 g, or a turn of more than 14°, lasting 180 ms |
| Put down | 0.9 s of stillness after being held |
| Orientation | Gravity above 0.8 g along an axis. Two axes cannot qualify together, so it does not flicker. |

## Sleep

| Mode | Display | CPU | Wakes on |
|---|---|---|---|
| Active | Bright, 40 fps | 80 MHz | |
| Dimmed | Dim, 15 fps | 80 MHz | Any event |
| Screen off | Off | 80 MHz, still sampling | Any event |
| Light sleep | Off | Suspended, memory kept | INT1, or the timer that starts deep sleep |
| Deep sleep | Off | Off, restarts | INT1 |

Before sleeping, the LIS3DH switches to 25 Hz low-power mode, with a high-pass filter that removes gravity. Any movement above 0.10 g sets INT1 high until it is read. After deep sleep, the chip restarts, sees why, and plays the same wake-up reaction. The personality survives in RTC memory.

### When sleep is allowed

Light and deep sleep each need all of these. Otherwise the pet uses *Screen off*, or stays dimmed if it has no sensor or a computer is connected.

1. `power.enabled` and `allowLightSleep` or `allowDeepSleep` are set.
2. The INT1 pin can wake the chip from that kind of sleep. On the C3, only GPIO0 to GPIO5 can end deep sleep.
3. The [wake test](build-guide.md#10-unlock-sleep) has passed on this pin. `requireWakeTest = false` skips this.
4. Just before sleeping: the firmware makes the sensor drive INT1 high and then low, and sees both arrive. The sensor then accepts its wake-up settings, and they read back correctly.
5. Every wake-up source could be set up.

Afterwards, only INT1 counts as movement. The timer leads to deep sleep only if the rules above allow it. If the chip refuses to sleep, or wakes for any other reason, the pet stays awake and tries again after a minute. After three failures in a row it stops trying until it is restarted.

`tests/test_app.cpp` runs the real application and drivers on a simulated board and breaks each of these on purpose.

## Resources

ESP32-C3 build of the full pet: 390 kB of flash (30%) and 18 kB of static RAM (5.5%). Most of that is the Arduino core.
