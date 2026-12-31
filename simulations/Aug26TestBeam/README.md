> # DO NOT USE THE SIMULATED TIMING RESULTS BELOW: MADE WITH A FIXED DELAY
>
> Until 31 December 2026 this model delayed every photon shifted by the filament by exactly the decay
> time, instead of by a random decay (Geant4's default, which nobody had changed). Every simulated time and
> timing resolution quoted here comes from before the fix.
> The code is fixed now, but nothing has been rerun, and the saved outputs are the old ones.
> On the T10 DSB1 data the same mistake made the simulated timing resolution about two times too good.
> Not affected: energy resolution, light yield, position, and all measured data.
> For the corrected T10 DSB1 comparison see `TestBeam/T10/DSB1/timing.C`.

# Aug26TestBeam — simulating the August 2026 CERN T10 beam test

A Geant4 model of exactly what was in the beam at CERN's T10 line in the last
week of August 2026: the RADiCAL module read out from the **upstream end
only** (the downstream sensors and their readout card were removed), with three
different filament materials in the corner capillaries, at electron beam
energies of 1 to 11 GeV. It is a copy of `RADiCALsimSIMPLE` with the readout,
materials, and beam changed to match; everything not mentioned below is the
SIMPLE model unchanged.

Source of truth for what was run: the run manifest spreadsheet
`RADiCAL - August 2026 - CERN TEST BEAM.xlsx` (Run Manifest, Channel and
Capillary Configuration, Beam Configurations sheets). Decisions taken with the
beam-test lead on 2026-09-11 are recorded inline below.

---

## Quick start (if you have been away)

Three commands cover almost everything. All are run from `Aug26TestBeam/`,
never from `build/`.

```bash
# 1. ON CURIOSITY — one material, 1000 events at each manifest energy, true light.
#    Takes ~10 h (DSB1) to ~15 h (LuAG:Ce). setsid keeps it alive after you log out.
setsid nohup bash run_tb26.sh DSB1 1000 </dev/null >build/logs/run.log 2>&1 &

# 2. ON THE MAC — copy the results back.
bash pull_tb26.sh

# 3. ON THE MAC — the numbers you can put next to the beam test's own tables.
root -l -b -q 'analysis/tb26_emulate.C("build/rootfiles", 1.0)'
```

**The one thing that bites.** Geant4 needs its data environment. On curiosity
that means `conda activate g4` — if your prompt says `(base)` the job dies a few
seconds in with `G4Exception PART70000 ... G4ENSDFSTATEDATA must be set`, and it
dies *after* printing the run banner, so it reads like a physics crash. The run
script now sources `setup_env.sh` itself and refuses to launch if that fails, so
this should no longer be possible — but if you see `PART70000`, that is all it
is.

**Check a run started before walking away:**

```bash
pgrep -af radtb26 | grep -v pgrep ; tail -5 build/logs/run.log
```

**Where things stand (2026-11-30).** DSB1 reproduces the measurement well —
response to within a few percent across the ladder from a single 5 GeV anchor.
LuAG:Ce does not: it comes out ~3x too bright, and the cause has been narrowed
to light collection rather than its yield or decay time. See
`simulations/ROADMAP.md` section 7, Discoveries 21 to 26, for the full chain.

---

## What was in the beam, and what this simulates

| | in the beam test | in this simulation |
|---|---|---|
| module | the 14 x 14 mm, 29 LYSO + 28 tungsten plate module | same, unchanged from SIMPLE |
| corner capillaries | all four T-type: 15 mm filament at the shower-max depth, quartz rod either side | same; the window was **not** moved for the low-energy beam (see "Shower max" below) |
| centre capillary | drilled, empty | drilled, empty |
| readout | one silicon photomultiplier per corner at the **upstream** end, each with a low-gain and a high-gain channel; **nothing** at the downstream end | one sensor per corner at the upstream end; the downstream fibre face is an open quartz end in air; no electronics, so the two gain channels collapse into one photon record |
| filaments | configuration A: LuAG:Ce (T112, T113, T114, T116); B: DSB1 (T091, T093, T096, T099); C: EJ199 (T131 to T134) | `RADSIMPLE_CAPILLARY=LUAG` or `DSB1`; **EJ199 is refused until its optical properties are known** |
| beam | T10 secondary beam, electron-tagged by two threshold Cherenkov counters; 1, 3, 5 GeV positive (positrons), 7, 9, 11 GeV negative (electrons) | electrons at every energy (shower physics is charge-symmetric); Gaussian spot and momentum spread, see "Beam" |
| trigger | two scintillator counters ScintA, ScintB | two 2 x 2 cm² plastic counters, on by default |
| timing reference | a micro-channel-plate detector was in the line but is **not** used in the analysis | off by default (`RADSIMPLE_WITH_MCP=1` restores the SIMPLE model) |
| tail catcher | none | none (the SIMPLE lead glass is removed) |

Energies actually taken, per the manifest: **LuAG:Ce 1, 3, 5, 7, 9, 11 GeV;
DSB1 1, 3, 5, 7, 9, 11 GeV; EJ199 1, 3, 5, 7, 9 GeV.** The run script uses
exactly those lists.

---

## The T10 beam (from CERN's 2025 characterization, arXiv:2507.02567)

A secondary beam from 24 GeV/c protons on a beryllium target; 0.5 to 11.5
GeV/c; momentum spread selectable from 0.6% to 15% by collimators; about 8.6%
of a radiation length of material along the line before the experimental zone.
Composition matters a lot at these energies:

| momentum | electron fraction, negative beam | positron fraction, positive beam |
|---|---|---|
| 1 GeV/c | 87% | 81% |
| 3 GeV/c | 29% | 18% |
| 5 GeV/c | 11% | 4% |
| 7 to 11 GeV/c | 2 to 3% | below 2% |

The rest is pions. So the two threshold Cherenkov counters (CERN name: XCET)
did the electron selection, and the electron-tagged samples at 7 to 11 GeV are
a few hundred to a thousand events out of the 20 to 45 thousand recorded. The
simulation shoots pure electrons, which corresponds to the tagged sample. No
spot size is published for T10; see "Beam" below.

---

## Materials

**LYSO, quartz, DSB1, Tyvek:** byte-for-byte the verified SIMPLE tables,
including the 2026-08-08 chromatic-dispersion curves. DSB1 is a pure
wavelength shifter (absorbs 400 to 449 nm, re-emits at 495 nm, 3.5 ns).

**LuAG:Ce** (cerium-doped lutetium aluminium garnet, the ceramic filament) is
new here and modelled as **both** a wavelength shifter and a scintillator, with
literature values, every one flagged in `src/DetectorConstruction.cc`:

| property | value used | source / confidence |
|---|---|---|
| composition, density | Lu 61.5%, Al 15.8%, O 22.6%, Ce 0.1%; 6.73 g/cm³ | crystal datasheets (same as the older `RADiCALsimLuAG`) |
| refractive index | Cauchy fit through n(633 nm) = 1.842, n(450 nm) ≈ 1.863; n(530 nm) = 1.851 | literature; the dispersion slope is approximate |
| absorption for shifting | two Gaussian cerium bands, 450 nm (±20 nm) and 345 nm; absorption length 0.5 mm at 450 nm, ~1.5 mm at LYSO's 420 nm, transparent above ~500 nm | literature band positions; the peak strength is a 0.1 to 0.2% cerium estimate |
| emission | Gaussian at 530 nm, 40 nm wide, used for both shifted light and self-scintillation | literature: 520 to 540 nm peak |
| decay time | 60 ns for both processes | literature 55 to 70 ns. **Seventeen times slower than DSB1** — expected to dominate the timing difference |
| scintillation yield | 25 000 photons per MeV deposited in the filament | literature 20 000 to 26 000 |
| shift quantum efficiency | 0.7 | literature 0.6 to 0.7 for ceramic material. DSB1 keeps Geant4's default of 1.0, as in SIMPLE — a stated asymmetry |

**EJ199** is a wavelength shifter whose composition, emission, absorption,
decay time, and refractive index are not yet known. `RADSIMPLE_CAPILLARY=EJ199`
aborts with a message saying so. Add its table in `DefineMaterials()` when the
data arrives; nothing else needs to change.

---

## Observables

Every detected photon is stored (the "perfect waveform": `phT`, `phId`,
`phOrigin`), and one electronics-free trigger is computed from it, exactly as
in SIMPLE: `t05[k]`, the arrival time of the 5%-of-light photon at corner k.
This is a light-level proxy, not the experiment's estimator: the beam test
times each corner with a leading-edge crossing at 15% of the predicted
high-gain pulse peak on the digitised waveform (its "srCFD"; see "Comparing
with the beam-test data" below, and `analysis/tb26_emulate.C` for the exact
reproduction).

With no downstream sensor and no timing reference in the analysis, the old
"downstream minus upstream" difference does not exist. Two timing observables
replace it:

| column | definition | what it means |
|---|---|---|
| `dTpair` | difference of the two diagonal corner-pair means, `(t05[0]+t05[3])/2 − (t05[1]+t05[2])/2` — the beam test's own reference-free estimator (`radical-t10-2026/macros/DiagDiff.C`) | **realizable** with exactly the channels read out; cancels the event start time and, to first order, a beam-position shift in x and in y; its spread equals the single-corner resolution, and half of it is the intrinsic four-corner-average resolution (the experiment's `sigma_intr`) |
| `tUpMean` | mean of the four `t05[k]`, absolute | what a **perfect** external time reference would see; an upper bound on any reference-based measurement |

