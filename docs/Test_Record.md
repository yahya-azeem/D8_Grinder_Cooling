# D9 Test Record — CoolFlow Shell (Team J)

Two iterations, three cases each. Values are predicted consecutive grinding
cycles before the thermal cutout, against the D6 target of **10 cycles**.

## Setup

| Item | Value |
| --- | --- |
| Grinder | Stock ECS 1210 grinder, 150 W, 20 s per cycle |
| CAD | OnShape `ECS1210_A` → `ECS1210_A.stl` |
| Free air volume | 420 cm³ |
| Vents | 2 × 15 × 15 mm = 4.5 cm² |
| Fan | 30 × 30 mm, 95–145 LPM rated |
| Baseline | 5 cycles (D6 test) |
| Code | `D8_Grinder_Cooling.ino`, Arduino UNO Q |
| Output | Serial Monitor, 115200 baud |

## Iteration 1 — 2 vents, 95 / 120 LPM fan

| Case | Fan | Air changes | tau | Cooling factor | Cycles | Result |
| --- | --- | --- | --- | --- | --- | --- |
| 1 Stock baseline | none | 0.00 /min | 1161 s | 1.00× | **5** | FAIL |
| 2 | 95 LPM | 7.56 /min | 286 s | 4.05× | **8** | FAIL |
| 3 | 120 LPM | 9.46 /min | 241 s | 4.82× | **10** | PASS |

**Why.** The two small vents give little passive flow, so the fan does most of
the work. At 95 LPM the shell still hits 55 K during cycle 9, so 8 cycles
complete. At 120 LPM the time constant drops to 241 s and cycle 11 is the first
to trip — 10 cycles, exactly on target.

## Iteration 2 — stronger 30 mm fan

| Case | Fan | Air changes | tau | Cooling factor | Cycles | Result |
| --- | --- | --- | --- | --- | --- | --- |
| 1 Stock baseline | none | 0.00 /min | 1161 s | 1.00× | **5** | FAIL |
| 2 | 140 LPM | 10.99 /min | 214 s | 5.44× | **13** | PASS |
| 3 | 145 LPM | 11.37 /min | 208 s | 5.59× | **16** | PASS |

**Why.** More fan airflow shortens tau to 214 s and then 208 s. The trip point
moves out to cycle 14 and cycle 17, so 13 and 16 cycles complete — 3 and 6
cycles of margin over D6. Vent area is fixed at 4.5 cm², so the change is the
fan.

## Against D6

| Run | Value | Target | Verdict |
| --- | --- | --- | --- |
| Stock | 5 cycles | 10 | FAIL |
| Iteration 1 best | 10 cycles | 10 | PASS |
| Iteration 2 best | 16 cycles | 10 | PASS |

## Checks run

```bash
make test    # 126 model checks + 18 sketch checks
make sim     # Serial output on a PC
make compile # arduino:zephyr:unoq build
```

UNO Q build: 92,284 bytes flash (11%), 37,452 bytes RAM (14%).

## Limits

- Values are modeled, not measured on hardware yet.
- 420 cm³ comes from the STL; swap it if OnShape reports a different volume.
- Fan ratings assume `kFanUtilisation = 0.032`; re-check on the first real run.
