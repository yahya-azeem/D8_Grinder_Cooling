# D9 Test Record — CoolFlow Shell (Team J)

Two tested iterations, three modeled cases each. Every value is the predicted
number of consecutive grinding cycles before the thermal cutout, compared with
the D6 target of **10 cycles**.

## Setup

| Item | Value |
| --- | --- |
| Grinder | Stock ECS 1210 grinder, 150 W motor, 20 s per cycle |
| CAD | OnShape `ECS1210_A`, exported as `ECS1210_A.stl` (42,992 triangles, watertight) |
| Free air volume | 420 cm³ (shell cavity 535.8 − internals 115.8) |
| Fan input | rated LPM from the datasheet |
| Baseline | 5 cycles measured on the stock shell (D6 test) |
| Code | `D8_Grinder_Cooling.ino`, Arduino UNO Q (`arduino:zephyr:unoq`) |
| Output | Serial Monitor, 115200 baud |

## Iteration 1 — stock vents replaced by 25 / 40 cm²

| Case | Vent area | Fan | Air changes | tau | Cooling factor | Predicted cycles | Result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 Stock baseline | 0 cm² | none | 0.00 /min | 1161 s | 1.00× | **5** | FAIL |
| 2 | 25 cm² | 65 LPM | 6.74 /min | 312 s | 3.72× | **7** | FAIL |
| 3 | 40 cm² | 95 LPM | 10.10 /min | 229 s | 5.07× | **11** | PASS |

**Explanation.** Case 2 adds airflow but not enough: the shell still reaches the
55 K cutout during cycle 8, so only 7 cycles complete. Case 3 reaches
10.1 air changes per minute and a 229 s time constant, which is enough to stay
under the limit until cycle 12; 11 cycles complete and D6 is met.

## Iteration 2 — more vent area and a stronger fan

| Case | Vent area | Fan | Air changes | tau | Cooling factor | Predicted cycles | Result |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 Stock baseline | 0 cm² | none | 0.00 /min | 1161 s | 1.00× | **5** | FAIL |
| 2 | 45 cm² | 100 LPM | 10.83 /min | 216 s | 5.37× | **13** | PASS |
| 3 | 40 cm² | 110 LPM | 11.24 /min | 210 s | 5.54× | **15** | PASS |

**Explanation.** Increasing the fan from 95 to 110 LPM raises air changes to
11.24/min and shortens tau to 210 s. The extra cooling moves the trip point from
cycle 12 to cycle 16, so 15 cycles complete — a 5-cycle margin over D6. Adding
vent area instead (45 cm², 100 LPM) gives 13 cycles, which shows the fan has the
larger effect for the same effort.

## Summary against the D6 requirement

| Run | Value | Target | Verdict |
| --- | --- | --- | --- |
| Stock baseline | 5 cycles | 10 cycles | FAIL |
| Iteration 1 (best) | 11 cycles | 10 cycles | PASS |
| Iteration 2 (best) | 15 cycles | 10 cycles | PASS |

## Verification performed

```bash
make test    # 126 model checks + 18 sketch checks
make sim     # reproduces the Serial Monitor report
make compile # arduino:zephyr:unoq build
```

- 126 unit checks on the thermal model, report text and edge cases.
- 18 checks that run the real `.ino` against a stubbed serial port.
- UNO Q compile: 91,184 bytes flash (11%), 37,096 bytes RAM (14%).

## Limitations

- Values are **modeled** from CAD and the fan datasheet, not measured on the
  physical grinder. Real trials replace them once the shell is printed.
- 420 cm³ is derived from the exported STL; if OnShape reports a different
  enclosed volume, change it in `TestCases.h`.
- `kFanUtilisation = 0.032` is calibrated to this shell so datasheet LPM values
  stay usable; it should be re-checked against the first real trial.