Corner index convention: 0 = (+,+), 1 = (+,−), 2 = (−,+), 3 = (−,−), so the
diagonals are 0–3 and 1–2.

Photon origin codes (`phOrigin`, and per-event counts `NpeCher`, `NpeDirect`,
`NpeWLS`, `NpeFil`): 0 Cherenkov; 1 LYSO scintillation that reached the sensor
unshifted; 2 shifted in the filament; 3 the filament's own scintillation
(LuAG:Ce only). This is what separates "DSB1 versus LuAG:Ce" into physics:
how much light each collects, and from which process.

Energy is the four-corner detected-photon sum `Npe` (the measured quantity, as
in the papers) and the truth `Elyso`. Light yield is the mean `Npe`.

---

## Shower max at 1 to 11 GeV

The 15 mm filament window is centred at 40.4 mm depth, LYSO plate 9 — the 20–30 GeV shower-max
position, spanning 33 to 48 mm. For 1 to 11 GeV electrons in this stack the
shower maximum sits at roughly 21 to 33 mm — entirely upstream of the window.
It was confirmed that the window was **not** moved for this beam test, so the
mismatch is real and is part of what these simulations measure. Expect the
light yield and the timing to reflect a filament that samples the falling edge
of the shower, not its peak.

---

## Beam

