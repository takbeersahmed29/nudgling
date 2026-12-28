# Battery life and voltage estimates

> [!NOTE]
> **All of this is calculated. Nothing on this page was measured.** The numbers come from [`power_budget.py`](power_budget.py), which marks the source of every value: datasheet, published figure, or assumption.

For a 500 mAh cell. **Plan with the typical column**, and do not be surprised by the pessimistic one.

<!-- tables -->
| How it is used | Version | Pessimistic | **Typical** | Optimistic |
|---|---|---:|---:|---:|
| Always awake | Boost | 5 hours | **9 hours** | 13 hours |
| Always awake | Simple | 6 hours | **14 hours** | 18 hours |
| On a desk, 20 visits a day, sleep not unlocked yet | Boost | 9 hours | **14 hours** | 18 hours |
| On a desk, 20 visits a day, sleep not unlocked yet | Simple | 9 hours | **21 hours** | 27 hours |
| On a desk, 20 visits a day | Boost | 50 hours | **6 days** | 12 days |
| On a desk, 20 visits a day | Simple | 70 hours | **9 days** | 18 days |
| Left alone, asleep | Boost | 3 days | **15 days** | 147 days |
| Left alone, asleep | Simple | 5 days | **28 days** | 296 days |

| Typical case | Board draws | Boost, from the battery | Simple, from the battery |
|---|---:|---:|---:|
| Awake | 28.85 mA | 45.39 mA | 28.88 mA |
| Dimmed | 25.11 mA | 39.51 mA | 25.13 mA |
| Screen off, not asleep | 18.63 mA | 29.33 mA | 18.66 mA |
| Light sleep | 0.69 mA | 1.40 mA | 0.72 mA |
| Deep sleep | 0.57 mA | 1.16 mA | 0.59 mA |

| Battery | Charge left | Simple, 30 mA | Simple, 100 mA | Boost, 100 mA |
|---:|---:|---:|---:|---:|
| 4.2 V | 100% | 3.30 V | 3.30 V | 3.30 V |
| 4.0 V | 80% | 3.30 V | 3.23 V | 3.30 V |
| 3.9 V | 64% | 3.29 V | 3.13 V | 3.30 V |
| 3.8 V | 45% | 3.19 V | 3.03 V | 3.30 V |
| 3.7 V | 18% | 3.09 V | 2.93 V ⚠️ | 3.30 V |
| 3.6 V | 8% | 2.99 V ⚠️ | 2.83 V ⚠️ | 3.30 V |
| 3.5 V | 5% | 2.89 V ⚠️ | 2.73 V ⚠️ | 3.30 V |
| 3.3 V | 0% | 2.69 V ⚠️ | 2.53 V ⚠️ | 3.30 V |
| 3.0 V | 0% | 2.39 V ⚠️ | 2.23 V ⚠️ | 3.30 V |

The simple version leaves the ESP32's 3.0 V minimum at about 3.60 V of battery, with roughly 8% of the charge left (6% to 35% across the three cases).

While the pet sleeps, most of the current goes into the red power LED of the SuperMini. Removing it takes the typical desk case from 6 days to 9 days (boost) and 9 days to 13 days (simple).
<!-- /tables -->

⚠️ marks a supply below 3.0 V, the ESP32's minimum. It may keep running there, or restart at random.

## The three cases

| | Pessimistic | Typical | Optimistic |
|---|---|---|---|
| Real capacity of the cell | 70% | 85% | 95% |
| Red power LED on the SuperMini | On, 1.5 mA | On, 0.5 mA | Removed |
| Booster efficiency, awake / asleep | 80% / 50% | 86% / 70% | 90% / 80% |
| Display module while off | 150 µA (own regulator) | 20 µA | 10 µA |
| ESP32 awake | 25 mA | 20 mA | 18 mA |
| Pixels lit | 40% | 30% | 20% |
| Self-discharge | 5% a month | 2% | 1% |

A visit is 2 minutes awake, 1 minute dimmed and 10 minutes of light sleep. The radio is off and the CPU runs at 80 MHz.

## What this means

- **"Sleep not unlocked yet"** is a new pet. It only switches its screen off until the [wake test](../docs/build-guide.md#10-unlock-sleep) has passed. Then charge it every night.
- **The red LED** cannot be switched off by software. On most boards it, or its resistor, can be removed with a soldering iron.
- **The booster costs run time.** It turns 3.7 V into 5 V, and the ESP32 board turns that into 3.3 V. In return, the supply does not sag.
- **Sleep figures are the least certain.** Below a milliamp, small things that no datasheet mentions add up.

With a current meter, the [PowerManagement example](../examples/PowerManagement/PowerManagement.ino) steps through the sleep modes. Please share what you measure.

## Charging

At 250 mA, a 500 mAh cell takes roughly 2.5 to 3 hours. The charger has a fixed limit of 6 hours. If the pet draws a lot while it charges, charging slows down, because both share the USB input.
