# Aug26Simple — the August 2026 T10 beam test, in one file

A deliberately small version of `Aug26TestBeam`. Same physics, same output
format, but the whole simulation is **one readable source file** with every
tunable number gathered into a single block at the top, instead of six files and
nineteen environment variables.

Use this one when you want to change something by hand and see what happens.
Use `Aug26TestBeam` when you want the full history and the debugging scaffolding.

---

## The 30-second version

```bash
# build (once, and after any edit to radsimple.cc)
mkdir -p build && cd build
source ../setup_env.sh                # on curiosity: conda activate g4 FIRST
cmake .. -DCMAKE_PREFIX_PATH=$HOME/Research/geant4-install && make -j && cd ..

# look at it
cd build && ./radsimple && cd ..      # no arguments -> opens the geometry viewer

# run it
LIGHT=1e-2 ENERGIES="5" bash run.sh DSB1 50      # seconds, on a laptop
bash run.sh DSB1 1000                            # the real thing, on the cluster

# compare with the beam test
root -l -b -q 'analysis/tb26_emulate.C("build/rootfiles", 1.0)'
```

---

## Where to change things

**Open `radsimple.cc` and scroll to the block marked `E D I T   H E R E`.**
Everything is there: which filament, the geometry in millimetres, the beam spot
and offset, the light scale, the sensor efficiency, and the two LuAG:Ce numbers
the beam test contradicts. Change a number, `make -j`, run. Nothing else in the
file needs touching to do physics.

Three things can also be set without rebuilding, because you flip them often:

| | how |
|---|---|
| filament | `./radsimple LUAG ...` or `bash run.sh LUAG` |
| light scale | `LIGHT=1e-2 bash run.sh DSB1` |
| energies, events | `ENERGIES="3 5" bash run.sh DSB1 1000` |

**Light scale matters more than it looks.** At 1.0 every photon is tracked —
that is what the cluster runs, and a handful of events takes hours on a laptop.
At 1e-2 a local check takes seconds, but photon statistics are then wrong by
sqrt(1/f), so thinned runs test the pipeline, not the physics. The thinning is
coherent: Cherenkov light is thinned to match the scintillation yield, which is
easy to get wrong because Cherenkov has no yield parameter to turn down.

---

## Looking at it

```bash
cd build && ./radsimple          # or ./radsimple LUAG
```

With no macro argument it opens a viewer and fires one 5 GeV shower.
Blue plates are LYSO:Ce, red is tungsten, the pale blue rods are the quartz
capillaries, the coloured segment at shower max is the filament (orange for
DSB1, green for LuAG:Ce), and the yellow discs are the four sensors. Electron
tracks are red, optical photons yellow.

At true light one shower draws tens of thousands of photons and the picture
becomes a solid block — drop the light scale in `radsimple.cc` if you want to
see individual tracks.

---

## What it models, and what it leaves out

29 LYSO:Ce plates alternating with 28 tungsten, Tyvek between, four corner
capillaries each holding a 15 mm wavelength-shifting filament at shower max, one
silicon photomultiplier per corner at the **upstream** end.

Left out on purpose, because the beam test did not use them: the
micro-channel-plate reference, the two trigger counters, the downstream sensors
(physically removed), and lead glass (none installed).

Two details that are easy to miss and matter a lot:

- **The filament sits inside the capillary bore**, not at its outer radius: a
  900 µm DSB1 rod or a bore-filling LuAG:Ce rod, inside a 950 µm bore with a
  100 µm quartz wall around it.
- **The rods are dry-fitted, not optically bonded.** Whatever clearance remains
  is air, and that changes light collection enormously for a high-index rod —
  LuAG:Ce at n = 1.85 against quartz has a 52° critical angle and leaks light
  into the wall; against air it is 33° and the light stays trapped.

---

## Output

One ROOT row per event in `build/rootfiles/<filament>/E<N>GeV.root`, including
**every detected photon's arrival time, corner and origin**. The branch names
match `Aug26TestBeam`, which is the point: its analysis macros run on this
output unchanged, and `analysis/` here is symlinks to them rather than copies.

| | what it answers |
|---|---|
| `analysis/tb26_emulate.C` | **the comparison**: builds digitised waveforms from the stored photons and runs the beam test's own algorithm, printing its tables in its format |
| `analysis/side_by_side.py` | the same thing parsed against the published tables, so no number is transcribed by hand |
| `analysis/lightbudget.C` | where the detected light comes from — Cherenkov, unshifted, shifted, filament self-scintillation |
| `analysis/tb26.C` | light-level yield, resolution and timing versus energy |
| `analysis/beamfit.C` | beam spot and position against the module's own alignment numbers |

Compare against `~/Research/radical-t10-2026/Output/scan*/EnergyScan*_summary.txt`
and `Output/summary/DiagDiff_*.txt`.

---

## Where the physics stands

DSB1 reproduces the measurement well — response within a few percent across the
ladder from a single 5 GeV anchor. LuAG:Ce comes out about 3× too bright, and
the cause has been narrowed to light **collection** rather than its yield or
decay time, both of which were scanned and exonerated. The remaining candidate
is its bulk absorption length, still 1 m (perfectly transparent) for a
translucent ceramic — the only knob that dims LuAG:Ce without disturbing DSB1.

Full chain of reasoning: `simulations/ROADMAP.md` section 7, Discoveries 21–26.

---

## Validation

This folder reproduces `Aug26TestBeam`: DSB1 at 5 GeV gives ⟨Npe⟩ ≈ 12700 at
true light against 12635 there, with the same light composition (1.8% Cherenkov,
96.3% wavelength-shifted). If you change something and that stops being true,
you changed physics, not just structure.