| parameter | value | status |
|---|---|---|
| particle | electron, every energy | confirmed (charge-symmetric showers) |
| energies | from the manifest, per material | confirmed |
| spot | Gaussian, σ = 2.9 mm in x and y (`RADSIMPLE_BEAM_SPOT_MM`) | **placeholder**, inherited from H2: no T10 measurement exists; the beam files say only "focus optimized XBPF +3.0 m" |
| beam centre | (0, 0) by default (`RADSIMPLE_BEAM_OFFSET_X_MM`, `_Y_MM`) | **not centred in reality**: the module's alignment numbers give bottom-over-top 1.143 and left-over-right 1.088 at run 37, where a centred beam gives 1.00. Fitting it is confounded by capillary-to-capillary response — see `analysis/beamfit.C`. The XBPF profile data, if it was kept, would settle it directly |
| momentum spread | Gaussian, σ = 1% (`RADSIMPLE_BEAM_DP`) | literature: the T10 paper's runs kept the acceptance collimator at ±1%; the RADiCAL setting was not recorded |
| positions of counters and module | the SIMPLE (H2) spacings: counters at −400 and −350 mm | **placeholder**: T10 distances were not recorded |
| material upstream of the module | the two trigger counters only | the Cherenkov-counter windows (~3% of a radiation length) and ~2 m of air are **not** modelled; a percent-level radiative tail on the beam energy is missing |

---

## Build and run

**Build** (repeat `make -j` after any code change — nothing rebuilds itself):

```bash
cd Aug26TestBeam
mkdir -p build && cd build
source ../setup_env.sh                       # on curiosity: conda activate g4 FIRST
cmake .. -DCMAKE_PREFIX_PATH=$CONDA_PREFIX
make -j
```

