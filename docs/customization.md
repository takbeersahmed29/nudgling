# Customization

Most changes are one line in [`config.h`](../examples/NudglingPet/config.h).

## Eyes

```cpp
c.eyes.width = 30;     // pixels
c.eyes.height = 44;
c.eyes.spacing = 18;
c.eyes.radius = 15;
c.eyes.speed = 0.8f;   // calmer
```

Try values in the simulator's *Eyes* tab first. Expressions are relative to these numbers, so they all still work. Impossible values are corrected automatically.

## Personality

Pick one with `personalities::grumpy()`, or type `be grumpy` in the console to try it. To change one detail:

```cpp
c.personality = personalities::shy();
c.personality.react(Event::Tap) = {&expressions::kHappy, 2000, nullptr, 0, 2, 0};
```

The fields are: first face, milliseconds, second face, milliseconds, priority, cooldown. A reaction interrupts others of the same or lower priority. An empty `Reaction()` ignores the event.

[CustomPersonality](../examples/CustomPersonality/CustomPersonality.ino) builds a whole character. A personality also sets how often the pet glances around, what it does when bored, how patient it is and when it gets tired.

## Faces

Design one in the simulator's *Face maker*, copy the code, and use it like a built-in face. [CustomExpression](../examples/CustomExpression/CustomExpression.ino) shows two ways, and the [eye engine guide](eye-engine.md#expressions) explains the numbers.

## Tune the motion

Type `stream` to print the signal, and watch it in the Arduino Serial Plotter.

| It does this | Change |
|---|---|
| Gets dizzy too easily | Raise `motion.shakeG` (0.75) or `motion.shakeReversals` (4) |
| Ignores gentle shakes | Lower `motion.shakeG` |
| Reacts to being picked up when you bump the desk | Raise `motion.pickupMs` (180) |
| Two taps count as separate | Raise `motion.doubleTapGapMs` (320) |
| Misses or invents taps | `tapG` (1.1): lower is more sensitive |
| Wakes by itself | Raise `wakeG` (0.10) |

The defaults were chosen without real recordings. If you find better ones, please tell us.

## Sleep

```cpp
c.personality.drowsyAfterMs = 3 * 60 * 1000;
c.personality.sleepAfterMs = 5 * 60 * 1000;
c.power.displayOffAfterMs = 60 * 1000;
c.power.allowDeepSleep = false;
c.power.enabled = false;   // never sleep
```

By default, `requireWakeTest` keeps the pet out of light and deep sleep until `waketest` has passed. [Why](architecture.md#when-sleep-is-allowed).

## Leave things out

Add `-DNUDGLING_NO_LOG` or `-DNUDGLING_NO_CONSOLE` to the build flags. If you only need the eyes, include `NudglingCore.h` instead of `Nudgling.h`.

## Another board or sensor

Any ESP32 supported by the Arduino core should work if you change the pins; only the C3 is built in CI. For deep sleep, INT1 needs a pin that can wake that chip, and the firmware warns you if it cannot. For another accelerometer, pass its readings in g to `pet.onAccel()`. If it has no tap detection, set `motion.softwareTap = true`.
