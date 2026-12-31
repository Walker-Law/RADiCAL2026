> # DO NOT USE THE SIMULATED TIMING RESULTS BELOW: MADE WITH A FIXED DELAY
>
> Until 31 December 2026 this model delayed every photon shifted by the filament by exactly the decay
> time, instead of by a random decay (Geant4's default, which nobody had changed). Every simulated time and
> timing resolution quoted here comes from before the fix.
> The code is fixed now, but nothing has been rerun, and the saved outputs are the old ones.
> On the T10 DSB1 data the same mistake made the simulated timing resolution about two times too good.
> Not affected: energy resolution, light yield, position, and all measured data.
> Affected entries are marked [FIXED DELAY]. First-photon numbers that are pure Cherenkov light are not affected.

# RADiCAL roadmap — toward <10 ps, <10% σ_E/E, 1 mm position
*Rewritten 2026-08-02, continuously updated since. Every number is measured
from data on disk — sources noted inline. Supersedes the 2026-07-30 version
(in git history).*

**HEADLINE (updated 2026-08-16):**

> **[FIXED DELAY: timing not valid] Timing, realizable estimator:** under the electronics-free **5% constant fraction discriminator**
> (`dTcfd`) the light-transport resolution at 120 GeV, true light, is
> **≈ 28 ps** (direct f=0.5 point 28.2 ± 1.8 ps; ladder extrapolation
> 27.1 ± 2.5 ps; turnover floor B = 20.4 ± 5.8 ps, χ²/ndf = 0.42).
> **The old B = 8.24 ± 0.61 ps was an artifact of the retired first-photon
> estimator** (Discovery 11) — the <10 ps goal is NOT met by light transport alone
> under the estimator a real device uses.
>
> **Three independent escape routes were checked and all failed — this is
> now a settled conclusion, not an open question:**
> 1. **A cleverer estimator?** No. First photon (pure Cherenkov) beats the
>    constant fraction discriminator, but averaging over the early burst to
>    make it realizable either
>    hits the wrong photon population (Discovery 12) or is too energy-fragile to
>    trust (Discovery 14). Best found: 26 ps at 120 GeV, useless at 25 GeV.
> 2. **Is single-photon time resolution the real problem, so a better silicon photomultiplier would fix it?** No —
>    the opposite: `dTcfd` is **immune to single-photon time resolution smearing** (Discovery 14). 100 ps of single-photon
>    jitter moves it ~1 ps. The floor was never an electronics-noise
>    problem to begin with.
> 3. **Would a different beam energy help?** No — **B falls as energy
>    RISES** (Discovery 15, backwards from the original guess), only as E^−0.15,
>    so closing 28→10 ps needs ~3500 GeV. Not a lever.
>
> **Net: <10 ps is now purely a hardware-geometry question** (faster light
> path, thinner/prompt-collecting design), not an analysis or estimator
> question. The simulation's remaining timing role is testing hardware
> variants under `dTcfd`. Dispersion (Gap A9) was rebuilt and given a first
> check (+17%, 1.1σ, Discovery 17), but **a second independent check
> contradicts it** — opposite-sign shift, and an unrelated quantity moved
> by a similar amount (Discovery 18). The honest state: dispersion's real
> effect, if any, is currently smaller than sample-to-sample noise: open,
> not confirmed either way.
>
> **Energy: the <10% goal is MET in simulation.** The center E-type depth
> correction (Discovery 7 hardware, run 2026-08-03) brings σ_E/E at 120 GeV from
> 11.67% → **6.03%**, and every energy 10–120 GeV lands at 6.0–9.5%.
>
> **[FIXED DELAY: timing not valid] Most defensible single number:** 25 GeV at f = 1.0 — TRUE light, zero
> thinning, zero extrapolation — **σ_t = 35.5 ± 1.9 ps** (5% constant fraction discriminator, fiducial;
> the 34.5 ± 2.2 first quoted came from `scan.C` before its binning fix, Discovery 13).

Three flips in a week: the light side went from "solved" (8 ps) to "broken"
(28 ps, Discovery 11) to "broken and confirmed unfixable by estimator/electronics/
energy tricks" (Discovery 14, Discovery 15) — while the energy goal, which looked blocked,
turned out to be closed all along (Gap A8). Everything below is organized
around that. One open systematic remains before ~28 ps itself is fully
trusted: chromatic dispersion — rebuilt, but whether it actually moves
anything is unresolved (Discovery 17 suggested a shift; Discovery 18's
independent check contradicts it) — Gap A9/A9b.

---

## 1. Where we stand

| dataset | events | state |
|---|---|---|
| SIMPLE 15k × 6E (curiosity) | 15000/E | on Mac — production reference (pre-constant-fraction-discriminator schema) |
| Wrap tyvek 2.5k × 6E | 2500/E | on Mac — wrap verdict complete |
| Light-scan ladder, 6 rungs × {25,120} | 200–2000/pt | on Mac — dTwls-era floor (superseded by Discovery 11) |
| **constant fraction discriminator ladder, 6 rungs × 120 GeV** | 500/pt | on Mac — **dTcfd floor measured**, full waveforms |
| **Run A: 120 GeV f=0.5** | 800 | on Mac — direct floor point + waveforms |
| **Run B: 25 GeV f=0.3, f=1.0** | 1500 each | on Mac — TRUE-LIGHT timing + waveforms |
| **centerE: 6E × 5000** | 5000/E | on Mac — energy depth-correction, goal met |
| **25 GeV constant fraction discriminator ladder, 7 rungs (f=1e-3…1.0)** | 500–1500/pt | on Mac — **DONE 08-09**, B(25 GeV) measured (Discovery 15) |
| 10 GeV / 5 GeV constant fraction discriminator ladders | — | **not run** — planned in Section 4b but the chain crashed after only 25 GeV finished; deprioritized since Discovery 15 already shows energy isn't a lever (lower E only gets worse) |
| **dispersion_check, 120 GeV, f=0.01** | 500 (+ 50 discarded) | on Mac — **DONE 08-16**: +17% shift versus the pre-dispersion rung, 1.1σ (Discovery 17); the 50-event first attempt was unusable and discarded, not reported |
| **fscan25, 25 GeV, f=0.01/0.1/0.5** | 500/500/250 | on Mac — **DONE 08-19**: timing-vs-f trend as expected, but the dispersion re-check contradicts Discovery 17 (Discovery 18) — Gap A9's effect is unconfirmed, not closed |
| archives | — | 5k SIMPLE, 10k 3-branch, DSB+firstsim frozen in `archive/` |

**[FIXED DELAY: timing not valid] Production reference (15k, fiducial, dTwls):** σ_t = 26.2 ± 0.4 ps @120 GeV
(at f=1e-2); σ_E/E = 46.9%/√E ⊕ 7.82% (fit ≤50 GeV), best **10.56% @100 GeV**,
11.03% @120; 100% timing efficiency; σ_x ≈ 0.33 mm @120 GeV (probe).

**The ladder above is the ORIGINAL dTwls-era 120 GeV ladder** (Discovery 8's now-
superseded 8.24 ps fit) — kept here only as the historical record of what
first showed a turnover existed. For the current, trusted numbers use the
constant-fraction-discriminator-era ladders: 120 GeV (Discovery 11, B=20.4±5.8 ps) and 25 GeV (Discovery 15, B=32.8±2.4
ps).

---

## 2. Discoveries (cumulative)

**Discovery 1. Beam-acceptance pathologies buried the physics.** Central hole (σ/E=82%
for r<1 mm), corner holes, tile misses (5.4%) averaged into a flat ~31%
"resolution". Fiducial cut (>1.5 mm from any hole, r<3.5 mm, ~37% keep) +
5% Pb-glass containment veto → 100% timing efficiency and 1/√E scaling.

**Discovery 2. All-light first-photon timing is multi-modal at thinned light.** 1% of
photons are prompt Cherenkov arriving ~10 ns early; at f=1e-2 whether a corner
catches one is a coin flip → 5-spike comb. Fixed by the process-tagged
`dTwls` estimator + a multi-modality guard.

**Discovery 3. [FIXED DELAY: timing not valid] Wrap verdict (valid, both axes).** Tyvek on 4 side faces: **+133–137%
light**, **σ_t −12% to −31%**, energy resolution unchanged (±1.5%).

**Discovery 4. Position goal effectively met.** σ_x = 0.61/0.38/0.33 mm at 10/50/120 GeV
*at 1% light* — 3× under the 1 mm goal, and it only improves with more light.

**Discovery 5. [FIXED DELAY: timing not valid] First-photon timing does NOT obey 1/√N — it beats it.** The σ_t²=A²/f+B²
model was rejected outright (χ²/ndf 30, 23): σ_t·√f *fell* monotonically,
impossible for that model with any B²≥0. Cause: `dTwls` is a **minimum** of N
photon times — an order statistic, not a mean. Measured exponent **q = 1.41 ±
0.05** (σ_t ~ f^−1.41/2 in amplitude terms), far steeper than the naive 0.5.
This is a publishable methodological result in its own right.

**Discovery 6. Light-yield sanity passed.** Npe linear in f to 0.2–1.1% over a 300×
lever; true-light yield ~60 pe/MeV deposited, inside DSB's 50–90 band. The
optical model is not obviously over-collecting.

**Discovery 7. Center E-type capillary wired end-to-end** — geometry overlap-clean,
`NpeCenter` > corner `Npe` as expected, `scan.C` computes the window/full-length
ratio depth-proxy automatically. **Never run in production** — that is D-tier
work now queued (Section 4 Run D).

**Discovery 8. [FIXED DELAY: timing not valid] THE FLOOR, MEASURED — since superseded by Discovery 11 (the number was
estimator-specific, not physical).** Once rungs existed on *both* sides of the σ_t·√f
minimum, the 3-parameter model σ_t = √(C·f^−q + B²) became identifiable:
**B = 8.24 ± 0.61 ps at 120 GeV, χ²/ndf = 2.71.** Before the turnover existed
the same fit was degenerate (χ²/ndf 8–13). The fit is now in `lightscan.C`,
guarded so it only speaks with ≥2 confirmed rises AND χ²/ndf < 5.

**Discovery 9. [FIXED DELAY: timing not valid] A fixed-binning bug nearly faked a result.** The 200-event emergency rung
first reported `22.5 ± 42.1 ps` — the code forced 300 bins regardless of
statistics, so the core fit diverged on a near-empty histogram. Adaptive
binning (~8 events/bin, clamped [20,300]) recovered the correct **7.5 ± 1.1 ps**
and flipped the fit from failing to passing. A >30% relative-error guard now
excludes such points from turnover verdicts. **Lesson: a bad histogram can
masquerade as a precise measurement — guard the histogram, not just the model.**

**Discovery 10. Architecture pivot: from "pick an estimator" to "record everything"
(2026-08-02).** `dTwls` — first-photon-per-corner — is an order statistic
(Discovery 5) and, at thinned light, was shown by Discovery 2 to go multi-modal. Rather than
patch estimator #3, the simulation was rebuilt as a **light recorder**: every
detected photon's arrival time, silicon-photomultiplier end, and wavelength-shifted-versus-prompt tag is now
stored unconditionally (`phT`/`phId`/`phWls`, no flag, no opt-in — this used
to require `RADSIMPLE_STORE_PHOTON_TIMES=1`, now removed), and the simulation
computes exactly one in-simulation trigger from it: an electronics-free
**5% constant fraction discriminator** (`dTcfd`) — the arrival time of the `⌈0.05N⌉`-th photon at each
silicon-photomultiplier face, via `std::nth_element`. This is the direct light-level analog of
the real test-beam's own 5% constant fraction discriminator convention, so simulated and real timing
numbers are comparable for the first time. Every other estimator (first-
photon, Nth-photon, alternate constant-fraction-discriminator fractions, single-photon-time-resolution-smeared variants) is now
a `TTree::Draw` on the stored waveform, offline, no rerun. Consequence:
**B = 8.24 ps (Discovery 8) was measured on the retired `dTwls` and must be
re-derived on `dTcfd`** before it can be called final — Gap A1c, Section 4 Run C.

**Discovery 11. [FIXED DELAY: timing not valid] THE 8.24 ps FLOOR DID NOT SURVIVE THE ESTIMATOR SWITCH (2026-08-04,
Section 4 campaign results).** Under `dTcfd` the 120 GeV ladder gives **B = 20.4 ±
5.8 ps** (q = 0.90 ± 0.07, χ²/ndf = 0.42, clean 4-rise turnover), the linear
A/B fit predicts true-light **σ_t = 27.1 ± 2.5 ps**, and the direct f=0.5
run confirms it: **28.2 ± 1.8 ps**. The scaling exponent flipped to the
*other* side of naive photon counting (σ_t ~ f^−0.40 versus first-photon's
f^−0.7): a quantile improves *slower* than √N. So the old 8.24 ps was a
property of the minimum-of-N statistic, not of the light. At 25 GeV, true
light, measured directly with zero extrapolation: **σ_t = 34.5 ± 2.2 ps**
(still photostatistics-limited — f=0.3→1.0 was still improving steeply, so
the 25 GeV floor is below this). Light transport under a realizable
estimator sits at ~28 ps at 120 GeV: **the <10 ps goal is not met by light
alone**, and estimator/correction engineering on the stored waveforms is
now the timing critical path.

**Discovery 12. [FIXED DELAY: timing not valid] The offline fraction scan (`analysis/cfdfrac.C`, on stored
waveforms — zero cluster time) mapped the whole estimator landscape:**

| estimator (120 GeV, f=0.5) | σ_t (ps) | prompt share below threshold |
|---|---|---|
| first photon | 18.1 ± 1.2 | 100% — pure Cherenkov |
| 0.5–2% quantile | unstable/bimodal | 9–35% — the prompt-versus-wavelength-shifted-light transition zone |
| **5% constant fraction discriminator (the in-simulation trigger)** | **30.7 ± 2.4** | **3.7% — safely wavelength-shifted light** |
| 10% / 20% | 35.8 / 45.0 | 1.9% / 1.0% |

Three findings: **(a) Gap A1b is answered — the 5% threshold does NOT fire on
the Cherenkov precursor** (≈4% prompt contamination, at both 120 and 25
GeV); the back-of-envelope worry was wrong in the safe direction. **(b) 5%
is near-optimal among stable wavelength-shifted-light-side fractions** — going lower hits the
bimodal transition zone (the Discovery 2 comb, resurfacing at the quantile level).
**(c) The first photon is pure Cherenkov and *beats* the constant fraction discriminator** (18 ps at
120 GeV, 25 ps at 25 GeV). Not realizable as a single photon (single-photon time resolution ~60 ps),
but at true light the prompt cluster is ~10³ photons/end — a constant fraction discriminator *within
the Cherenkov cluster* would average enough of them to beat the single-photon time resolution smearing, and is
computable offline from `phT`/`phWls`. That was the one identified path
back toward ~20 ps or below without touching electronics — **tested in
Discovery 14: it mostly does not survive.**

**Discovery 13. [FIXED DELAY: timing not valid] Discovery 9 recurred in `scan.C` (2026-08-04).** Its timing fit had a fixed
400-bin/±3 ns histogram; on the 293-fiducial-event Run A it quantized the
core and reported 48.9 ± 9.8 ps where the true value was 30.7 ± 2.4 (caught
because the stored-column refit and the waveform recomputation in
`cfdfrac.C` agreed with each other and disagreed with `scan.C`). Now
adaptive (~8 events/bin, clamped [20,300]) like `lightscan.C`; the 15k
production numbers reproduce exactly. **Lesson upgraded: every fit macro
gets adaptive binning the day it's written, not the day it fails.**

**Discovery 14. [FIXED DELAY: timing not valid] Single-photon time resolution is harmless to the constant fraction discriminator, and Cherenkov-cluster timing dies on
contact with data (2026-08-08, `analysis/sptr_est.C` — all offline, zero
cluster time).** Gaussian-smeared every stored photon time and re-derived
every estimator at single-photon time resolution = 0/30/60/100 ps:

| estimator, σ_t (ps) | 120 GeV f=0.5, single-photon time resolution 0 → 60 | 25 GeV TRUE light, single-photon time resolution 0 → 60 |
|---|---|---|
| **5% constant fraction discriminator (recomputed)** | **30.7 → 30.8** | **35.5 → 37.3** |
| all-event Cherenkov mean (truth) | ~3700 (wrong population) | ~5600 (wrong population) |
| pre-wavelength-shifted-light burst mean (truth ceiling) | 47.6 → 47.3 | 89.0 → 87.7 |
| mean of first 10 photons | 22.3 → 26.1 | 136.1 → 140.7 |

Four verdicts. **(a) Gap A3 is answered: the constant fraction discriminator is immune to single-photon time resolution smearing** — even 100 ps
of single-photon jitter moves it by ~1 ps, because a quantile of ~10³–10⁴
photons averages the noise away. The ~28–31 ps light-side number stands
as-is in front of a real silicon photomultiplier. **(b) Naive cluster averaging fails for a
reason worth remembering:** averaging only reduces noise when every sample
measures the *same* thing. The Cherenkov tag spans the whole shower
duration (late-shower Cherenkov → ns-scale spread), and any early *window*
(fraction- or count-based) that reaches past the true prompt spike mixes
two populations and inherits the wider one's variance. **(c) The one
partial survivor:** mean-of-first-~10-photons beats the constant fraction discriminator at 120 GeV
(26 versus 31 ps, robust to single-photon time resolution) — but collapses at 25 GeV (140 ps), because the
prompt cluster shrinks with energy and K=10 over-reaches it. An
energy-dependent estimator that needs per-configuration tuning is not a
result to build on. **(d) Gap A1d is closed, negative: no realizable estimator
found below ~26 ps at 120 GeV, and none that generalizes across energy.**
Light transport + estimator cleverness ends at ~28–31 ps (120 GeV) /
~35–37 ps (25 GeV, true light, single-photon time resolution 60). Getting under 10 ps is now
squarely a *hardware* question (faster light path — thinner window,
prompt-light collection, faster wavelength-shifting material), not an analysis question.

**Discovery 15. [FIXED DELAY: timing not valid] B(E) RUNS THE WRONG WAY — low energy is WORSE (2026-08-09).** The
25 GeV constant fraction discriminator ladder (5 local rungs f=1e-3…1e-1, joined to the existing f=0.3
and f=1.0 Run B points → 7 rungs spanning 3 decades) turns over cleanly:
**B = 32.8 ± 2.4 ps** (q = 1.12 ± 0.05, χ²/ndf = 0.83), linear A/B fit
29.0 ps, and the **direct f=1.0 true-light point 35.5 ± 1.9 ps** — three
methods agreeing. Against 120 GeV's B = 20.4 ± 5.8 / direct 28.2 ± 1.8 ps:
**the floor FALLS with energy**, the opposite of Gap A2's stated
expectation ("B should GROW with E — deeper shower, more path spread, so
low-E may be better"). That reasoning was wrong: B is not set by fixed
path-length geometry but by **shower-to-shower fluctuation in the light
emission profile**, which averages down as particle multiplicity grows.
More energy → more particles → more reproducible pulse → lower floor.

**The scaling is shallow, and that closes a door.** Direct points give
B ~ E^−0.15; the turnover fits give E^−0.30. Even at the steeper exponent,
reaching 10 ps from 28 ps at 120 GeV needs ~3500 GeV. **No achievable beam
energy closes the timing gap** — energy is not a lever, and CMS-relevant
energies are *below* our best measured point, that is, worse than 28 ps.

**Discovery 16. [FIXED DELAY: timing not valid] The turnover guard was counting the wrong thing (2026-08-09).**
`lightscan.C` claimed "≥2 **consecutive** rises" but counted rises
*anywhere* in the sequence. The 5-rung 25 GeV ladder — σ_t·√f = 22.7, 20.6,
23.1, 18.6, 19.2 — that is, **flat within errors**, dn/UP/dn/UP scatter — scored
"2 rises", passed the guard, and printed **B = 18.8 ± 30.7 ps: a 163%
relative error reported as a measurement.** Two fixes: rises must now be
an unbroken run, and B is suppressed unless its own relative error clears
the same 30% bar the input points must clear. Re-verified: the 5-rung
ladder now correctly says "possible turnover (1 rise)", while the 7-rung
25 GeV and 6-rung 120 GeV verdicts are unchanged (see Discovery 15 above for the
correct 7-rung result this guard now protects). **This is Discovery 9's lesson
recurring a third time** (after `scan.C`'s fixed binning, Discovery 13) — and the
first time the failure was in a *guard* rather than a fit. Guards need
their own regression tests; a guard that never fires looks identical to a
guard that works.

**Discovery 17. [FIXED DELAY: timing not valid] Chromatic dispersion measurably shifts the timing spread,
direction as predicted — magnitude at the floor itself still open
(2026-08-15/16).** Rebuilt `RADiCALsimSIMPLE` with the Sellmeier curves
prepared for Gap A9 (Malitson quartz; an effective single-pole LYSO curve
anchored to phase index n(420)=1.82 and group index n_g(420)≈1.95; a
renormalized wavelength-shifting-material curve) — first clean build of
that source, confirmed with `make` before any run. Same-configuration
comparison, 120 GeV, f=0.01 (standard production thinning), 500 events,
`dTcfd`:

| | σ_t (ps) | source |
|---|---|---|
| pre-dispersion (flat RINDEX) | 99.7 ± 8.1 | the Discovery 11 ladder, same rung |
| with dispersion | 116.9 ± 12.9 | this check, 500 events, 30.6% fiducial keep |

**+17% (+17.2 ps), in the predicted direction** — dispersion adds a
chromatic-spread mechanism the flat tables structurally could not produce
— but at only **1.1σ significance** (combined error 15.2 ps): real-looking,
not proven at this statistics.

**A first attempt at this same check used only 50 events and had to be
discarded.** It returned 180.6 ± 108.9 ps — a 60% relative error, with the
light-yield fit even worse (23.15 ± 52.18%, error bigger than the value) —
off only ~16 fiducial events. **This is the fourth time this project has
hit the small-statistics trap**, after Discovery 9 (the binning bug),
Discovery 13 (`scan.C`'s recurrence), and Discovery 16 (the turnover
guard's recurrence). This time is different in kind: the standing
discipline (Section 6) worked as intended — the bad number was visibly
bad (its own error bar said so) and was discarded before being used for
anything, rather than silently reported as a result.

**What this does and does not establish.** f=0.01 is deep in the
photostatistics-dominated part of the curve, not the near-true-light
regime (f≥0.5) where the actual ~28 ps headline floor (B) was measured. A
confirmed shift at a thinned rung is real evidence that dispersion
matters, but it is not yet a measurement of how much B itself moves.
Closing that is Gap A9b: rerun the direct f=0.5 point (or the full 120 GeV
ladder) with dispersion enabled.

**Discovery 18. [FIXED DELAY: timing not valid] A second, independent check does NOT confirm Discovery
17 — dispersion's effect is smaller than sample-to-sample noise at this
statistics, and the direction isn't even consistent (2026-08-19).** Ran a
three-point f-scan at 25 GeV (f = 0.01, 0.1, 0.5; 500, 500, 250 events) on
the dispersion-enabled build, purpose-built macro `analysis/fscan25.C`
(same cuts and two-pass core-fit convention as `scan.C`, so it's directly
comparable). The f=0.5 rung took 26.4 hours locally — one of 250 events
ran essentially alone for most of that time while the other seven worker
threads sat idle, a live example of Gap A6 (no photon-budget cap): one
unusually large shower can dominate a run's wall-clock time.

Timing fell steeply with more light as expected — 201.0 ± 13.8 ps → 76.3
± 5.1 ps → 35.6 ± 4.2 ps across f = 0.01 → 0.1 → 0.5 — and energy
resolution stayed roughly flat (12–14%), both consistent with the
established physics. But re-deriving the pre-dispersion 25 GeV baseline
*with `scan.C`'s own cuts* (not `lightscan.C`'s, which turned out to skip
the Pb-glass containment veto entirely — caught before trusting the
comparison) gave a genuinely confusing result:

| f | no dispersion | with dispersion | shift |
|---|---|---|---|
| 0.01 | 284.2 ± 42.0 ps | 201.0 ± 13.8 ps | **−29%, 1.9σ — DECREASE** |
| 0.1 | 64.8 ± 5.6 ps | 76.3 ± 5.1 ps | **+18%, 1.5σ — increase** |

Two f values, opposite-sign shifts. The decisive piece of evidence that
this is noise, not physics: the Npe-based energy resolution — a photon
*count*, which chromatic dispersion of arrival *time* has no mechanism to
touch — also shifted by a comparable amount at f=0.1 (10.44% → 12.64%,
1.5σ). Dispersion cannot cause that. The only honest read is that two
independent 500-event samples, different random seeds, differ from each
other by about this much just from ordinary shower-to-shower statistical
fluctuation — and that fluctuation is comparable to or larger than
whatever the true dispersion signal is. **Discovery 17's +17%, 1.1σ
result is not confirmed by this second test; if anything, this shows the
true effect is noisier and less settled than one measurement could say.**

**The path to actually resolving this:** brute-force independent samples
at this size can't separate a several-percent optical effect from
shower-to-shower variance. A **paired comparison** — identical random
seed for the dispersion-on and dispersion-off runs, so the same shower
develops both times and only the optical transport differs — would
cancel the dominant noise source and need far fewer events to reach the
same statistical power. That's the right next move if this is worth
pinning down precisely, rather than more brute-force statistics at
independent seeds.

---

## 3. Accuracy gaps, ranked by how much they now matter

The old framing here was "B = 8.2 ps, only ~1.8 ps of headroom." That's
gone (Discovery 11) — the real number is B ≈ 20–33 ps depending on energy, and
estimator, single-photon-time-resolution, and energy fixes are all exhausted (Discovery 14, Discovery 15). Most of Gap A1's
children below are now CLOSED; Gap A9/A9b (whether dispersion moves
anything, and if so how much) is the one open systematic standing
between "~28 ps" and a fully trusted number — genuinely open, not just
unmeasured (Discovery 17 versus Discovery 18).

| # | gap | why it matters NOW | cost to close |
|---|---|---|---|
| **Gap A1** | ~~Estimator choice~~ **CLOSED BY ARCHITECTURE, 2026-08-02.** Was: `dTwls` = first photon, a minimum of ~9×10⁵ photons at true light — an extreme-value statistic no real device reproduces. Now: the simulation stores every photon (`phT`/`phId`/`phWls`, always on) and computes an electronics-free **5% constant fraction discriminator quantile** (`dTcfd`) instead — the direct light-level analog of the test-beam's own 5% constant fraction discriminator convention. See `RADiCALsimSIMPLE/README.md` "The light chain". | Was possibly the largest systematic in the whole result. | **Done** — no further run needed; every run from now on produces this automatically. |
| **Gap A1b** | ~~Is the 5% threshold safe?~~ **ANSWERED 2026-08-04 (Discovery 12): yes.** Prompt contamination below the 5% threshold is ≈4% at both 120 and 25 GeV — the constant fraction discriminator times on wavelength-shifted light, not Cherenkov. The transition zone is at 0.5–2%, and it is unstable there — do not lower the fraction into it. | Was the one question that could flip the timing story. | **Done** (`analysis/cfdfrac.C` on stored waveforms). |
| **Gap A1c** | ~~Does B = 8.24 ps survive `dTcfd`?~~ **ANSWERED 2026-08-04 (Discovery 11): no.** True-light 120 GeV under the 5% constant fraction discriminator is ≈28 ps (three independent routes agree). 8.24 ps was the order-statistic artifact. | The headline number changed: light alone no longer meets <10 ps. | **Done** (constant fraction discriminator ladder + Run A). |
| **Gap A1d** | ~~Cherenkov-cluster timing~~ **ANSWERED 2026-08-08 (Discovery 14): mostly no.** Best realizable variant (mean of first ~10 photons) gives 26 ps at 120 GeV and survives single-photon time resolution smearing, but collapses to 140 ps at 25 GeV — energy-fragile, not a foundation. No estimator found below ~26 ps. | The last identified analysis-side path under ~20 ps is closed; <10 ps is now a hardware question. | **Done** (`analysis/sptr_est.C`). |
| **Gap A2** | ~~B(E)?~~ **ANSWERED 2026-08-09 (Discovery 15): B falls with energy, shallowly.** 25 GeV B = 32.8 ± 2.4 ps versus 120 GeV B = 20.4 ± 5.8 ps; B ~ E^−0.15…−0.30. The gap's own stated expectation (B grows with E) was backwards. | **Energy is not a lever** — closing 28→10 ps would need ~3500 GeV, and real running is below 120 GeV, that is, worse. | **Done** (7-rung 25 GeV ladder). |
| **Gap A3** | ~~Single-photon time resolution (~60 ps single-photon jitter)~~ **ANSWERED 2026-08-08 (Discovery 14): harmless to the constant fraction discriminator.** Even 100 ps of single-photon time resolution jitter shifts `dTcfd` by ~1 ps (quantile of ~10³–10⁴ photons). The light-side numbers stand unchanged in front of a real silicon photomultiplier. | The largest feared electronics term costs ~nothing at the trigger level. | **Done** (`analysis/sptr_est.C`). |
| Gap A4 | **Silicon photomultiplier saturation.** ~9×10⁵ photons on 5676 microcells = ~20× oversubscribed at true light. | Kills the true-light *energy* number. Timing is largely immune to the EARLY photons that set a 5% quantile — worth stating explicitly rather than assuming. | code + rerun |
| Gap A5 | **Photon detection efficiency as a function of wavelength flat at 0.36.** DSB uses the real MicroFJ curve. Blue Cherenkov versus green wavelength-shifted light are detected at different efficiencies → changes the population mix that sets where the 5% threshold lands (Gap A1b). | Moderate — shifts the prompt-versus-wavelength-shifted-light balance. | code + rerun |
| Gap A6 | **No photon budget cap.** DSB caps at 4M/event; SIMPLE has none. At f=1, 120 GeV that is ~5×10⁸ photons/event, and now EVERY one of them gets pushed into the waveform vectors (more memory pressure than before, not less). | Practical: an f→1 run may run out of memory, more so now than pre-08-02. Mitigated by choosing f=0.5 (Section 4) and smoke-testing first. | small code change if needed |
| Gap A7 | Single module ≠ 3×3 array (the papers' goal geometry) | **Needs your scope decision.** | large |
| **Gap A9** | ~~No chromatic dispersion~~ **REBUILT, EFFECT UNCONFIRMED (2026-08-16/19).** Was: LYSO/DSB1 `RINDEX` flat → zero chromatic arrival-time spread. Now: rebuilt with Sellmeier curves. First check (Discovery 17, 120 GeV/f=0.01) suggested +17%, 1.1σ; a second independent check (Discovery 18, 25 GeV/f=0.01 and f=0.1) gave inconsistent-direction shifts and an unrelated quantity (energy resolution) shifted by a comparable amount — evidence the signal is smaller than sample-to-sample noise at 500-event statistics. | Whether dispersion measurably changes anything is now genuinely open, not just unmeasured. | **Rebuild done; the physics question is not.** Needs a paired same-seed comparison (Discovery 18), not more independent-seed statistics. |
| **Gap A9b** | **Does dispersion move the ~28 ps floor itself, and by how much?** Still fully open — now blocked behind Gap A9 itself being unresolved, not just behind reaching the floor regime. | The last open systematic standing between "~28 ps" and a fully trusted headline number. | Once Gap A9 is resolved with a paired-seed test, rerun at the floor regime (f≥0.5) the same way. |
| Gap A8 | ~~Fixed 15 mm wavelength-shifting window energy turn-up~~ **CLOSED 2026-08-04:** the center E-type depth correction (ratio NpeCenter/Npe, both real silicon-photomultiplier sums, no truth) takes 120 GeV from 11.67% → **6.03%**; all of 10–120 GeV lands at 6.0–9.5%. Only 5 GeV (13.2%) stays over 10%. | The <10% energy goal is met in simulation. | **Done** (centerE run + `scan.C`'s built-in correction). |

---

## 4. [FIXED DELAY: timing not valid] The two-day campaign (2026-08-02 → 08-04) — **✅ COMPLETED 2026-08-04**

**All four runs finished on curiosity and are analyzed. Outcomes:**

| run | result | verdict |
|---|---|---|
| **C** constant fraction discriminator ladder | B = 20.4 ± 5.8 ps, true-light σ_t = 27.1 ± 2.5 ps | 8.24 ps refuted (Discovery 11) |
| **A** 120 GeV f=0.5 | σ_t = 28.2 ± 1.8 ps direct | confirms the ladder |
| **B** 25 GeV f=1.0 | σ_t = 34.5 ± 2.2 ps at TRUE light | most defensible number |
| **D** centerE | σ_E/E 11.67% → 6.03% @120 GeV | **energy goal met** (Gap A8) |

Plus two offline products: the fraction scan (`cfdfrac.C`, Discovery 12) and the
`scan.C` adaptive-binning fix (Discovery 13). The plan below is kept for the record.

**⚠️ CURIOSITY ONLY — perseverence is shut down.** The campaign therefore runs
**serially on one cluster**: ~40 h of work into a ~48 h window, no slack for a
failed run to be re-done. That makes *ordering* the critical decision.

**Run order is by value-per-hour, cheapest-and-most-unblocking first**, so that
if the cluster dies partway we lose the least:

| order | run | hours | cumulative | why this position |
|---|---|---|---|---|
| 0 | smoke test (3 ev) | 0.03 | — | Gap A6 memory risk is untested; 2 min of insurance before committing 14 h |
| 1 | **C** constant-fraction-discriminator-ladder validation | ~8.2 | 8.2 | **Cheapest thing that can invalidate the headline number.** Answers Gap A1c (does B=8.24 ps survive under `dTcfd`?) and Gap A1b (does the precursor cross the 5% threshold?) together |
| 2 | **D** center E-type | 4.7 | 12.9 | Cheap, and the *only* thing blocking the energy goal |
| 3 | **B** 25 GeV ladder | 14.8 | 27.7 | New physics: true light + B(E), now natively on `dTcfd` |
| 4 | **A** 120 GeV f=0.5 | 14.6 | 42.3 | Confirms a number we already have a fit for — most expendable if time runs out |

Sized from measured throughput: **wall seconds ≈ 1.095 × f × N_events × ΣE_GeV**
(fits every rung run so far to ~10%). ~42.3 h into the ~48 h window leaves
~6 h slack — tighter than before (the constant-fraction-discriminator-ladder rerun costs real cluster
time; it isn't free the way the old photon-dump run was), but every run
below now produces the full waveform automatically, so nothing here needs
a special flag anymore.

### Run A — the floor, measured directly [~14.6 h]
**f = 0.5, 120 GeV, 800 events.** At f=0.5 the photostatistics term contributes
only **1.8%** in quadrature — this measures B essentially *directly*, with no
model extrapolation at all. Chosen over f=1.0 deliberately: f=1.0 buys only 1.1
percentage points more (0.7% versus 1.8% excess) for **double** the cost and double
the out-of-memory risk (5×10⁸ versus 2.5×10⁸ photons/event, against no budget cap
— Gap A6).
Now reads `dTcfd` automatically (no flag needed) — this is a second,
independent cross-check of whatever Run C finds.
- **Success:** σ_t(dTcfd) lands close to Run C's fitted B → confirms the floor
  under the realizable estimator, independent of the fit.
- **Failure mode to watch:** if it lands far off, trust the direct point over
  the fit and re-derive B from Run C's rungs alone.
- ⚠️ **Smoke-test first** (3 events, ~2 min) — Gap A6 means this is untested territory.

### Run B — B(25 GeV), and TRUE LIGHT for free [~14.8 h]
**f = 0.3 (1500 ev, 3.4 h) then f = 1.0 (1500 ev, 11.4 h), 25 GeV only.**
At 25 GeV, **f = 1.0 IS true light — zero thinning, zero extrapolation** — and
costs only 11 h because cost scales with E. This is the single most defensible
timing number the project can produce, and — same as every run now — it comes
with the full waveform and `dTcfd` for free, extending the B(E) question (Gap A2)
onto the *validated* estimator rather than the retired one.

### Run C — constant-fraction-discriminator-ladder validation [~8.2 h] ← *best value per hour*
**120 GeV, the same 6 rungs as the original ladder (f = 0.001, 0.003, 0.01,
0.03, 0.1, 0.3), 500 events/rung**, on current (waveform-always-on) code —
no flag needed. This directly answers the two gaps the constant-fraction-discriminator switch opened:
- **Gap A1c:** refit σ_t(dTcfd)·√f across the 6 rungs the same way Discovery 8 did for
  `dTwls`. If B comes out near 8.24 ps, the headline number survives the
  estimator switch; if not, `dTcfd` is now the number that counts.
- **Gap A1b:** at the top two rungs (f=0.1, 0.3 — closest to true light), pull
  the raw `phT`/`phWls` waveform and check directly whether the prompt-
  Cherenkov precursor's peak rate crosses the 5% threshold before the
  wavelength-shifted-light bulk does. This is the one open question that
  could most change the
  timing story, and it needs real photons at high f to answer honestly.
This converts the largest remaining unknown — "does any of this still hold
under a realizable estimator?" — into a single, moderate-cost run.

### Run D — center E-type production sweep [~4.7 h]
**`RADSIMPLE_CENTER_ETYPE=1`, 6 energies, 5000 ev, f=1e-2.** Analysis is
already written (Discovery 7). Gives the silicon-photomultiplier-only depth correction that targets the
high-E energy turn-up (Gap A8) — the last blocker on the <10% goal.

### 4b. [FIXED DELAY: timing not valid] The local Mac campaign (2026-08-08 → 08-09) — **✅ DONE for the
question it was launched to answer**

**Both clusters are down until end of August** (perseverence permanently,
curiosity for the month). The Mac is now the only compute: 8 cores, 8 GB
RAM, ~12 GB disk free. Benchmarked at **1.5 core-s per event·GeV at
f=1e-2** (~3.7× faster per core than curiosity), which makes low-f ladder
work entirely feasible locally — an overnight run buys ~230k event·GeV.

**Launched 08-08 evening as a 3-energy serial chain** (25, then 10, then
5 GeV, 5-rung constant fraction discriminator ladders each). **In practice only 25 GeV ran**: the
terminal that launched it was closed without `nohup` protecting the outer
chain, which SIGHUP-killed the whole script mid-way through the 25 GeV
ladder's 5th rung. The single missing rung was relaunched properly
detached and finished 08-09; 10 GeV and 5 GeV were never reached and the
chain was not restarted for them (see below for why).

**Result: the question this was for — B(E), Gap A2 — is answered (Discovery 15).**
Joining the 5 local rungs to the existing f=0.3/f=1.0 Run B points gave a
clean 7-rung turnover: B(25 GeV) = 32.8 ± 2.4 ps, *higher* than 120 GeV's
20.4 ± 5.8 ps. Since B falls as E rises rather than the reverse, 10 GeV and
5 GeV would only confirm an even higher (worse) floor — informative for a
complete published B(E) curve, but not decision-relevant for the <10 ps
question, which is why they're marked deprioritized in Section 1 rather than
relaunched. A genuine analysis-macro bug (Discovery 16) was also caught and fixed
along the way, on the 5-rung 25 GeV data before the rescue rung landed.

Not feasible locally, regardless: true-light or f≥0.3 runs at 120 GeV
(days of wall time, GBs of waveform per run against 12 GB free). Those
wait for curiosity's return in September.

### Offline, free, no cluster (do while runs execute)
- **Position S-curve study** — formalize Discovery 4 into a defensible figure.
- **Pb-glass depth correction** on existing 15k data — corr(Npe, ePbGlass) =
  −0.65; ceiling says ~16.5% → ~11% at 120 GeV.
- **Estimator and single-photon-time-resolution analysis (Gap A3)** on ANY waveform-bearing file as soon as
  it lands — no longer specific to Run C, every run now carries `phT`/`phId`/
  `phWls`. Alternate constant-fraction-discriminator fractions, Nth-photon estimators, and single-photon-time-resolution smearing
  are all `TTree::Draw`-level offline work.

---

## 5. Gap analysis per goal

| goal | status | what closes it |
|---|---|---|
| **<10 ps** | **NOT met by light alone, and now confirmed robust to that conclusion**: ~28–31 ps at 120 GeV (5% constant fraction discriminator, immune to single-photon time resolution smearing per Discovery 14); 35–37 ps at 25 GeV true light, and B *rises* toward lower energy (Discovery 15). The old "MET at 8.2 ps" was the first-photon artifact (Discovery 11); estimator, single-photon-time-resolution, and beam-energy fixes are all exhausted (Discovery 14, Discovery 15). Chromatic dispersion's effect is unresolved — one check suggested it adds spread (Discovery 17), a second, independent check contradicts that (Discovery 18) — so ~28 ps carries an unquantified, unconfirmed-direction systematic (Gap A9/A9b). | **Hardware, not analysis**: faster light path — prompt-light collection, thinner/faster wavelength-shifting material, geometry. The simulation's remaining role: settle whether dispersion matters at all via a paired-seed test (Gap A9), then test hardware variants (for example window length, wrap) under `dTcfd`. |
| **<10% σ_E/E** | **MET in simulation (2026-08-04)**: 6.0–9.5% across 10–120 GeV with the center E-type depth correction (Gap A8, Discovery 7). | Done at the simulation level. Remaining: does it survive silicon photomultiplier saturation (Gap A4) and real photon detection efficiency (Gap A5)? |
| **1 mm position** | **MET in simulation** (0.33–0.61 mm, improves with light) | Formalize offline |

---

## 6. Standing discipline

- Fiducial always on; keep% always printed; multi-modality guard armed.
- **Any fit failing its χ² cut must refuse to print derived numbers** (learned
  from a `0.0 ± 3×10⁶ ps` near-miss).
- **Histogram binning must scale with statistics** (Discovery 9 — a fixed 300 bins faked
  a 22.5 ± 42.1 ps result on 82 events).
- Extrapolations must state their statistical model; **order statistics do not
  inherit mean-averaging rules** (Discovery 5).
- Non-standard runs use `RADSIMPLE_OUT_SUBDIR` so they cannot overwrite
  production rungs.
- Estimated completion times come from measured per-cluster constants only.
- **Check the error bar before trusting a low-statistics result** (Discovery
  17 — a 50-event check returned 180 ± 109 ps and was correctly discarded
  before use; the fourth time this project has hit the small-statistics
  trap, the first time the discipline caught it in real time instead of
  after the fact).

---

## 7. August 2026 CERN T10 beam test — simulation (started 2026-09-11)

**New goal.** Reproduce the configurations actually run at T10 in the last
week of August 2026 and compare the three corner-filament materials on light
yield, energy resolution, and timing resolution versus beam energy. The
readout was **upstream only** (the downstream sensors and their card were
removed), the beam was 1 to 11 GeV electrons, and there was no lead glass and
no timing reference in the analysis. Everything lives in
`simulations/Aug26TestBeam/` — its README is the full description.

**Decisions taken with the beam-test lead (2026-09-11):** same 14 × 14 mm
module, all four corners T-type with the 15 mm filament window left at the
20–30 GeV shower-max depth (LYSO plate 9, 40.4 mm; NIM A Fig. 7), centre hole empty, downstream end open, electrons
at the manifest energies (LuAG:Ce and DSB1 at 1, 3, 5, 7, 9, 11 GeV; EJ199 at
1, 3, 5, 7, 9 GeV), electronics-free light recorder with the stored waveform,
LuAG:Ce from literature values, EJ199 deferred until its properties are known,
true light (no thinning) on the cluster.

**Two things worth knowing before the results arrive.**
1. **Shower max is upstream of the filament window at these energies** —
   roughly 21 to 33 mm depth versus a 33 to 48 mm window. The window was not
   moved. The 120 GeV intuition about "light from shower max" does not
   transfer; the filament samples the falling edge of the shower.
2. **The timing observable had to change.** With one sensor per corner and no
   reference, the old down-minus-up difference does not exist. The realizable
   replacement is `dTpair`, the average of the two diagonal corner-pair
   differences (its spread is the single-corner resolution directly); the
   ideal-reference number `tUpMean` is kept as an upper bound.

**Status.** Built, smoke-tested for both materials locally (240 events at
5 GeV, 1% light): the pipeline, the per-photon origin tag, and the analysis
macro all work. One bug found and fixed on the way: the LuAG:Ce emission
table has to extend to 800 nm, as DSB1's does, or a rare red Cherenkov photon
absorbed in the filament has no legal re-emission energy and Geant4 aborts.
Cluster production (about 22 hours per material at true light) is the next
step. Placeholders that a measurement would replace: the beam spot (2.9 mm,
the H2 value), the counter positions (H2 spacings), and every LuAG:Ce optical
constant — the 60 ns decay time most of all, since it is 17 times DSB1's and
should dominate the timing comparison.

### 7b. Making the simulation comparable with the beam-test data (2026-09-14)

**The data and the collaboration's analysis are now local.** The 27 raw
waveform files (17 GB) live in `RADiCAL2026/data/2026-08-CERN_T10/`
(git-ignored) and the analysis repository `jwwetzel/radical-t10-2026` is
cloned at `~/Research/radical-t10-2026/` with its `data/download/` links
pointing at the raw files. Running its `DiagDiff.C` on the DSB1 runs
reproduced the published table byte for byte — the copy is complete and the
algorithm is understood.

**What the experiment actually measures (and the simulation did not).** The
experiment sees two digitised waveforms per corner (a fast high-gain chain
for timing, a slow low-gain chain for energy; CAEN DT5742 at 5 GS/s), and
its published numbers are: the *sum of the four low-gain peak amplitudes*
with a Gaussian core fit (energy), a *leading-edge crossing at 15% of the
low-gain-predicted high-gain peak* against an MCP reference (timing,
"srCFD"), and the reference-free *diagonal difference*
(mean of one diagonal corner pair minus mean of the other, halved). The
simulation's light-level quantities are not these. Two changes make them
comparable:
1. `dTpair` is now exactly the experiment's diagonal difference
   (`(t0+t3)/2 − (t1+t2)/2`; the earlier average-of-differences form
   cancelled beam-position drift in one axis only).
2. `analysis/tb26_emulate.C` turns every event's stored photons into the two
   waveforms per corner (impulse responses fitted to the measured pulse
   shapes, measured noise, clip wall and pulse placement) and then runs the
   experiment's functions verbatim, printing the EnergyScan and DiagDiff
   tables in the experiment's own format.

**Discovery 19 — [FIXED DELAY: timing not valid] the simulated light is far slower than the measured light
(2026-09-14, from pulse shapes alone, before any true-light run).** With one
electronics model shared by all three materials, the measured 7 GeV pulses
are reproduced only if 25–40% of the detected light is prompt (DSB1 39%,
LuAG 26%, EJ199 32% in a two-component model). The simulated DSB1 light is
4% prompt (99% of it is wavelength-shifted LYSO scintillation carrying the
40 ns decay) and the simulated LuAG light is 2% prompt (half of it the
filament's own 60 ns scintillation). Pushed through the fitted electronics,
the simulated pulses have tails the data does not have (residuals 0.19–0.21
of the peak versus 0.05–0.07 for the fitted light model), and the emulated
transfer ratio high-gain/low-gain — the experiment's "prompt-versus-slow
balance" — comes out about half the measured value for LuAG. This is the
first physics result of the comparison and it points at the light model
(prompt Cherenkov versus shifted scintillation), not at the electronics.
Untested candidates, in order: the filament's absorption length (too short
turns every Cherenkov photon into delayed shifted light), the LuAG:Ce
self-scintillation yield (25 000 photons per MeV is a bulk-crystal value),
and the LYSO-to-filament coupling. The true-light cluster runs plus the
emulation will settle the magnitude; the direction is already clear.

**Practical warning.** The Mac's data volume had about 1 GB free after the
move. True-light output with the stored waveform is roughly 3.4 GB per
material for the full energy ladder — it cannot be pulled here as is.

### 7c. First true-light comparison, LuAG:Ce (2026-09-14)

The LuAG:Ce ladder finished on curiosity (six energies, 2000 events each,
true light, about 29 hours) and was pulled to the Mac. DSB1 was never
launched — only `luag/` exists on the cluster — so this is a one-material
comparison for now, anchored on LuAG's own 5 GeV point (the gains belong to
the electronics card, which was the same at 29 V for every run from 13
onward, so any material's 5 GeV point can set them).

**Four emulator faults found and fixed by confronting the data**, each one
measured rather than guessed. They are recorded because each produced
plausible-looking numbers before it was caught:
1. *Pulse placement.* The light onset was at sample 22; the data's high-gain
   10% crossing sits at sample 41. The analysis takes its baseline from
   samples 0 to 39, so the pulse foot was being subtracted as baseline and
   amplitudes came out low (transfer slopes 1.3 to 1.5 against a measured
   2.69). Onset is now sample 38, one number for every material and energy —
   it is set by trigger and cable delays, not by the light.
2. *Noise size.* The white component of the baseline (6.6 mV) is not the
   baseline fluctuation. Measured in genuine miss events (Sum-LG below 300,
   nothing on the module), the high-gain baseline RMS is 16 to 22 mV, and
   because `pulseOf` takes the maximum over all 1024 samples this has an
   envelope of 287 to 359 ADC-equivalent — which is precisely what puts the
   125-to-270 intercept into the measured transfer fits and lets low-energy
   corners clear the 20 mV threshold guard. With the white value instead,
   almost no event had all four corners timed.
3. *Circular gain calibration.* With noise on, the noise envelope dwarfs the
   unscaled signal, so forcing the mean high-gain-to-low-gain ratio to the
   measured slope drove the signal gain DOWN until noise plus signal reached
   the target. Slopes collapsed to 0.6 and the timing became the noise
   crossing time — which looked like 300 ps agreement with the data. Gains
   are now fitted with the noise switched off.
4. *Mean-to-peak fudge.* Replaced by one measured iteration (fit, then
   rescale by target peak over fitted peak).

**Discovery 20 — [FIXED DELAY: timing not valid] the energy response agrees, the timing does not, by a
factor of 30 to 50.** With the gains fixed only at 5 GeV:

| E (GeV) | Sum-LG peak, sim | measured | intrinsic sigma_t, sim | measured |
|---|---|---|---|---|
| 3 | 1675 | 1686 | 505 ps | 259 ps |
| 5 | 2946 (anchor) | 2962 | 7140 ps | 223 ps |
| 7 | 4311 | 4814 | 10243 ps | 188 ps |
| 11 | 6928 | 5696 (purity caveat) | 10647 ps | 191 ps |

The response ladder is right to 0.7% at 3 GeV and 10% at 7 GeV with a single
anchor — the simulation's light YIELD and its linearity are sound. The
timing is not: the measured resolution improves with energy as
1/sqrt(E) while the simulated one gets *worse*, and the photon-level
estimator (the 5% quantile, no electronics at all) sits at 9.6 to 10.9 ns at
every energy, confirming the failure is in the light, not the waveform
model. The mechanism is visible in the jump between 3 and 5 GeV: as the
low-gain amplitude grows, the 15% threshold rises above the scarce prompt
light and the crossing lands on the 60 ns filament scintillation. In the
data the prompt fraction is 26%, so the threshold always sits on the fast
edge. This is Discovery 19 confirmed at true light, with a number on it, by
the experiment's own algorithm.

**What to try, in order.** The filament absorption length (too short converts
prompt Cherenkov light into delayed shifted light), the LuAG:Ce
self-scintillation yield of 25 000 photons per MeV (a bulk-crystal value,
and it supplies 42% of the detected light in the simulation), and the 60 ns
decay constant itself. None of these is measured for these filaments.

### 7d. Discovery 21 — [FIXED DELAY: timing not valid] DSB1 validates the whole chain; the failure is LuAG:Ce alone, and it corrects Discoveries 19 and 20 (2026-09-17)

Both materials ran to completion at true light on curiosity with the
Stokes-corrected optical tables (2000 events per energy, six energies each,
DSB1 2026-09-15/16 and LuAG:Ce 2026-09-16/17), were pulled to the Mac, and were
put through the beam test's own algorithm with `analysis/tb26_emulate.C`. The
gains are anchored on ONE number, the DSB1 5 GeV response, so every other
material, energy and width below is a prediction.

**DSB1 agrees with the measurement.** Response to within 5% at 3 GeV and 8% at
7 GeV. On the observable the experiment actually publishes — the
reference-included shower time — the agreement is -7%, +1%, 0% and +9% at 3, 5,
7 and 9 GeV. The reference-free intrinsic resolution comes out 2 to 3 times
BETTER in simulation than in data (94 versus 187 ps at 5 GeV), which is the
expected direction and a believable size for a model with no fibre defects, no
sensor non-uniformity, perfect alignment and no beam-position jitter.

**LuAG:Ce fails in two independent ways.** Its response is 2.0 to 2.4 times too
high at every energy above 1 GeV, and its intrinsic timing is 23 to 63 times
worse than measured (14108 versus 223 ps at 5 GeV). Both trace to one thing:
the light decomposition (`analysis/lightbudget.C`) shows the filament's OWN
scintillation supplies 57 to 63% of LuAG's detected photons, all of it at
60 ns, whereas DSB1's light is 98.6% wavelength-shifted with a 3.5 ns shifter.

**This corrects Discovery 19 and narrows Discovery 20.** Discovery 19 claimed
"the simulated light is far too slow" for BOTH materials, from a two-component
fit to mean pulse shapes that put the measured prompt fraction at 25 to 40% and
the simulated one at 2 to 4%. That argument does not survive: DSB1's simulated
light is 98.6% wavelength-shifted — so it necessarily carries LYSO's 36 ns decay
— and yet its timing now matches the measurement and is in fact optimistic. The
"prompt fraction" was a shape parameter of a chosen two-exponential
parameterisation, not a count of early photons, and it cannot be read as one.
Discovery 20's numbers were additionally taken with the pre-Stokes LuAG tables
and a mis-calibrated emulator (four faults, listed in 7c). The surviving,
narrower statement is Discovery 21: the light model is sound for DSB1 and wrong
for LuAG:Ce.

**The next test costs no cluster time.** Because every photon is stored with its
origin code, randomly discarding a fraction of the origin-3 (filament
self-scintillation) photons is statistically identical to having generated with
a proportionally lower `SCINTILLATIONYIELD`. So the 25000 photons/MeV figure — a
bulk-crystal literature value applied to a thin filament — can be scanned
offline against both the yield ratio and the timing. Removing it entirely would
put the simulated DSB1-over-LuAG photon ratio at about 1.75 against a measured
2.23 to 2.29 at 3 and 5 GeV, so it accounts for most but not all of the yield
gap; the remainder points at how much of LYSO's 420 nm light each filament
captures (`WLSABSLENGTH`, asymmetric between the two by inheritance, not by
measurement). If no single yield value reproduces both the ratio and the timing,
that is itself the result.

### 7e. Discovery 22 — [FIXED DELAY: timing not valid] LuAG:Ce diagnosed: two literature numbers, both contradicted (2026-09-17)

**The chain of cause.** The LuAG:Ce filament is 15 mm of a 6.73 g/cm3 ceramic, so
it absorbs 11.5 MeV of shower energy at 5 GeV — five times what DSB1's
1.05 g/cm3 filament absorbs in the same volume (2.3 MeV). At the literature
yield of 25000 photons/MeV that generates 2.9e5 self-scintillation photons, of
which 6.7% are collected (measured, and constant to 1% across all six
energies). The result is that **59% of all detected LuAG light is the filament's
own scintillation, every photon of it on a 60 ns decay** — against DSB1, whose
light is 98.6% wavelength-shifted through a 3.5 ns shifter.

**The offline scan** (`analysis/tb26_emulate.C`, new `filScale` argument;
discarding a fraction of origin-3 photons is statistically identical to
generating with a proportionally lower `SCINTILLATIONYIELD`). LuAG at 5 GeV,
measured targets response 2962 and median shower time 227 ps:

| self-scint scale | photons/MeV | response | vs measured | median time | photon-level sigma_t |
|---|---|---|---|---|---|
| 1.00 | 25000 | 6724 | 2.27x | 27343 ps | 8778 ps |
| 0.50 | 12500 | 5323 | 1.80x | 28313 ps | 8592 ps |
| 0.25 | 6250 | 4628 | 1.56x | 26888 ps | 9650 ps |
| 0.10 | 2500 | 4187 | 1.41x | 21688 ps | 9063 ps |
| 0.05 | 1250 | 4053 | 1.37x | **173 ps** | 9787 ps |
| 0.02 | 500 | 3910 | 1.32x | 167 ps | 5329 ps |
| 0.00 | 0 | 3825 | 1.29x | 165 ps | **136 ps** |

**Two separate conclusions, not one.**

1. *The self-scintillation yield is far too high.* The response falls from 2.27
   to 1.29 times the measurement as it goes to zero, and the experiment's own
   adopted estimator (the median over capillaries) does not function AT ALL
   until the light is cut to 5% or less — it sits at 22 to 28 ns above that and
   at 165 to 173 ps below it, against 227 ps measured. The transition is a
   cliff, not a slope: above 10% the 15%-of-peak threshold lands on the 60 ns
   body of the pulse rather than its leading edge.
2. *The 60 ns SHIFT constant is also wrong.* Even with self-scintillation
   removed entirely, the four-corner mean estimators stay broken (t-MEAN
   10116 ps, DiagDiff intrinsic 7405 ps) while the median is fine — a minority
   of corners still time catastrophically, because the remaining shifted light
   is itself on a 60 ns constant. The measured LuAG timing is within 20% of
   DSB1's, whose shifter is 3.5 ns; a 60 ns shift cannot produce that. The
   measured mean pulse shapes say the same thing more directly: LuAG's tail
   constant over 8 to 45 ns is 12.5 ns against DSB1's 4.9 ns, a factor 2.5, not
   a factor 17.

A residual 29% response excess survives both fixes, pointing at the third
inherited asymmetry: how much of LYSO's 420 nm light each filament captures
(`WLSABSLENGTH`, 0.5 mm at the LuAG:Ce absorption peak against DSB1's flat
2 mm plateau) together with the shift efficiencies (0.7 against 1.0).

**Both suspect numbers are now run-time parameters** — `RADSIMPLE_LUAG_SELFSCINT`
(scales the 25000 photons/MeV) and `RADSIMPLE_LUAG_WLSTIME` (the shift and
self-scintillation time constant, ns). Defaults are left at the literature
values deliberately, so nothing changes silently and a scan costs no code edit.
The shift constant cannot be scanned offline — it changes arrival times, which
are baked into the stored photons — so it needs one short confirming run at two
or three values, at 3 and 5 GeV only rather than the full ladder.

### 7f. Discovery 23 — the filament was built at the capillary's OUTER radius; DSB1's identity confirmed from the literature (2026-09-18)

**DSB1 is an organic plastic, and the model was right.** The run registry calls
the runs 31-38 capillary set "DSB:Ce glass", which prompted a scare that the
simulation's PDMS-like silicone at 1.05 g/cm3 was wrong by a factor of three in
density. It is not: the RADiCAL papers (arXiv:2203.12806, arXiv:2401.01747)
describe "organic plastic WLS filaments" of DSB1, absorbing at 425 nm, emitting
at 495 nm, with a fast fluorescence decay of 3.5 ns — every one of which the
simulation already has. "DSB:Ce" is an unrelated INORGANIC Ce-doped Ba-Gd
silicate scintillation glass (3.8 to 5.5 g/cm3, 425 nm emission, 30 ns and
180 ns decay); the registry label conflates the two. DSB1's material model
needs no change, and the earlier concern in 7e is withdrawn.

**The geometry was wrong, for both materials.** The same papers give the T-type
capillary as 1150 micrometre outer and 950 micrometre inner diameter — a
100 micrometre quartz wall — with the DSB1 filament 900 micrometres across;
the LuAG:Ce rod fills the 950 micrometre bore (confirmed with the beam-test
lead). The simulation gave the filament the capillary's full OUTER radius of
0.575 mm, so it replaced the quartz wall as well as the bore:

| | modelled | real | area error |
|---|---|---|---|
| DSB1 filament radius | 0.575 mm | 0.450 mm | 1.63x too large |
| LuAG:Ce rod radius | 0.575 mm | 0.475 mm | 1.47x too large |

This inflated the shower energy deposited in the filament — which is what feeds
LuAG:Ce self-scintillation, and it scales with volume — and it also erased a
genuine 1.11x area difference between the two materials, making the comparison
unfair in a way no parameter tuning could absorb. Measured effect at 5 GeV:
<Efil> falls from 11.461 to 6.046 MeV for LuAG:Ce and from 2.335 to 1.375 MeV
for DSB1. Both are larger than pure area scaling (1.90x and 1.70x against 1.47x
and 1.63x) because the quartz wall now takes energy that was previously
deposited in the denser filament. Geometry verified overlap-free.

That alone cuts LuAG:Ce's self-scintillation light by about 1.9x — a real
correction, but far short of the ~20x the beam test demands, so Discovery 22's
conclusion stands: the 25000 photons/MeV yield and the 60 ns constant remain
contradicted.

**Also fixed for fairness:** the shift quantum efficiency, which LuAG:Ce carried
as 0.7 while DSB1 carried the property NOT AT ALL — and Geant4 treats an absent
property as exactly one photon per absorption, deterministically, against a
Poisson draw when it is present. DSB1 was silently running at efficiency 1.0
with no photon statistics because a line was missing. Both now come from
RADSIMPLE_WLS_QE, default 1.0 for both: neither is measured, so equal is the
neutral choice rather than a fitted one.

### 7g. Discovery 24 — [FIXED DELAY: timing not valid] LuAG:Ce's problem is light COLLECTION, not yield and not decay time (2026-09-23)

The three-point scan finished (self-scintillation at 5% of literature, shift
constant 10, 20 and 40 ns, 1000 events at 3 and 5 GeV each, anchored as always
on the DSB1 5 GeV response so every LuAG number is a prediction):

| shift constant | response 3 GeV | response 5 GeV | median time 3 GeV | median time 5 GeV |
|---|---|---|---|---|
| 10 ns | 7174 | 14400 | 179 ps | 184 ps |
| 20 ns | 7109 | 14728 | 165 ps | 148 ps |
| 40 ns | 7063 | 14039 | 131 ps | 127 ps |
| **measured** | **1686** | **2962** | **277 ps** | **227 ps** |

**Both scanned parameters are exonerated.** The response is 4.2x too high at
3 GeV and about 4.8x at 5 GeV, and it barely moves across a factor of four in
the shift constant. The timing, once self-scintillation is cut, is BETTER than
measured at every one of the three values — so it no longer discriminates
between them and is not the problem. Cutting the self-scintillation yield by a
factor of twenty moved the 3 GeV response only from 9649 to 7100, because with
the corrected capillary geometry the light is dominated by SHIFTED photons
(57%), not by the filament's own scintillation.

**What is left is light collection, and the geometry fix is what exposed it.**
Adding the real 100 micrometre quartz wall (Discovery 23) made LuAG:Ce BRIGHTER,
from 32190 to 54501 detected photons at 5 GeV, the opposite of what shrinking
the rod should do. The mechanism is refractive: a LuAG:Ce rod (n = 1.85) against
air has a critical angle of 33 degrees and holds its light, but against quartz
(n = 1.46) the critical angle opens to 52 degrees, so light pours into the wall
and the wall then guides it to the sensor by its own quartz-to-air reflection.
The simulation assumes PERFECT optical contact between rod and wall — Geant4's
default for touching volumes, never a deliberate choice.

If the real LuAG:Ce rod is dry-fitted into the bore with even a sub-micron air
gap, that path closes: its light is trapped at 33 degrees and can escape only
through the rod's 15 mm end faces. And the asymmetry is self-consistent with
everything else we see — DSB1 at n = 1.50 is nearly index-matched to the quartz
wall, so the interface barely matters for it, which is exactly why DSB1 agrees
with the measurement to a few percent while LuAG:Ce does not.

The simulated LuAG response also exceeds 13400 ADC-equivalent, above the real
low-gain chain's headroom: the model predicts a signal that would have saturated
the readout, and the data shows no such saturation. That is a falsifiable
statement, and it fails.

**The question for the hardware group, worth more than any further scan: is the
LuAG:Ce rod optically bonded to the capillary — fused, or set with
index-matching cement — or inserted dry?** The test in simulation is one short
run with an optical surface at the rod-to-wall interface; the two answers differ
by roughly the factor of four we need to explain.

### 7h. Discovery 25 — [FIXED DELAY: timing not valid] the dry-fit gap is real, and DSB1's timing now brackets the truth (2026-10-05)

With the rods dry-fitted rather than optically bonded (500 events, 3 and 5 GeV,
both materials, everything else unchanged and the gains still anchored on the
DSB1 5 GeV response):

| quantity, 5 GeV | optical contact | dry-fit air gap | measured |
|---|---|---|---|
| DSB1 detected photons | 16929 | 12635 | — |
| LuAG:Ce detected photons | 54501 | 23168 | — |
| light ratio DSB1 / LuAG | 0.311 | **0.545** | **2.285** |
| LuAG:Ce response, times measured | 4.8x | **3.3x** | 1.0 |
| DSB1 response at 3 GeV | 3837 (+2%) | **3759 (-0.1%)** | 3763 |
| DSB1 intrinsic sigma_t | 116 ps | 411 ps | **187 ps** |

**The prediction held.** LuAG:Ce lost 57% of its light and DSB1 only 25% — the
asymmetry the refractive-index argument demands, stated before the run. The
light ratio moved 0.31 to 0.545, within rounding of the 0.55 the smoke test
forecast, and LuAG:Ce's response excess fell from 4.8x to 3.3x. The interface
was a real error, not a fudge factor.

**DSB1's response is now essentially exact**: 3759 against a measured 3763 at
3 GeV, a tenth of a percent, and that point is a free prediction — only the
5 GeV response is anchored.

**But DSB1's timing overshoots in the other direction, and that is the useful
result.** Its intrinsic resolution was 116 ps with perfect optical contact and
is 411 ps with a full air gap, against 187 ps measured. The measurement sits
BETWEEN the two models, roughly a third of the way. Neither extreme is right,
and the physical reading is straightforward: a rod resting in a bore touches
along a line and is separated elsewhere, so the real interface is PARTIALLY
coupled. That is 20 sigma from statistics (411 +/- 14 against 116 +/- 5), not a
small-sample artifact.

**This makes DSB1 the calibrator.** The interface can be given a roughness
(G4OpticalSurface, ground finish, tunable sigmaAlpha) that interpolates
continuously between the two extremes; DSB1's measured 187 ps fixes it, with its
response held at the few-percent agreement it already has. LuAG:Ce then inherits
that interface untouched, and whatever its response and timing come out at is a
genuine prediction. This is the first parameter in the whole exercise that can
be calibrated on one material and tested on the other.

**What remains for LuAG:Ce.** Combining this gap with the 5% self-scintillation
from the Discovery 22 scan would put the light ratio near 1.0, still 2.3x from
the measured 2.285. Its light is still 48% filament self-scintillation. The
untouched candidate is its bulk absorption length, still 1 m (perfectly
transparent) for a Ce-doped CERAMIC that is translucent in reality — the only
remaining parameter that dims LuAG:Ce without touching DSB1, which is the shape
the residual has.

### 7i. Discovery 26 — [FIXED DELAY: timing not valid] DSB1's agreement is REAL in response and NARROW in timing; the pulse tail still disagrees (2026-10-31)

Direct test of whether the DSB1 agreement is physics or benchmarking artifact.
The response kernels were fitted to 7 GeV mean pulses only, so the measured
3 and 5 GeV pulses are genuinely out of sample:

| energy | kernel fitted here? | rms residual, high gain | measured late light (>8 ns) | simulated |
|---|---|---|---|---|
| 3 GeV | no | 0.161 | 21.4% | 41.9% |
| 5 GeV | no | 0.162 | 18.9% | 41.9% |
| 7 GeV | yes | 0.171 | 15.9% | 42.3% |

**The electronics model generalises.** Residuals are flat in and out of sample —
the kernel is not over-fitted to 7 GeV, so using it at other energies is sound.

**But the simulated DSB1 pulse carries twice the late light the data does**, at
every energy: 42% after 8 ns against 16 to 21% measured. And the attribution is
clean, because the same kernel reproduces the measured pulse to rms 0.074 when
paired with its own FITTED light model, against 0.16 with the simulated light.
The kernel is fine; the simulated light's time structure is not.

**So the honest ledger on DSB1:**
- REAL and unforced: energy linearity (3 GeV response predicted from a 5 GeV
  anchor, -0.1%, statistical error about 2%); the direction AND size of the
  light-ratio shift under the interface fix (0.31 to 0.545 against a 0.55
  forecast stated beforehand); the kernel generalising across energy.
- PARTLY ARTIFACT: the reference-included shower-time agreement, which is
  dominated by the 110 ps reference jitter inserted by hand from the measurement
  — at 5 to 11 GeV the measured total is 137 to 190 ps on a 110 ps floor, so
  almost any simulation with decent intrinsic timing would "agree". The absolute
  light yield is absorbed by the gain anchor by construction, and the transfer
  slope is partly forced by it too.
- DISAGREES: the pulse tail (above); the reference-free intrinsic resolution,
  which brackets rather than matches (116 ps with optical contact, 411 ps with
  an air gap, 187 ps measured); and sigma_E/E, which is not comparable at all
  while the beam spot is an H2 placeholder and the measurement is
  position-smearing dominated by the experiment's own account.

**This partly reinstates Discovery 19, which 7d withdrew.** The original claim —
that the simulated light is too slow — was argued from a two-component fit whose
"prompt fraction" I over-read, and the withdrawal was right about that argument.
But the underlying observation now survives a cleaner test: the measured DSB1
pulse needs far more early light than the simulation makes (its light is 97%
wavelength-shifted, hence LYSO's 36 ns, with only about 3% prompt from Cherenkov
and unshifted scintillation). What the withdrawal got right is that the
saturation-recovered timing estimator does not care: it fires at 15% of peak on
the LEADING edge, which can match while the tail does not. The agreement is
real, but narrower than it looked.
