# CAD Measurement Worksheet

OnShape document:
https://cad.onshape.com/documents/6a4bf0b63bde3aa48bea36c0/w/c0def37e0582b175746b1705/e/1075f40a228963ba20ada9df

STL analysed: `~/Downloads/ECS1210_A.stl` (42,992 triangles, watertight).

## Values measured from the STL

| Model input | Field in `GrinderConfig` | Value | How it was obtained |
| --- | --- | --- | --- |
| Overall size | — | 102.26 × 78.71 × 178.64 mm | Mesh bounding box (includes cord and lever) |
| Shell body | — | Ø 78.6 mm × 123 mm | Outer shell component |
| Total solid volume | — | 371.34 cm³ | Signed tetrahedron sum over 7 watertight parts |
| Shell material | — | 61.0 cm³ | Shell component volume |
| Shell cavity | — | 535.8 cm³ | Shell envelope − shell material |
| Motor + inner parts | — | 115.8 cm³ | 77.3 + 36.9 + 1.4 + 0.2 cm³ |
| **Internal air volume** | `enclosureVolumeCm3` | **420 cm³** | Cavity − internals |
| **Vent open area** | `ventAreaCm2` | **0 cm² stock**, 25 / 40 cm² planned | Not modeled in the stock CAD; design parameter |
| **Fan rated airflow** | `fanFlowLpm` | 65 / 95 LPM | Datasheet LPM (CFM × 28.32) |
| Stock-shell baseline | `kBaselineCycles` | 5 cycles | Measured D6 baseline |

The stock model has no ventilation openings, so the 420 cm³ cavity is the air
volume the fan must move. Vent area is the design variable for Iteration 1.

## Reproduce the measurement

```bash
cd ~/Projects/D8_Grinder_Cooling
python3 tools/mesh_measure.py ~/Downloads/ECS1210_A.stl
```

If OnShape's **Measure → enclosed volume** gives a different cavity size,
replace 420.0f in `TestCases.h` and re-run `make test && make sim`.

## Where the numbers live

`TestCases.h` is the only file to edit:

```cpp
static const GrinderConfig kIteration1Cases[] = {
    {"Stock shell (baseline)",                   420.0f,  0.0f,  0.0f},
    {"Iteration 1 - 25 cm^2 vents + 65 LPM fan", 420.0f, 25.0f, 65.0f},
    {"Iteration 1 - 40 cm^2 vents + 95 LPM fan", 420.0f, 40.0f, 95.0f},
};

static const GrinderConfig kIteration2Cases[] = {
    {"Stock shell (baseline)",                   420.0f,  0.0f,  0.0f},
    {"Iteration 2 - 45 cm^2 vents + 100 LPM fan",420.0f, 45.0f, 100.0f},
    {"Iteration 2 - 40 cm^2 vents + 110 LPM fan",420.0f, 40.0f, 110.0f},
};
```

## Quick check without editing files

```bash
./build/simulate --volume 420 --vents 30 --fan 95 --label "Measured CAD"
```

## If the measured prediction is below 10

The model ranks the fixes by impact:

1. **Fan airflow** — biggest effect; a higher-CFM fan or better placement.
2. **Vent area** — larger or better-placed openings raise passive flow.
3. **Enclosure volume** — less internal air heats up faster, so sealing dead
   space helps slightly.

Change one variable at a time, re-run the three trials, and keep the outputs in
the D8 testing record.
