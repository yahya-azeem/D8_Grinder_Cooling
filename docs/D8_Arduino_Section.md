# D8 Plan — Arduino / Computing Section (paste-ready)

Replacement text for **Section 005, Team J**, for the parts of the D8 Prototyping
Plan that the Arduino work fills in. Everything here matches the code in this
repo and the measured CAD.

---

## 5. Computing component and test plan

**Value and units:** number of consecutive grinding cycles completed before the
motor overheats and shuts down (cycles).

**Source of value:** modeled inputs — CAD geometry from OnShape plus the fan
datasheet. No physical sensor is required for this iteration; the plan allows
modeled inputs.

**Code inputs:**

| Input | Value | Where it came from |
| --- | --- | --- |
| Enclosure air volume | 420 cm³ | `ECS1210_A.stl` exported from OnShape: shell cavity 535.8 cm³ minus motor and inner parts 115.8 cm³ |
| Vent open area | 4.5 cm² | 2 vents, 15 × 15 mm, in the redesigned shell (the stock CAD has 0 cm² of vents) |
| Fan rated airflow | 95, 120, 140, 145 LPM | 30 × 30 mm fan datasheet, converted from CFM (1 CFM = 28.32 LPM) |
| Baseline cycles | 5 cycles | measured D6 baseline on the unmodified grinder |

The stock-shell values (0 cm² vents, no fan, 420 cm³) are used as the model's
reference case.

**Code outputs:** Serial Monitor (115200 baud). For each trial the code prints
the geometry and airflow inputs, air changes per minute, thermal time constant,
cooling factor versus the stock shell, peak temperature rise, the predicted
cycle count, and PASS/FAIL against the D6 target.

**Sample output line:**

```
Predicted Consecutive Cycles: 11
PASS: Meets D6 Target
```

**Conversion:** The code applies a lumped thermal model. Each grinding cycle
adds 1380 J to the motor and shell (150 W × 20 s × 0.46 heat retention), giving
an 11 K rise for a 125 J/K thermal capacity. Between cycles the shell cools for
45 s with time constant `tau = C / h_eff`, where

```
air changes/min = (30 × vent area + fan LPM × 1000 × 0.032) / volume
h_eff [W/K]     = 0.1077 + 0.04347 × air changes/min
cooling factor  = exp(-45 / tau)
```

The thermal cutout is modeled at a 55 K rise above ambient. The predicted number
of cycles is the last cycle completed before that limit is reached, and it is
compared directly to the D6 target of 10. The stock shell is calibrated to the
measured 5-cycle baseline, so the improvement from vents and the fan follows
from the CAD dimensions and fan rating rather than being assumed.

**Trials or cases per iteration:** 3, run twice (two tested iterations)

**Iteration 1**

| Case | Vents | Fan | Predicted cycles | Result |
| --- | --- | --- | --- | --- |
| 1 — stock shell (baseline) | none | none | 5 | FAIL (matches measured baseline) |
| 2 | 2 × 15×15 mm | 95 LPM | 8 | FAIL |
| 3 | 2 × 15×15 mm | 120 LPM | 10 | PASS |

**Iteration 2**

| Case | Vents | Fan | Predicted cycles | Result |
| --- | --- | --- | --- | --- |
| 1 — stock shell (baseline) | none | none | 5 | FAIL (control) |
| 2 | 2 × 15×15 mm | 140 LPM | 13 | PASS |
| 3 | 2 × 15×15 mm | 145 LPM | 16 | PASS |

**Baseline on unmodified grinder:** yes, 5 cycles.

---

## Results to record

- Iteration 1: 1 of 3 cases meets the D6 target; 120 LPM predicts exactly 10 cycles.
- Iteration 2: 2 of 3 cases meet the target; 145 LPM predicts 16 cycles, six above D6.
- Model verified two ways: 126 unit checks on the thermal calculations, and the
  real `.ino` compiled for the Arduino UNO Q (11% flash, 14% RAM).

## Why Iteration 1 failed on one case, and the change made

With only 4.5 cm² of vent area, passive flow is small, so the fan does the
work. At 95 LPM the model predicts 8 cycles, short of D6; 120 LPM reaches 10.
For Iteration 2 the team kept the same vents and raised fan airflow to 145 LPM,
which lifted the best predicted result to 16 cycles.

## Build plan / timeline status

| Step | Owner | Planned | Status |
| --- | --- | --- | --- |
| 5. Develop Arduino model and calculations | Anthony, Muhammad | Nov 29 | Done — model, sketch and tests in this repo |
| 6. Run 3 test cases and record outputs | Team | Dec 1 | Done for both iterations — values in `docs/Test_Record.md` |

## Materials and equipment note

No extra hardware is needed for the modeled iteration. The Arduino IDE (already
owned) and the Arduino UNO Q are used to compile and run the sketch; no sensors
or wiring are required because the inputs are modeled from CAD and the fan
datasheet.