**Run.** The script takes a material and an events-per-energy count:

```bash
bash run_tb26.sh DSB1 1000        # DSB1, 1 3 5 7 9 11 GeV, 1000 events each, true light
bash run_tb26.sh LUAG 1000        # LuAG:Ce, same
bash run_tb26.sh LUAG 20          # a 20-event smoke test (add RADSIMPLE_LIGHT_SCALE=1e-2 on the Mac)
```

`EJ199` is deliberately refused — its optical properties are still unknown, and
a 20-hour run on a guessed material is worse than an immediate stop.

**On the cluster**, detach it so it survives logout, and send everything to one
log you can read later:

```bash
setsid nohup bash run_tb26.sh DSB1 1000 </dev/null >build/logs/run.log 2>&1 &
sleep 40; pgrep -af radtb26 | grep -v pgrep
```

To run several configurations back to back, put the loop *inside* one `bash -c`
so they queue rather than compete for the same cores:

```bash
setsid nohup bash -c 'bash run_tb26.sh DSB1 1000; bash run_tb26.sh LUAG 1000' \
  </dev/null >build/logs/run.log 2>&1 &
```

Output lands in `build/rootfiles/<material>/E<N>GeV.root`. Override the folder
with `RADSIMPLE_OUT_SUBDIR` when you are running a variant you do not want to
overwrite your reference data — for example
`RADSIMPLE_OUT_SUBDIR=dsb1_gap bash run_tb26.sh DSB1 500`.

**Cost**, measured rather than estimated (1000 events per energy, true light):

| what | wall time | disk |
|---|---|---|
| DSB1, six energies | ~9 h | ~1.0 GB |
| LuAG:Ce, six energies | ~12 h | ~3.1 GB |
| one material, 3 and 5 GeV only, 500 events | ~1.2 h | ~0.2 GB |
| smoke test, 20 events at 5 GeV, 1% light, on the Mac | ~1 min | negligible |

LuAG:Ce costs more because it makes far more light. The script prints its own
estimate at launch; `RADSIMPLE_LIGHT_SCALE=0.5` halves both columns.

**Pull results back to the Mac:**

```bash
bash pull_tb26.sh                 # everything under build/rootfiles/
```

To fetch only part of it — which you want when another run is still writing,
since rsync will happily copy a half-written ROOT file — exclude what you
already have and give an **absolute** destination:

```bash
rsync -av -e "ssh -p 10022" --exclude 'luag/' --exclude 'plots/' \
  wlaw@172.16.17.188:'~/RADiCAL2026/simulations/Aug26TestBeam/build/rootfiles/' \
  "$PWD/build/rootfiles/"
```

The absolute path matters: macOS ships `openrsync`, not GNU rsync, and it fails
the temp-file rename when given a relative destination. `brew install rsync`
removes that trap permanently.

---

## Analyze

Four tools. Pick by the question you are asking.

**"What does the simulation say, in its own terms?"**

```bash
root -l -b -q analysis/tb26.C
```

Light yield, energy resolution and both timing resolutions, per material and
energy, overlaid. Writes `build/plots/tb26_{lightyield,energyres,timing}_vs_E.png`
and every fitted histogram under `build/plots/fits/`. These are **light-level**
numbers — photon counts and photon arrival quantiles — not what the experiment
measures.

**"How does it compare with the beam test?"** — the important one:

```bash
root -l -b -q 'analysis/tb26_emulate.C("build/rootfiles", 1.0)'
```

Turns each event's stored photons into the two digitised waveforms per corner
and runs the experiment's own algorithm on them, printing its tables in its
format. The second argument is the light scale the files were made with (1.0 for
production). Compare line by line against
`~/Research/radical-t10-2026/Output/scan*/EnergyScan*_summary.txt` and
`Output/summary/DiagDiff_*.txt`, or do it automatically:

```bash
python3 analysis/side_by_side.py
```

which parses both sides and prints them next to each other, so no number is
transcribed by hand.

**"Where is the light coming from?"**

```bash
root -l -b -q analysis/lightbudget.C
```

