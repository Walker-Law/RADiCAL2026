# CrossTalk — does light made in one capillary reach another capillary's sensor?

A single-file model like the others in `TestBeam/`, with the parts put back that light crosses
on its way between capillaries: Tyvek sheets, quartz wall, air gaps, centre hole and the full
183 mm capillary length.

## Why the earlier result needs a rerun

In `simulations/RADiCALopticalcrosstalk` and `simulations/RADiCALphotonorigin` only quartz, air,
LuAG:Ce and Tyvek were given optical properties (`src/DetectorConstruction.cc`, section 1b). LYSO
had no refractive index, and Geant4 deletes an optical photon that enters such a material. The
files in `RADiCALphotonorigin/build` show roughly one detected photon in $10^7$ away from its own
capillary, but light had no way through the LYSO. Here LYSO has a refractive index of 1.82 at
420 nm, scintillates, and transmits.

Check (8 events, 25 GeV, LuAG:Ce): with the LYSO index removed from this model, 0 of 366 812
photons made in a capillary entered another one. With it, 477 of 12 085 did.

## Definition

$$X = \frac{\text{made in one capillary, arrived at another capillary's sensor}}
           {\text{made in any capillary, arrived at any sensor}}$$

"Made in a capillary" means shifted light, LuAG:Ce's own scintillation, or Cherenkov light born in
the filament or quartz. Two things are not cross-talk and are kept apart: LYSO light that spreads
over several capillaries before being shifted, and LYSO light that reaches a sensor unshifted.

## Build and run

```bash
cd ~/Research/RADiCAL2026/TestBeam/CrossTalk
mkdir -p build
cd build
cmake ..
make
./crosstalk ../DSB1_5GeV_wrapped.mac
./crosstalk ../DSB1_25GeV_wrapped.mac
./crosstalk ../DSB1_50GeV_wrapped.mac
./crosstalk ../DSB1_100GeV_wrapped.mac
root -l -b -q ../crosstalk.C
root -l -b -q ../crosstalk_map.C
```

`../test.mac` is a 15-second check. Optional: `../LuAG_25GeV_wrapped.mac` (other filament), and the
`.mac` files without `_wrapped` (no Tyvek wrap, comparison only).

`crosstalk.C` prints the table and draws cross-talk against energy. `crosstalk_map.C` draws one
run as a picture: the module face seen along the beam, with the light made in one capillary
spreading through the plates.

Both plotting files refuse an output file that does not hold the expected number of events.

## The Tyvek wrap

Walker confirmed on 2026-12-23 that Tyvek is wrapped around everything. This comes from Walker, not
from the papers, which mention Tyvek only between the plates and a milled Delrin housing
(arXiv:2303.05580, Section II; NIM A 1068 (2024) 169737, Section 2).

The `_wrapped` runs therefore put a 0.97-reflective Tyvek sheet on the four long sides and on the
upstream and downstream faces, with holes where the capillaries pass. An 8-event test with and
without the two end sheets gave 12 of 9 600 and 17 of 9 696 crossed photons, the same within its
large errors. Without a wrap, all light leaving the plates is lost and cross-talk is about ten times lower.

## Events, light and time

Only a fraction of the light is simulated (`/crosstalk/lightFraction`), the same fraction for
scintillation and Cherenkov. Photons do not affect each other, so $X$ does not change; only its
error does. Tracking light takes nearly all the time, so the light
fraction is chosen to give the same number of arriving photons at every energy.

In the wrapped module, four 8-event tests (5, 25, 50 and 100 GeV) together gave 20 crossed photons
out of 17 459, $X \approx 1.1\times10^{-3}$. Each `_wrapped` run has 4000 events and about 2.2 million
arriving photons, so about 2500 crossed photons and an error of $1/\sqrt{2500} = 2\%$ per energy.
The output is about 20 MB per energy. The runs without a wrap keep 400 events.

These runs are meant for the cluster: all four energies at once, 128 threads each
(`G4FORCENUMBEROFTHREADS=128`). One run on all 512 threads is avoided because merging the output of
that many threads has left empty files before. A 128-thread test on the Mac used about 0.9 GB of
memory and wrote every event. The result does not depend on the number of threads: 16 and 64
threads gave identical counts and light maps.

## Where the numbers come from

| quantity | value | source |
|---|---|---|
| plates | 29 LYSO × 1.5 mm, 28 tungsten × 2.5 mm, 14 × 14 mm | NIM A 1068 (2024) 169737, Section 2 |
| Tyvek between plates | 0.2032 mm (0.008 inch) | same |
| holes | four 1.3 mm at ±3.5 mm, one empty 0.9 mm at the centre | same, Figure 2 |
| capillary | 183 mm long, 1.150 mm outside, 0.950 mm bore | same, Section 2 |
| DSB1 filament | 0.900 mm × 15 mm, centred on LYSO plate 9 | same, Section 2 and Figure 7 |
| DSB1 light | absorbs at 425 nm, emits at 495 nm, 3.5 ns | same, Section 2 |
| LYSO index, absorption length | 1.82 at 420 nm, 40 cm | arXiv:1807.03457, Section 2.2 (it finds no consensus value; arXiv:1305.3010 uses 20 cm) |
| Tyvek reflectivity | 0.97 | above 0.95 beyond 355 nm: Janecek, "Reflectivity Spectra for Commonly Used Reflectors"; 0.97 used in arXiv:1305.3010 |
| tungsten reflectivity | 0.47 | from n and k, Weaver 1975, refractiveindex.info (0.46 at 420 nm, 0.49 at 500 nm) |
| LuAG index | 1.861 at 420 nm | Hrabovsky 2021 formula, refractiveindex.info |
| other LYSO, quartz, DSB1 and LuAG:Ce tables | as in `../H2` and `simulations/Aug26TestBeam` | repository |

## Assumed, not measured

- Every LYSO, tungsten-hole and quartz surface is perfectly smooth. Real drilled holes are probably rough.
- Capillaries sit exactly in the middle of their holes and touch nothing.
- Filaments are dry in the bore (air gap), but touch the quartz rods at their ends.
- Tyvek reflects perfectly diffusely; Janecek reports that real Tyvek is not a simple mix of diffuse and mirror-like.
- The Delrin housing outside the wrap is left out. The wrap is one sheet with a 10 µm air film.
- DSB1's index (about 1.50) and absorption length (2 mm) have no direct measurement in the repository.
- A shifter cannot absorb its own emission here (a Geant4 restriction). Real filaments overlap
  slightly, which would add a second route: absorb a neighbour's green light and re-emit it.
- Sensors are 3 mm squares that count every arriving photon. No detection efficiency is applied,
  which assumes it is similar for own and crossed light.
- EJ199 is not offered: the repository has no optical data for it.

## Checks made (2026-12-23, Geant4 11.5)

- Geant4's overlap test (`/geometry/test/run`, 100 000 points per volume) on every filament and wrap combination used: no overlaps.
- Every command in the `.mac` files is accepted, and every optical property name is in the Geant4 11.5 source.
- The Geant4 source confirms that a photon entering a material with no refractive index is deleted
  (`G4OpBoundaryProcess.cc`, status `NoRINDEX`).
