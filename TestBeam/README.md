# TestBeam — the simplest possible RADiCAL beam-test simulations

One file per setup, meant to be read top to bottom. Accuracy comes second:
anything left out is left out on purpose, and the list below says what.

| folder | beam test | energies | sensors | filament |
|---|---|---|---|---|
| `T10/DSB1` | CERN PS T10, August 2026 | 1, 3, 5, 7, 9, 11 GeV | 4, upstream end only | DSB1 |
| `T10/LuAG` | CERN PS T10, August 2026 | 1, 3, 5, 7, 9, 11 GeV | 4, upstream end only | LuAG:Ce |
| `H2/DSB1`  | CERN SPS H2 (NIM A 1068 (2024) 169737) | 25 to 150 GeV, 25 GeV steps | 8, both ends | DSB1 |
| `H2/LuAG`  | CERN SPS H2 (CALOR 2024) | 25 to 150 GeV, 25 GeV steps | 8, both ends | LuAG:Ce |

The T10 and H2 files are the same program except for the header, the default
beam energy, and the second set of four sensors at the downstream end.
`diff T10/DSB1/testbeam.cc H2/DSB1/testbeam.cc` shows exactly that.

## Build and run

```bash
cd TestBeam/T10/DSB1          # or any of the four
mkdir -p build && cd build
cmake .. && make -j
./testbeam run.mac            # edit run.mac for energy and event count; no rebuild
```

Output: `testbeam.root`, tree `ev`, one row per event — `edepLYSO`, `edepW`,
`edepTotal` (GeV), `npe`, beam entry point `x`, `y` (mm), and per detected
photon `photonTime` (ns) and `photonFibre` (sensor number; in H2, 0–3 are
upstream and 4–7 downstream, with corner k read by sensors k and k+4).

At true light (33 200 photons/MeV in LYSO) a 1 GeV event takes a few seconds
and a 25 GeV event a few minutes. Lower `lysoYield` in the settings block for
quick tests, and remember the photon statistics then change with it.

## The filament position

The shifter is centred on LYSO plate 9 (the first plate is 0). In the real
module, Tyvek included, that is 40.4 mm deep: shower maximum for 20–30 GeV
electrons (NIM A Fig. 7). These files have no Tyvek, so the shifter is placed
by plate number (36.75 mm here), which keeps it at the same depth in radiation
lengths. At T10 energies the shower peaks upstream of it; at 120–150 GeV,
downstream.

## Left out on purpose (add back one at a time, when the data asks for it)

Each item is measured or estimated in `simulations/ROADMAP.md` (Discoveries 22–26),
and `simulations/Aug26TestBeam` has a version of every one.

- Tyvek between plates (the stack is 113.5 mm here, 124.9 mm with it)
- the capillary's 100 µm quartz wall and the air gap around the filament (the fibre is one solid 1.0 mm rod)
- the centre hole
- Fresnel losses or an air gap at the fibre-to-sensor contact (no grease was used in the real module)
- beam momentum spread, trigger counters, upstream material, the H2 lead-glass and MCP
- the T10 beam offset (the real beam was off-centre); the 3 mm spot is a placeholder at both beamlines
- LuAG:Ce: the literature self-scintillation (25 000 photons/MeV) and 60 ns decay are kept here, though the T10 data contradicts both
- a wavelength-dependent sensor efficiency (it is a flat 0.36)
- electronics: these files record photon arrival times only, with no waveforms, thresholds or saturation