Splits detected photons into Cherenkov, unshifted LYSO, wavelength-shifted and
filament self-scintillation, per material and energy, and prints the
DSB1-over-LuAG light ratio against the measured one. This is the tool that
showed LuAG:Ce's light was 59% its own 60 ns scintillation.

**"What was the beam actually doing?"**

```bash
root -l -b -q 'analysis/beamfit.C("build/rootfiles/dsb1_uniform/E5GeV.root")'
```

Fits beam spot and position to the module's own alignment numbers. Needs a run
made with `RADSIMPLE_BEAM_UNIFORM_MM=8` — a uniform sample can be reweighted to
any Gaussian offline, so one run covers every spot you might want to test. Read
the caveat in the macro header first: part of the measured asymmetry is
capillary-to-capillary response, not beam position.

Every fit here uses adaptive binning and a two-pass Gaussian core fit; points
with under 50 fiducial events are skipped and timing errors above 30% flagged.
Small-sample fits have produced false results in this project three times
(ROADMAP Discoveries 9, 13, 16), hence the guards.

---

## Comparing with the beam-test data

**Where things are.** The 27 raw waveform files of the campaign (17 GB) and
their DAQ metadata are in `RADiCAL2026/data/2026-08-CERN_T10/` (git-ignored).
The collaboration's analysis repository, `jwwetzel/radical-t10-2026`, is
cloned at `~/Research/radical-t10-2026/` with `data/download/run_N.root`
linked to the raw files, so its macros run unchanged from that directory
(`root -l -b -q 'macros/DiagDiff.C+(1)'` reproduces the published DSB1 table
byte for byte; checked 2026-09-14). Its published results are in
`Output/scan*/EnergyScan*_summary.txt` and `Output/summary/DiagDiff_*.txt`.

**What the experiment records.** Per event, 18 waveforms of 1024 samples at
0.2 ns (CAEN DT5742, two DRS4 groups). Each corner's silicon photomultiplier
is read twice: a fast **high-gain** chain (timing; ~6.5 ns full width at half
maximum, AC-coupled, clips 780 mV above baseline) and a slow **low-gain**
chain (energy; an integrator peaking about 50 ns after the fast pulse). Two
threshold Cherenkov counters tag electrons; a micro-channel plate gives the
time reference.

**Observable map.** What the experiment publishes, and the simulation's
counterpart:

| experiment (radical-t10-2026) | algorithm | simulation counterpart |
|---|---|---|
| response and σ/E (`EnergyScan*.C`) | sum of the four low-gain **peak amplitudes** of tagged, on-module events; Gaussian core fit ±1.7σ, iterated three times | `tb26_emulate.C`: same sum on emulated low-gain waveforms, same fit. (`Npe` from `tb26.C` is the total light, not the peak of an integrated pulse — comparable only in shape, not in value) |
| shower-time σ, "t-MEDIAN" (`EnergyScan*.C`) | per corner: leading-edge crossing at 15% of the low-gain-**predicted** high-gain peak (guards: above 20 mV, below 0.9 × clip wall), linear interpolation; median over ≥ 2 corners, minus the micro-channel-plate time at 20%; width by `tebSigma` (truncated, debiased, Gaussian cross-check). Includes the reference (~110 ps) | `tb26_emulate.C`: same crossing on emulated high-gain waveforms; the reference is perfect, so a 110 ps Gaussian jitter is added to the reported "meanIncl" column and the perfect-reference value is printed beside it |
| `sigma_intr` (`DiagDiff.C`) | all four corners required; `(t_TL+t_BR)/2 − (t_TR+t_BL)/2`, width halved | `dTpair`/2 (light level, `tb26.C`) and the identical waveform-level quantity in `tb26_emulate.C` |
| electron selection | both Cherenkov counters above threshold; electron purity falls above ~7 GeV, 11 GeV excluded from fits | pure electrons by construction — the 9 and 11 GeV data points carry a purity caveat the simulation does not |
| "on-module" | ΣLG above a floor `SMIN` per material and energy (there is no tracker) | the same `SMIN` gate in `tb26_emulate.C`. `tb26.C`'s truth fiducial cut (3.5 mm) is **not** the experiment's selection; the experiment's σ/E is position-smearing dominated by its own account |

**The emulation.**

