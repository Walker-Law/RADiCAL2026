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

Wrapped in Tyvek, light bounces about 200 steps per photon, so only a share of it
is followed: `lightFraction` in the settings block, 0.005 at T10 and 0.002 at H2.
`npe` is scaled back up, so its mean does not change, but its variance gains
(0.36/`lightFraction` - 1) x `npe`. Raise `lightFraction` (up to 0.36, which is
exact) for photon-timing studies; the run time grows in proportion. In `T10/DSB1` a
second argument overrides it, e.g. `./testbeam run.mac 0.02` for muons and pions.

## Tyvek

Every module has a 0.2032 mm Tyvek sheet between all plates (NIM A 1068 (2024)
169737, Section 2) and Tyvek around all six sides (known from the module itself, not stated in the
papers). It reflects 97% of the light diffusely. Each run prints a line starting
with `TYVEK:` in its log.

## The filament position

The shifter is centred on LYSO plate 9 (the first plate is 0), 40.4 mm deep:
shower maximum for 20-30 GeV electrons (NIM A Fig. 7). At T10 energies the shower
peaks upstream of it; at 120-150 GeV, downstream.

## Left out on purpose (add back one at a time, when the data asks for it)

Each item is measured or estimated in `simulations/ROADMAP.md` (Discoveries 22–26),
and `simulations/Aug26TestBeam` has a version of every one.

- the capillary's 100 µm quartz wall and the air gap around the filament (the fibre is one solid 1.0 mm rod)
- the centre hole
- Fresnel losses or an air gap at the fibre-to-sensor contact (no grease was used in the real module)
- beam momentum spread, trigger counters, upstream material, the H2 lead-glass and MCP
- the T10 DSB1 beam is an even 16 x 16 mm square, to be weighted to the real beam shape afterwards with `x` and `y`; the other three models still use a centred 3 mm spot, a placeholder
- LuAG:Ce: the literature self-scintillation (25 000 photons/MeV) and 60 ns decay are kept here, though the T10 data contradicts both
- a wavelength-dependent sensor efficiency (it is a flat 0.36)
- electronics: these files record photon arrival times only, with no waveforms, thresholds or saturation
