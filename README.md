# CoolFlow Shell — grinder cooling model (Arduino UNO Q)

Team J · Section 005 · D6/D8/D9 prototype

Predicts how many **consecutive grinding cycles** the redesigned grinder shell
(ventilation openings + cooling fan) can complete before the motor overheats,
and checks each result against the D6 target of **10 cycles**. Two iterations,
three cases each, are recorded.

No sensors or board needed to run it: the model is pure C++ and the sketch's
exact Serial Monitor output can be produced on the laptop.

## What is in here

| File | Purpose |
| --- | --- |
| `D8_Grinder_Cooling.ino` | Arduino sketch for the UNO Q; prints the report over Serial |
| `CoolingModel.h/.cpp` | Portable thermal model (no Arduino dependencies) |
| `Report.h/.cpp` | Builds the report text shared by the sketch and simulation |
| `TestCases.h` | The two iterations' cases — **the only file to edit for new CAD numbers** |
| `test/test_cooling_model.cpp` | 126 unit checks on the model and report |
| `test/test_sketch.cpp` | Compiles the real `.ino` and checks its Serial output |
| `test/simulate.cpp` | Prints the Serial Monitor output on the laptop |
| `tools/mesh_measure.py` | Measures an exported STL/OBJ (bbox, volume, area) |
| `docs/Design_Sketch.svg/.pdf/.png` | Dimensioned sketch + materials table |
| `docs/D9_Five_Slide_Deck.pdf` | Five-slide showcase deck (18 s per slide) |
| `docs/Test_Record.md` | Two iterations, values, explanations |
| `docs/D8_Arduino_Section.md` | Paste-ready text for the D8 written plan |
| `Measurements.md` | Where each CAD number came from |

## Run it (no board)

```bash
cd ~/Projects/D8_Grinder_Cooling

make test      # unit tests + stubbed-sketch output test
make sim       # prints what the Serial Monitor will show
make compile   # real build for arduino:zephyr:unoq (UNO Q)
```

`make sim` output on the current numbers (volume measured from
`ECS1210_A.stl`):

```
Iteration 1:  5 (baseline), 8, 10 cycles    -> 1 of 3 meet target
Iteration 2:  5 (baseline), 13, 16 cycles   -> 2 of 3 meet target
Overall: 3 of 6 cases meet the D6 target
```

Try your own CAD numbers without editing anything:

```bash
./build/simulate --volume 420 --vents 4.5 --fan 120 --label "Measured CAD"
```

## Using the CAD export

OnShape's `.x_t` (Parasolid) is a B-rep format that needs a commercial CAD
kernel to read; free tools cannot open it. Export a mesh instead:

- In OnShape, right-click the Part Studio tab → **Export…** → **STL**
  (units mm) → download.
- Then:

```bash
python3 tools/mesh_measure.py ~/Downloads/your_part.stl
```

That prints the bounding box, solid volume and surface area.

### Measured from `ECS1210_A.stl`

| Quantity | Value |
| --- | --- |
| Overall size (incl. cord/lever) | 102.3 × 78.7 × 178.6 mm |
| Shell body | Ø 78.6 mm × 123 mm |
| Total solid volume (7 parts) | 371.3 cm³ |
| Shell material | 61.0 cm³ over 668 cm² (≈0.9 mm wall) |
| Shell cavity (envelope − wall) | 535.8 cm³ |
| Motor + inner parts | 115.8 cm³ |
| **Free air volume used by the model** | **420 cm³** |
| Vent area in stock CAD | 0 cm² (vents not modeled yet) |
| Final vents | 2 × 15 × 15 mm = 4.5 cm² |
| Fan | 30 × 30 mm, 95–145 LPM rated |

## Run it on the UNO Q

1. Open `D8_Grinder_Cooling.ino` in Arduino IDE.
2. Board: **Arduino UNO Q** (`arduino:zephyr:unoq`). No libraries needed.
3. Upload, then open Serial Monitor at **115200 baud**.
4. The report prints once at reset; the board must be reset to run again.

## Model (what the code calculates)

Per grinding cycle the motor adds heat:

```
Q_cycle = 150 W * 20 s * 0.46 retention = 1380 J
rise per cycle = Q_cycle / C,  C = 125 J/K  ->  ~11.0 K
```

Between cycles the shell cools for 45 s with time constant `tau = C / h_eff`:

```
air changes/min  = (30 * ventArea + fanLpm * 1000 * 0.032) / volume
h_eff [W/K]      = 0.1077 + 0.04347 * airChangesPerMin
tau [s]          = C / h_eff
cooling factor f = exp(-45 / tau)
```

`kFanUtilisation = 0.032` accounts for the fact that only a small part of a
fan's free-air rating crosses the motor inside a small shell. It is calibrated
to the measured 420 cm³ cavity so a 95 LPM fan predicts 11 cycles. The stock
shell (no vents, no fan) reproduces the measured D6 baseline of 5 cycles; the
fan cases then follow from geometry and the fan datasheet.

The thermal cutout is modeled at a **55 K** rise above ambient. Predicted
cycles is the last cycle completed before that limit is reached. If the
asymptotic rise stays under the limit, the design is reported as
`(continuous)` with 99 cycles.

## D9 checklist

| Requirement | Where |
| --- | --- |
| New requirement, branded, target with units | `docs/D9_Five_Slide_Deck.pdf` slide 1 |
| Why this requirement (evidence) | slide 2 |
| Why this idea (D7 Pugh) | slide 3 |
| How you test it (inputs, code, output) | slide 4, this README |
| Results next to target + next step | slide 5, `docs/Test_Record.md` |
| Two tested iterations, each with a value | `docs/Test_Record.md` |
| Design sketch: dimensions, materials | `docs/Design_Sketch.pdf` |
| Code or CAD model | repo + `cad/ECS1210_A.stl` |
| Advance every 15–20 s and loop | deck PDF has 18 s per slide; enable loop in the viewer |

Rebuild the deck and sketch after edits:

```bash
./tools/build_docs.sh
```

## Where the code outputs go

Serial Monitor lines match the plan's sample:

```
Predicted Consecutive Cycles: 11
PASS: Meets D6 Target
```

Plus diagnostics used for the Iteration 2 decision: air changes/min, thermal
time constant `tau`, cooling factor vs stock, and peak temperature rise.