```bash
root -l -b -q 'analysis/tb26_emulate.C("build/rootfiles", 1.0)'
```

turns the stored photons of every event into the two waveforms per corner and
runs the experiment's functions verbatim (`pulseOf`, `leTime`, the wall-aware
transfer calibration, the 15% crossing with its guards, `tebSigma`, the core
fit, the `SMIN` gate, copied from `EnergyScan.C` and `DiagDiff.C` with their
constants), then prints both tables in the experiment's format. The second
argument is the light scale the files were produced with; thinned files test
the pipeline only. Inputs the simulation does not contain, each declared in
the macro with its source:

| input | value | source |
|---|---|---|
| impulse responses of the two chains | `analysis/response_kernels.txt` | fitted jointly with a free two-component light model to the measured mean pulse shapes of runs 33 (DSB1), 27 (LuAG), 42 (EJ199), 7 GeV; the header of the file has the model |
| gains, ADC-equivalent per photon | calibrated at run time on the DSB1 5 GeV file: ΣLG peak 6769 and transfer slope 2.9 (run 37) | so DSB1's absolute scale is fixed by construction; LuAG's response, all energy dependences and all widths are predictions |
| noise | high gain 6.6 mV, low gain 1.6 mV, white | pre-pulse RMS, run 33 |
| clip wall | 780 mV above baseline | measured 99.5% walls 3143–3197 ADC-equivalent |
| pulse placement | light onset at sample 22, high-gain peak near sample 62 | measured medians 58–66; the baseline window (samples 0–39) is then contaminated by the pulse foot exactly as in the data |
| corner mapping | simulation 0,1,2,3 → caps TL, TR, BL, BR | so the diagonals {0,3},{1,2} are the experiment's (4,7),(5,6) |

Emulated mean pulse shapes are written to `build/plots/emulate/meanshape_*.txt`
in the same format as the measured ones (`build/plots/data_vs_sim/shape_*.txt`),
so the comparison can be redone after any change to the light model.

