# Battery life estimate

Calculated, not measured. The numbers come from [`power_budget.py`](power_budget.py), which lists the source of every value.

<!-- tables -->
| Mode | At 3.3 V | From the battery | Full charge lasts |
|---|---:|---:|---:|
| Awake | 28.31 mA | 28.06 mA | 15 hours |
| Drowsy or just asleep (dimmed) | 24.57 mA | 24.35 mA | 17 hours |
| Light sleep | 0.18 mA | 0.18 mA | 96 days |
| Deep sleep | 0.06 mA | 0.06 mA | 293 days |

| How it is used | Average | Estimated life | If the red power LED stays lit |
|---|---:|---:|---:|
| Never sleeps (`power.enabled = false`) | 28.06 mA | 15 hours | 14 hours |
| Played with all day: 4 h awake | 5.24 mA | 3 days | 63 hours |
| On a desk: 20 short visits a day | 1.19 mA | 15 days | 7 days |
| Forgotten in a drawer | 0.06 mA | 293 days | 11 days |
<!-- /tables -->

## Assumptions

- 500 mAh cell, 85% of it usable, 3.7 V on average, 90% regulator efficiency.
- CPU at 80 MHz with the radio off. 30% of the pixels lit, which is what the neutral face uses.
- A short visit is 2 minutes awake, 1 minute dimmed and 10 minutes of light sleep.

## What could make this wrong

- **The red power LED.** Many SuperMini boards have one that software cannot turn off. If yours stays lit from the battery, it uses more than everything else during sleep. Some builders remove it.
- **The display module.** Its own regulator may draw current while the screen is off.
- **Sleep current.** The 43 µA for a SuperMini in deep sleep is somebody else's published measurement.
- **Ageing.** Over months, a LiPo cell also loses charge by itself, so "293 days" means "longer than you will leave it".

If you have a current meter, the [PowerManagement example](../examples/PowerManagement/PowerManagement.ino) steps through the sleep modes. Please share what you measure.

## Charging

At 250 mA, a 500 mAh cell takes roughly 2.5 to 3 hours. The charger has a fixed 6 hour limit. If the pet draws a lot while it charges, charging slows down, because both share the USB input.
