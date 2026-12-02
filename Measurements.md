# CAD Measurement Worksheet

OnShape document:
https://cad.onshape.com/documents/6a4bf0b63bde3aa48bea36c0/w/c0def37e0582b175746b1705/e/1075f40a228963ba20ada9df

The model needs three numbers from the CAD plus one from the fan datasheet.
Grab them with OnShape's **Measure** tool, then put them into `TestCases.h`
(or pass them to `./build/simulate`).

| Model input | Field in `GrinderConfig` | Where to get it in OnShape | Current placeholder |
| --- | --- | --- | --- |
| Internal air volume | `enclosureVolumeCm3` | Measure the enclosed cavity inside the new shell (create a closed internal region or use the shell's inner volume) | 1500 cm³ |
| Total vent open area | `ventAreaCm2` | Select **all** vent openings at once and read the combined area | 40 cm² |
| Fan rated airflow | `fanFlowLpm` | Fan datasheet, convert CFM → LPM (1 CFM = 28.32 LPM) | 95 LPM |
| Stock-shell baseline | `kBaselineCycles` | Already measured: 5 cycles (D6 test) | 5 |

## Steps in OnShape

1. Open the Part Studio with the shell.
2. **Measure** → click the internal cavity face/volume. Note the volume in cm³.
3. **Measure** → multi-select every ventilation opening → note the total area in cm².
4. Note the fan model and its rated CFM from the product page; convert to LPM.
5. Update `TestCases.h`:

```cpp
static const GrinderConfig kCases[] = {
    {"Stock shell (baseline)", 1500.0f, 40.0f,  0.0f},  // do not change, it is the baseline
    {"Iteration 1 ...",        1200.0f, 34.5f, 65.0f},  // <- measured values
    {"Prototype ...",          1200.0f, 34.5f, 95.0f},
};
```

6. Re-run `make test && make sim` and compare against the 10-cycle target.

## Quick check without editing files

```bash
cd ~/Projects/D8_Grinder_Cooling
./build/simulate --volume <cm3> --vents <cm2> --fan <lpm> --label "Measured CAD"
```

## If the measured prediction is below 10

The model ranks the fixes by impact:

1. **Fan airflow** — biggest effect; a higher-CFM fan or better placement.
2. **Vent area** — larger or better-placed openings raise passive flow.
3. **Enclosure volume** — less internal air heats up faster, so sealing dead
   space helps slightly.

Change one variable at a time, re-run the three trials, and keep the outputs in
the D8 testing record.