**First finding (2026-09-14), from the pulse shapes alone.** The measured
7 GeV pulses of all three materials are reproduced only with 25–40% prompt
light (DSB1 39%, LuAG 26%, EJ199 32% in a two-component fit with one shared
electronics model). The simulated light is 4% prompt for DSB1 (99% is
wavelength-shifted LYSO scintillation, with its 40 ns decay) and 2% for LuAG
(half of it the filament's own 60 ns scintillation). Passed through the same
electronics, the simulated pulses carry tails the data does not have
(`build/plots/data_vs_sim/pulse_shapes_data_vs_sim.png`), and the emulated
high-gain-to-low-gain transfer ratio — the experiment's prompt-versus-slow
balance — is about half the measured one for LuAG. The light model, not the
electronics, is what the data is testing; see ROADMAP Discovery 19.

**Still not comparable, and known.** The beam spot is a placeholder and the
experiment has no tracker, so on-module fractions are the only handle; the
electron purity at 9 and 11 GeV is the experiment's problem, not the
simulation's; EJ199 exists in the data (runs 39–44) and not yet in the
simulation; the gains are anchored on one data point.

---

## Knobs

Every one is an environment variable read at start-up and echoed into the log,
so a run's settings are always recoverable from its own output. Defaults are the
literature or measured values — nothing here changes silently.

**Required**

| variable | meaning |
|---|---|
| `RADSIMPLE_CAPILLARY` | `LUAG` or `DSB1`. No default on purpose: a 20-hour run on the wrong material is worse than an immediate abort. `EJ199` is refused until its properties are known. |

**What to run**

| variable | default | meaning |
|---|---|---|
| `RADSIMPLE_LIGHT_SCALE` | 1.0 in the run script | thins all light coherently. 1.0 is true light; use 1e-2 for Mac smoke tests only — photon statistics are then wrong by sqrt(1/f) |
| `RADSIMPLE_ENERGIES` | `1 3 5 7 9 11` | override the energy list, e.g. `"3 5"` |
| `RADSIMPLE_OUT_SUBDIR` | material name | output folder under `build/rootfiles/`; use it so variants do not overwrite reference data |
| `RADSIMPLE_THREADS` | all cores | worker threads. Halve it if two jobs must share the machine |
| `RADSIMPLE_OPTICAL` | 1 | 0 = no optical photons at all, for fast energy-only checks |

**The beam**

| variable | default | meaning |
|---|---|---|
| `RADSIMPLE_BEAM_SPOT_MM` | 2.9 | Gaussian spot sigma. **An H2 placeholder, not a T10 measurement.** 0 gives a pencil beam, which dives down the central hole — do not |
| `RADSIMPLE_BEAM_OFFSET_X_MM` | 0 | beam centre offset. The data says the real beam was off-centre; see `analysis/beamfit.C` |
| `RADSIMPLE_BEAM_OFFSET_Y_MM` | 0 | as above |
| `RADSIMPLE_BEAM_UNIFORM_MM` | 0 | calibration mode: fire uniformly over a square of this half-width instead of a Gaussian. Not a physical beam — it exists so one run can be reweighted to any spot offline |
| `RADSIMPLE_BEAM_DP` | 0.01 | relative momentum spread. The T10 paper's value; the setting for these runs was not recorded |

**Materials — the contested numbers**

| variable | default | meaning |
|---|---|---|
| `RADSIMPLE_WLS_QE` | 1.0 | shift quantum efficiency, applied to **both** filaments. Neither is measured, so equal is the neutral choice; it was previously 0.7 for LuAG:Ce and an implicit 1.0 for DSB1, which biased the light ratio |
| `RADSIMPLE_LUAG_SELFSCINT` | 1.0 | scales LuAG:Ce's 25000 photons/MeV self-scintillation. The beam test says this should be 0.05 or less — left at the literature value so nothing changes without being asked for |
| `RADSIMPLE_LUAG_WLSTIME` | 60 | LuAG:Ce shift and self-scintillation time constant, ns. Also contradicted by the data; see ROADMAP 7g |
| `RADSIMPLE_PDE` | 0.36 | flat sensor efficiency, the same at 495 and 530 nm — a stated approximation |

**Hardware that was not used**

| variable | default | meaning |
|---|---|---|
| `RADSIMPLE_WITH_TRIGGERS` | 1 | the two scintillator counters |
| `RADSIMPLE_WITH_MCP` | **0** | the micro-channel-plate reference. Off: it was not used in the analysis |
| `RADSIMPLE_PHOTON_STEP_CAP` | 20000 | anti-hang cap on steps per photon |

---

## Files

| file | what it is |
|---|---|
| `src/DetectorConstruction.cc` | module, selectable filament, capillary wall and dry-fit gap, upstream-only sensors, beam line, and the Stokes safety check |
| `src/PrimaryGeneratorAction.cc` | the beam: spot, offset, momentum spread, uniform calibration mode |
| `src/SteppingAction.cc` | photon detection at the sensors, origin tagging, energy tallies |
| `src/EventAction.cc` | the 5% quantile per corner, `dTpair`, `tUpMean`, the ntuple row |
| `src/RunAction.cc` | histograms and the ntuple schema |
| `run_tb26.sh` | run one material at the manifest energies; sources the Geant4 environment or refuses to start |
| `pull_tb26.sh` | copy cluster output to the Mac, all material folders |
| `analysis/tb26.C` | light-level comparisons, overlaid across materials |
| `analysis/tb26_emulate.C` | **the beam test's own algorithm**, run on waveforms emulated from the stored photons |
| `analysis/side_by_side.py` | simulation against the published tables, both sides parsed rather than transcribed |
| `analysis/lightbudget.C` | where the detected light comes from, per material and energy |
| `analysis/beamfit.C` | beam spot and position fitted to the module's own alignment numbers |
| `analysis/response_kernels.txt` | fitted impulse responses of the two readout chains, with provenance |
| `macros/smoke.mac`, `macros/vis.mac` | a one-minute check; the geometry viewer |

---

## Known gaps, in order of how much they could matter

0. **LuAG:Ce comes out about 3x too bright**, and the cause is light
   COLLECTION, not its yield or decay time — both of those were scanned and
   exonerated (ROADMAP 7g). Its rod is modelled as dry-fitted, which was
   confirmed with the beam-test lead and cut the excess from 4.8x to 3.3x, but
   the residual points at the remaining untouched parameter: LuAG:Ce's bulk
   absorption length, still 1 m (perfectly transparent) for a translucent
   ceramic. It is the only knob that dims LuAG:Ce without disturbing DSB1.
1. **EJ199 is not simulated.** Configuration C waits on its optical properties.
2. **Shower max is upstream of the filament window** at these energies (see
   above). Real, not a modelling gap — but it means the 120 GeV intuition does
   not transfer.
3. **Beam spot and beamline distances are H2 placeholders.** A measured T10
   spot or the counter positions would replace two guesses.
4. **Sensor efficiency is flat**, so the 495 nm DSB1 light and the 530 nm
   LuAG:Ce light are counted equally; the real sensor curve tilts slightly
   against the longer wavelength. Also the shift quantum efficiency is 0.7 for
   LuAG:Ce and 1.0 for DSB1 — both literature-based, but they enter the light
   yield comparison directly.
5. **Upstream material is incomplete** (no Cherenkov-counter windows, no air
   column): a percent-level low-energy tail on the beam is missing.
6. **LuAG:Ce absorption strength and decay time are literature, not measured**
   for these specific filaments. The timing comparison is sensitive to the
   60 ns figure in particular.

---

## Changelog

### 2026-11-30
- README rewritten for someone returning after a break: quick start, the
  environment trap that cost two launches, the four analysis tools and what each
  one answers, and every knob added since September.

### 2026-10-01 to 10-31
- Dry-fit air gap between rod and capillary bore (the rods are inserted, not
  bonded): LuAG:Ce light falls 57%, DSB1 only 25%, the asymmetry the refractive
  index argument predicts. Beam offset and uniform calibration mode added.
  Out-of-sample test of the response kernels (ROADMAP 7i).

### 2026-09-15 to 09-23
- Stokes safety: both filaments could emit above the energy they absorbed, which
  aborts Geant4 (`WSL01`). Tables separated and a start-up check added.
- Filament built inside the capillary bore rather than at its outer radius, with
  the real 100 micrometre quartz wall.
- `RADSIMPLE_WLS_QE`, `RADSIMPLE_LUAG_SELFSCINT`, `RADSIMPLE_LUAG_WLSTIME`.

### 2026-09-14
- The raw beam-test data moved to `RADiCAL2026/data/2026-08-CERN_T10/`
  (git-ignored); the collaboration's analysis repository cloned beside the
  research repository and wired to the data; its DSB1 `DiagDiff` table
  reproduced exactly.
- `dTpair` redefined as the experiment's diagonal difference,
  `(t0+t3)/2 − (t1+t2)/2` (the earlier average-of-differences form cancelled
  beam-position drift in one axis only). Histogram and column names unchanged.
- New `analysis/tb26_emulate.C` + `analysis/response_kernels.txt`: the
  experiment's algorithm, verbatim, on waveforms emulated from the stored
  photons; prints the EnergyScan and DiagDiff tables in the experiment's
  format. Pipeline-tested on the 1% light smoke files.
- Measured pulse shapes versus simulated photons: the simulated light is far
  slower than the data's (README "First finding", ROADMAP Discovery 19).

### 2026-09-11
- Created from `RADiCALsimSIMPLE`: upstream-only readout (downstream sensors
  removed, downstream fibre end open), run-time filament choice (LuAG:Ce or
  DSB1; EJ199 refused pending data), no lead glass, micro-channel-plate
  reference off by default, beam with Gaussian momentum spread, manifest
  energies 1 to 11 GeV, true-light default for cluster running.
- New observables `dTpair` (realizable, reference-free) and `tUpMean` (ideal
  reference); per-photon origin code replaces the two-way shifted/prompt tag.
- `analysis/tb26.C`: light yield, energy resolution, and timing versus energy,
  overlaid across materials.
- Smoke-tested locally for both materials (240 events at 5 GeV, 1% light):
  pipeline, origin tags, and analysis all work. One bug found and fixed: the
  LuAG:Ce emission table must extend to 800 nm (as DSB1's does), otherwise a
  rare red Cherenkov photon absorbed in the filament has no re-emission energy
  at or below its own and Geant4 aborts with a fatal wavelength-shifter
  exception. The shift absorption is now truly transparent above 500 nm too.
