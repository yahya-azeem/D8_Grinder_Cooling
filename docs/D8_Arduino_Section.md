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
| Vent open area | 25 cm² and 40 cm² | planned vent layout in the redesigned shell (the stock CAD has 0 cm² of vents) |
| Fan rated airflow | 65 LPM and 95 LPM | fan datasheet, converted from CFM (1 CFM = 28.32 LPM) |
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

**Trials or cases per iteration:** 3

| Case | Vent area | Fan | Predicted cycles | Result |
| --- | --- | --- | --- | --- |
| 1 — stock shell (baseline) | 0 cm² | none | 5 | FAIL (matches measured baseline) |
| 2 — Iteration 1 design | 25 cm² | 65 LPM | 7 | FAIL |
| 3 — prototype design | 40 cm² | 95 LPM | 11 | PASS |

**Baseline on unmodified grinder:** yes, 5 cycles.

---

## Results to record for Iteration 1

- Model output: 1 of 3 cases meets the D6 target; the prototype configuration
  predicts 11 consecutive cycles.
- The model is verified two ways: 115 unit checks on the thermal calculations,
  and the real `.ino` compiled for the Arduino UNO Q (11% flash, 14% RAM).
- The same report can be reproduced without hardware with `make sim`, and the
  sketch prints it over Serial when the UNO Q is connected.

## Likely change before Iteration 2

Case 2 (25 cm² vents, 65 LPM fan) predicts only 7 cycles, so it does not meet
D6. Case 3 shows the target is reachable with 40 cm² of vent area and a 95 LPM
fan. Before Iteration 2, increase the vent area or the fan airflow (the model
ranks fan airflow as the largest effect, then vent area), update `TestCases.h`,
and re-run the three trials.

## Build plan / timeline status

| Step | Owner | Planned | Status |
| --- | --- | --- | --- |
| 5. Develop Arduino model and calculations | Anthony, Muhammad | Nov 29 | Done — model, sketch and tests in this repo |
| 6. Run 3 test cases and record outputs | Team | Dec 1 | Done — 5 / 7 / 11 cycles recorded |

## Materials and equipment note

No extra hardware is needed for this iteration. The Arduino IDE (already owned)
and the Arduino UNO Q are used to compile and run the sketch; no sensors or
wiring are required because the inputs are modeled from CAD and the fan
datasheet.
