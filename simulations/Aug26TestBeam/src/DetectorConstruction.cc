// DetectorConstruction.cc — geometry and materials for the August 2026 CERN T10
// test-beam simulation (upstream-only readout).
//
// THE PICTURE (beam travels +z):
//
//     e- --->   [ LYSO | W | LYSO | W | ... | LYSO ]        (57 plates, Tyvek between)
//                        |                     |
//                 4 fibres run through the corners of every plate:
//                        quartz --- filament (15 mm at shower max) --- quartz
//                        |                                              |
//                   PD_Up (SiPM)                                   open end
//
// WHAT IS DIFFERENT FROM RADiCALsimSIMPLE (the 2023-2024 H2 module model):
//   * ONE silicon photomultiplier per corner, at the UPSTREAM end only. The
//     downstream sensors and their readout card were physically removed for
//     this beam test, so the downstream fibre end is an open quartz face in air.
//   * The filament material is selectable at run time (RADSIMPLE_CAPILLARY):
//     DSB1 (organic wavelength shifter, unchanged from SIMPLE) or LuAG:Ce
//     (ceramic wavelength shifter that also scintillates on its own).
//     EJ199 is a placeholder until its properties are known.
//   * No lead-glass tail catcher (none was installed). The micro-channel-plate
//     timing reference is modelled but OFF by default (none was used in the
//     analysis); the two trigger scintillators are ON.
//   * Everything else — the 14 x 14 mm module, 29 LYSO + 28 W plates, the
//     15 mm filament window at 40.4 mm depth, the drilled-but-empty centre
//     hole — is the SIMPLE geometry, unchanged, as confirmed for this run.
//
// LIGHT CHAIN:
//   1. the shower deposits energy in the LYSO plates,
//   2. LYSO scintillates -> 420 nm blue photons,
//   3. a blue photon that reaches a corner fibre enters the quartz and, in the
//      15 mm filament at shower max, may be ABSORBED and RE-EMITTED at longer
//      wavelength (process "OpWLS"). With LuAG:Ce the filament ALSO scintillates
//      from the shower energy deposited directly in it,
//   4. the shifted photon is guided by total internal reflection along the
//      quartz to the upstream sensor (or lost out of the open downstream end),
//   5. every detected photon's arrival time is stored (the "perfect waveform"),
//      and one electronics-free trigger is computed from it (see EventAction).
//
// NO electronics: no waveform shaping, threshold, gain, noise, or digitization.

#include "DetectorConstruction.hh"
#include "G4NistManager.hh"
#include "G4Material.hh"
#include "G4MaterialPropertiesTable.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4SubtractionSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4OpticalSurface.hh"
#include "G4LogicalSkinSurface.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4SystemOfUnits.hh"
#include "G4Exception.hh"
#include <cstdlib>
#include <cmath>
#include <string>
#include <algorithm>

// -------------------------------------------------------------------------
// Which filament is in the four corner capillaries this run.
// RADSIMPLE_CAPILLARY = LUAG | DSB1  (EJ199 is recognised but refused until its
// optical properties are known). No default on purpose: a 20-hour cluster run
// on the wrong material is far worse than an immediate, loud abort.
// -------------------------------------------------------------------------
std::string DetectorConstruction::CapillaryChoice() {
    const char* s = std::getenv("RADSIMPLE_CAPILLARY");
    std::string v = s ? s : "";
    std::transform(v.begin(), v.end(), v.begin(), ::toupper);
    v.erase(std::remove(v.begin(), v.end(), ':'), v.end());   // "LuAG:Ce" -> "LUAGCE"
    if (v == "LUAGCE") v = "LUAG";
    if (v == "LUAG" || v == "DSB1") return v;
    if (v == "EJ199") {
        G4Exception("DetectorConstruction", "TB26-EJ199", FatalException,
            "RADSIMPLE_CAPILLARY=EJ199: EJ199 is a wavelength shifter whose optical "
            "properties (emission, absorption, decay time, refractive index) are not "
            "yet known. Add them in DefineMaterials() before running configuration C.");
    }
    G4Exception("DetectorConstruction", "TB26-CAP", FatalException,
        ("RADSIMPLE_CAPILLARY must be set to LUAG or DSB1 (got '" +
         std::string(s ? s : "<unset>") + "'). Every run needs an explicit filament.").c_str());
    return "";
}

// -------------------------------------------------------------------------
// STOKES SAFETY CHECK.  G4OpWLS samples a shifter's emission spectrum without
// any reference to the energy of the photon it just absorbed, and aborts the
// whole run (G4Exception WSL01, "Sampled photon energy is greater than the
// primary photon energy") the first time the draw comes out higher. A shifter
// is therefore only safe in Geant4 if its emission band lies ENTIRELY below its
// absorption band in energy — a strict Stokes shift with no overlap at all.
//
// Both filaments violated this and both killed true-light runs: LuAG:Ce in a
// 240-event check (2026-09-11) and DSB1 four hours into cluster production
// (2026-09-15, an 800 nm Cherenkov photon absorbed by a 5 m "transparent"
// absorption length). The tables are now separated by construction, and this
// check enforces it at start-up so any future edit fails in the first second
// with a clear message instead of core-dumping hours into a run.
static void CheckStokesSafety(const G4String& name, G4MaterialPropertiesTable* mpt)
{
    auto* absL = mpt->GetProperty("WLSABSLENGTH");
    auto* emis = mpt->GetProperty("WLSCOMPONENT");
    if (!absL || !emis) return;

    // lowest energy at which the shifter genuinely absorbs
    G4double eAbsMin = -1.;
    for (std::size_t i = 0; i < absL->GetVectorLength(); ++i)
        if ((*absL)[i] < 100.*mm) { eAbsMin = absL->Energy(i); break; }
    if (eAbsMin < 0.) return;                      // never absorbs: nothing to check

    // highest energy the emission sampler can return: linear interpolation ramps
    // down to the first tabulated zero above the last non-zero point, so that
    // zero's energy is the true ceiling (or the top of the table if none).
    std::size_t last = 0;
    for (std::size_t i = 0; i < emis->GetVectorLength(); ++i)
        if ((*emis)[i] > 0.) last = i;
    const G4double eEmMax = emis->Energy(std::min(last + 1, emis->GetVectorLength() - 1));

    const G4double hc = 1239.842;                  // eV nm
    G4cout << "[TB26] " << name << " Stokes check: absorbs at and above "
           << eAbsMin/eV << " eV (" << hc/(eAbsMin/eV) << " nm and bluer), emits at and below "
           << eEmMax/eV << " eV (" << hc/(eEmMax/eV) << " nm and redder), margin "
           << (eAbsMin - eEmMax)/eV << " eV" << G4endl;

    if (eEmMax >= eAbsMin)
        G4Exception("DetectorConstruction", "TB26-STOKES", FatalException,
            ("Wavelength shifter " + name + " can emit at or above the energy it absorbs "
             "(emission reaches " + std::to_string(eEmMax/eV) + " eV, absorption starts at "
             + std::to_string(eAbsMin/eV) + " eV). G4OpWLS will abort the run with WSL01 as "
             "soon as one such photon is sampled — which on a true-light run is a certainty. "
             "Separate WLSCOMPONENT from WLSABSLENGTH in DefineMaterials().").c_str());
}

// MATERIALS.  LYSO / quartz / DSB1 / Tyvek are byte-for-byte the verified
// RADiCALsimSIMPLE tables (including the 2026-08-08 chromatic-dispersion
// curves). LuAG:Ce is new here and built from literature values — every
// number is annotated with its source and confidence.
// -------------------------------------------------------------------------
void DetectorConstruction::DefineMaterials() {
    auto nist = G4NistManager::Instance();
    nist->FindOrBuildMaterial("G4_W");               // tungsten absorber
    nist->FindOrBuildMaterial("G4_Si");              // SiPM sensor body
    nist->FindOrBuildMaterial("G4_AIR");
    auto quartz = nist->FindOrBuildMaterial("G4_SILICON_DIOXIDE");  // fibre light guide

    auto Lu = nist->FindOrBuildElement("Lu");
    auto Y  = nist->FindOrBuildElement("Y");
    auto Si = nist->FindOrBuildElement("Si");
    auto O  = nist->FindOrBuildElement("O");
    auto C  = nist->FindOrBuildElement("C");
    auto H  = nist->FindOrBuildElement("H");
    auto Al = nist->FindOrBuildElement("Al");
    auto Ce = nist->FindOrBuildElement("Ce");

    // LYSO:Ce, built from its elements (not in the NIST table).
    auto lyso = new G4Material("LYSO", 7.1*g/cm3, 4);
    lyso->AddElement(Lu, 0.7145); lyso->AddElement(Y, 0.0403);
    lyso->AddElement(Si, 0.0637); lyso->AddElement(O, 0.1815);

    // DSB1 WLS shifter, modelled PDMS-like (a soft silicone-based plastic).
    auto dsb1 = new G4Material("DSB1", 1.05*g/cm3, 4);
    dsb1->AddElement(Si, 0.379); dsb1->AddElement(O, 0.216);
    dsb1->AddElement(C, 0.324);  dsb1->AddElement(H, 0.081);

    // LuAG:Ce — Lu3Al5O12 with ~0.1% cerium; density 6.73 g/cm3 (same
    // composition as RADiCALsimLuAG, which took it from the crystal datasheets).
    auto luag = new G4Material("LuAG_Ce", 6.73*g/cm3, 4);
    luag->AddElement(Lu, 0.615); luag->AddElement(Al, 0.158);
    luag->AddElement(O,  0.226); luag->AddElement(Ce, 0.001);

    // Tyvek reflective wrap = polyethylene (CH2)n at nonwoven density.
    auto tyvek = new G4Material("Tyvek", 0.38*g/cm3, 2);
    tyvek->AddElement(C, 1); tyvek->AddElement(H, 2);

    // Coarse grid for spectra / absorption (800..350 nm), and the fine grid the
    // refractive-index curves live on (Geant4 derives the group velocity from
    // dn/dE, so RINDEX needs the dense sampling; spectra do not).
    const std::vector<G4double> phE =
        {1.55*eV, 2.07*eV, 2.48*eV, 2.76*eV, 3.10*eV, 3.54*eV};   // 800..350 nm
    const std::vector<G4double> phEfine =
        {1.5498*eV, 1.7712*eV, 1.9997*eV, 2.2140*eV, 2.4311*eV, 2.5830*eV,
         2.6953*eV, 2.8178*eV, 2.9173*eV, 3.0240*eV, 3.0996*eV, 3.1791*eV,
         3.2627*eV, 3.3509*eV, 3.4440*eV, 3.5424*eV};   // 800..350 nm, dense in blue
    const G4double hc_eVnm = 1239.842;                 // photon energy (eV) = hc / lambda (nm)

    // --- Fused quartz: transparent light guide (Malitson Sellmeier). ---
    auto qMPT = new G4MaterialPropertiesTable();
    qMPT->AddProperty("RINDEX", phEfine,
        {1.4533, 1.4553, 1.4574, 1.4595, 1.4618, 1.4635,
         1.4648, 1.4663, 1.4676, 1.4691, 1.4701, 1.4713,
         1.4725, 1.4738, 1.4753, 1.4769});
    qMPT->AddProperty("ABSLENGTH", phE, {10.*m,10.*m,10.*m,10.*m,8.*m,5.*m});
    quartz->SetMaterialPropertiesTable(qMPT);

    // --- Air: n=1 so optical boundaries work (photons can cross gaps and
    //     leave the open downstream fibre end). ---
    auto aMPT = new G4MaterialPropertiesTable();
    aMPT->AddProperty("RINDEX", phE, std::vector<G4double>(6, 1.0));
    G4Material::GetMaterial("G4_AIR")->SetMaterialPropertiesTable(aMPT);

    // --- Light scale: coherent thinning of ALL light (LYSO and LuAG
    //     scintillation here, Cherenkov in StackingAction) by one factor f.
    //     Default 1e-2 for quick local checks; the run script sets 1.0 (true
    //     light) for cluster production. RADSIMPLE_LYSO_SCALE is the old name.
    G4double lightScale = 1e-2;
    if (const char* s = std::getenv("RADSIMPLE_LIGHT_SCALE")) {
        double v = std::atof(s); if (v > 0.) lightScale = v;
    } else if (const char* s = std::getenv("RADSIMPLE_LYSO_SCALE")) {
        double v = std::atof(s); if (v > 0.) lightScale = v;
    }

    // --- LYSO: SCINTILLATOR. 33200 ph/MeV (datasheet), 36 ns, emits ~420 nm.
    //     Effective single-pole Sellmeier anchored to n(420)=1.82 and group
    //     index n_g(420)~1.95 (see RADiCALsimSIMPLE for the derivation). ---
    auto yMPT = new G4MaterialPropertiesTable();
    yMPT->AddProperty("RINDEX", phEfine,
        {1.7756, 1.7805, 1.7864, 1.7926, 1.7996, 1.8051,
         1.8093, 1.8143, 1.8185, 1.8232, 1.8267, 1.8305,
         1.8347, 1.8392, 1.8442, 1.8497});
    yMPT->AddProperty("ABSLENGTH", phE, std::vector<G4double>(6, 40.*cm));
    yMPT->AddProperty("SCINTILLATIONCOMPONENT1", phE, {0.00,0.02,0.25,0.70,0.80,0.00}); // 420 nm peak
    yMPT->AddConstProperty("SCINTILLATIONYIELD",        33200./MeV * lightScale);
    yMPT->AddConstProperty("RESOLUTIONSCALE",           1.0);
    yMPT->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 36.*ns);
    yMPT->AddConstProperty("SCINTILLATIONYIELD1",        1.0);
    lyso->SetMaterialPropertiesTable(yMPT);
    G4cout << "[TB26] light scale " << lightScale << " -> "
           << 33200.*lightScale << " ph/MeV LYSO, Cherenkov and LuAG thinned to match"
           << " (RADSIMPLE_LIGHT_SCALE)" << G4endl;

    // SHIFT QUANTUM EFFICIENCY, one number for BOTH filaments (2026-09-18).
    // Until now LuAG:Ce carried WLSMEANNUMBERPHOTONS = 0.7 while DSB1 carried
    // the property NOT AT ALL — and Geant4 treats those two cases differently
    // in both mean AND variance: an absent property emits EXACTLY one photon
    // per absorption, deterministically, while a present one draws from a
    // Poisson. So DSB1 was silently running at an efficiency of 1.0 with zero
    // photon-statistics fluctuation, purely because the line was missing. That
    // is an inheritance artifact, not physics, and it biases the one number the
    // beam test measures directly: the DSB1-over-LuAG light ratio.
    // Both are now set explicitly from the same variable. Neither material's
    // true value is measured, so the NEUTRAL choice is to make them equal and
    // say so; RADSIMPLE_WLS_QE overrides. For DSB1 the value is absorbed by the
    // gain anchor, but for the ratio it is not.
    G4double wlsQE = 1.0;
    if (const char* v = std::getenv("RADSIMPLE_WLS_QE")) {
        const double x = std::atof(v); if (x > 0.) wlsQE = x;
    }
    G4cout << "[TB26] wavelength-shift quantum efficiency " << wlsQE
           << ", applied to BOTH filaments (RADSIMPLE_WLS_QE)" << G4endl;

    // --- DSB1: PURE wavelength shifter (no self-scintillation). Absorbs blue
    //     (covering LYSO's 420 nm), re-emits green (495 nm peak), 3.5 ns.
    //     n renormalised to 1.500 at 500 nm with polystyrene-like dispersion.
    //
    //     STOKES SAFETY (2026-09-15). The absorption and emission tables carried
    //     over from RADiCALsimSIMPLE crashed a true-light run with G4Exception
    //     WSL01 ("sampled photon energy is greater than the primary photon
    //     energy"). G4OpWLS samples the emission spectrum without regard to the
    //     absorbed photon's energy and aborts if the draw comes out higher, so
    //     the two tables must not overlap in energy at all. Two overlaps existed:
    //       1. WLSABSLENGTH was 5 m at 800/600/500 nm — meant as "transparent",
    //          but a photon rattling down a fibre covers metres of path, so red
    //          Cherenkov light DID get absorbed, and then every possible emission
    //          energy was above it. This is what aborted the DSB1 run (an 800 nm
    //          Cherenkov photon at 1.54981 eV, re-emitted at 1.55 eV).
    //       2. Emission was non-zero at 450 and 400 nm, inside the absorbing
    //          band, so even a correctly absorbed blue photon could be re-emitted
    //          bluer than it arrived.
    //     Now: absorption only above 2.76 eV (below ~450 nm), emission density
    //     strictly zero above 2.58 eV (above ~480 nm) — a 0.18 eV margin, checked
    //     at construction by CheckStokesSafety(). The cost is the 450 nm emission
    //     shoulder, which in reality is self-absorbed by the shifter anyway. ---
    auto dMPT = new G4MaterialPropertiesTable();
    dMPT->AddProperty("RINDEX", phEfine,
        {1.4782, 1.4825, 1.4875, 1.4927, 1.4986, 1.5030,
         1.5065, 1.5104, 1.5138, 1.5174, 1.5201, 1.5230,
         1.5262, 1.5296, 1.5333, 1.5373});
    dMPT->AddProperty("ABSLENGTH",    phE, std::vector<G4double>(6, 1.*m));
    //                                    800nm   500nm   480nm    449nm   400nm   350nm
    dMPT->AddProperty("WLSABSLENGTH",
        {1.55*eV, 2.48*eV, 2.58*eV, 2.76*eV, 3.10*eV, 3.54*eV},
        {  1e9*mm,  1e9*mm,  1e9*mm,   2.*mm,   2.*mm,   5.*mm});   // eats blue, truly transparent in the red
    dMPT->AddProperty("WLSCOMPONENT",
        {1.55*eV, 2.07*eV, 2.48*eV, 2.58*eV, 3.54*eV},
        {    0.08,    0.45,    1.00,    0.00,    0.00});            // emits green, 495 nm peak, nothing above 480 nm
    dMPT->AddConstProperty("WLSTIMECONSTANT", 3.5*ns);
    dMPT->AddConstProperty("WLSMEANNUMBERPHOTONS", wlsQE);   // was ABSENT = 1.0 deterministic
    dsb1->SetMaterialPropertiesTable(dMPT);

    // --- LuAG:Ce: ceramic wavelength shifter AND scintillator. Literature
    //     values, all flagged (2026-09-11):
    //   refractive index  n(633 nm) = 1.842, n(450 nm) ~ 1.863 -> Cauchy fit
    //                     n = 1.8205 + 0.0086/lambda^2 [um]; n(530) = 1.851.
    //   absorption        Ce3+ 4f->5d bands: strong at 450 nm (+-20 nm) and at
    //                     345 nm; peak alpha ~ 2 /mm for ~0.1-0.2% Ce, so the
    //                     LYSO 420 nm light sits on the SHOULDER of the main
    //                     band (absorption length ~1.5 mm there, ~0.5 mm at the
    //                     450 nm peak, transparent above ~500 nm).
    //   emission          broad, 480-650 nm, peak 520-540 nm (modelled as a
    //                     Gaussian at 530 nm, sigma 40 nm).
    //   decay             ~60 ns (5d->4f Ce lifetime; literature 55-70 ns),
    //                     used for BOTH the shifted re-emission and the
    //                     self-scintillation — this is 17x slower than DSB1
    //                     and is expected to dominate the timing difference.
    //   scintillation     25000 photons/MeV (literature 20-26 k), RESOLUTIONSCALE 1.
    //   quantum efficiency of the shift  WLSMEANNUMBERPHOTONS = 0.7 (ceramic
    //                     Ce:LuAG quantum efficiency ~0.6-0.7 in the literature;
    //                     DSB1 keeps Geant4's default of 1.0 as in SIMPLE — a
    //                     known asymmetry, stated here so it is not forgotten).
    auto lMPT = new G4MaterialPropertiesTable();
    {
        std::vector<G4double> nE, nV;
        for (double lam : {800.,700.,620.,560.,510.,480.,460.,440.,425.,410.,400.,390.,380.,370.,360.,350.}) {
            const double um = lam/1000.;
            nE.push_back(hc_eVnm/lam*eV);
            nV.push_back(1.8205 + 0.0086/(um*um));
        }
        lMPT->AddProperty("RINDEX", nE, nV);

        // Wavelength-shifting absorption: two Gaussian Ce3+ bands, cut off above
        // 480 nm (1e9 mm = transparent to the shift process). The cutoff is NOT
        // cosmetic: it has to sit above the emission band, because G4OpWLS
        // samples the emission spectrum without reference to the absorbed
        // photon's energy and aborts the run if the draw comes out higher
        // (G4Exception WSL01). 480 nm leaves LYSO's 420 nm light fully absorbed
        // — that is the shifter's actual job — while keeping a 0.10 eV gap to
        // the reddest energy the emission sampler can return.
        std::vector<G4double> aE, aL;
        for (double lam = 800.; lam >= 350.; lam -= 10.) {
            const double alpha = 2.0*std::exp(-0.5*std::pow((lam-450.)/20.,2))
                               + 2.0*std::exp(-0.5*std::pow((lam-345.)/15.,2));   // per mm
            const double L = (lam > 480. || alpha < 1e-6) ? 1e9 : 1./alpha;        // mm
            aE.push_back(hc_eVnm/lam*eV);
            aL.push_back(L*mm);
        }
        lMPT->AddProperty("WLSABSLENGTH", aE, aL);
        lMPT->AddProperty("ABSLENGTH", phE, std::vector<G4double>(6, 1.*m));   // bulk, non-shifting

        // Emission spectrum (shared by the shift and the self-scintillation): a
        // Gaussian at 530 nm, 40 nm wide, tabulated from 800 nm down to 500 nm
        // ONLY. The blue side of the Gaussian is deliberately dropped: it lies
        // inside the Ce3+ absorption band, so in a real ceramic it is
        // self-absorbed and re-emitted redder anyway, and leaving it in the
        // table is exactly what makes Geant4 abort (it would let a 490 nm photon
        // be absorbed and re-emitted at 450 nm). Truncating costs about 23% of
        // the Gaussian's area; the yield is set by WLSMEANNUMBERPHOTONS and
        // SCINTILLATIONYIELD, so only the SHAPE changes, not the light budget.
        std::vector<G4double> eE, eV_;
        for (double lam = 800.; lam >= 500.; lam -= 10.) {
            eE.push_back(hc_eVnm/lam*eV);
            eV_.push_back(std::max(1e-6, std::exp(-0.5*std::pow((lam-530.)/40.,2))));
        }
        lMPT->AddProperty("WLSCOMPONENT",            eE, eV_);
        lMPT->AddProperty("SCINTILLATIONCOMPONENT1", eE, eV_);
    }
    // THE TWO LuAG:Ce NUMBERS THE BEAM TEST CONTRADICTS (2026-09-17).
    // Both are literature values for BULK Ce:LuAG, never measured for these
    // filaments, and both are now known to be inconsistent with the data:
    //
    //   SCINTILLATIONYIELD 25000/MeV. The filament absorbs 11.5 MeV at 5 GeV
    //     (5x what DSB1 absorbs, since the density is 6.7 vs 1.05 g/cm3), so
    //     this generates 2.9e5 photons, 6.7% of which are collected — 59% of
    //     all detected LuAG light, every one of them on the 60 ns decay. The
    //     measured response is 2.3x LOWER than simulated, and the experiment's
    //     own timing estimator does not even function until this light is cut
    //     to 5% or less of the generated amount (offline scan, ROADMAP 7e).
    //     Scale it with RADSIMPLE_LUAG_SELFSCINT (default 1.0 = literature).
    //
    //   WLSTIMECONSTANT 60 ns. Even with the self-scintillation gone entirely,
    //     the SHIFTED light is still on a 60 ns constant and the four-corner
    //     estimators stay broken — yet the measured LuAG timing is within 20%
    //     of DSB1's, whose shifter is 3.5 ns. A 60 ns shift cannot reproduce
    //     that. This one cannot be tested offline (it changes arrival times,
    //     which are baked into the stored photons), so it needs a short
    //     confirming run: RADSIMPLE_LUAG_WLSTIME, in ns (default 60).
    //
    // Defaults are left at the literature values deliberately: nothing changes
    // silently, and a scan is a matter of setting two variables.
    G4double luagSelfScale = 1.0, luagWlsTime = 60.;
    if (const char* v = std::getenv("RADSIMPLE_LUAG_SELFSCINT")) {
        const double x = std::atof(v); if (x >= 0.) luagSelfScale = x;
    }
    if (const char* v = std::getenv("RADSIMPLE_LUAG_WLSTIME")) {
        const double x = std::atof(v); if (x > 0.) luagWlsTime = x;
    }
    G4cout << "[TB26] LuAG:Ce self-scintillation scale " << luagSelfScale
           << " -> " << 25000.*luagSelfScale << " photons/MeV; shift time constant "
           << luagWlsTime << " ns"
           << " (RADSIMPLE_LUAG_SELFSCINT, RADSIMPLE_LUAG_WLSTIME)" << G4endl;

    lMPT->AddConstProperty("WLSTIMECONSTANT",           luagWlsTime*ns);
    lMPT->AddConstProperty("WLSMEANNUMBERPHOTONS",      wlsQE);   // was 0.7, now shared with DSB1
    lMPT->AddConstProperty("SCINTILLATIONYIELD",        25000./MeV * lightScale * luagSelfScale);
    lMPT->AddConstProperty("RESOLUTIONSCALE",           1.0);
    lMPT->AddConstProperty("SCINTILLATIONTIMECONSTANT1", luagWlsTime*ns);
    lMPT->AddConstProperty("SCINTILLATIONYIELD1",        1.0);
    luag->SetMaterialPropertiesTable(lMPT);

    // Both shifters must satisfy the strict Stokes condition (see above). This
    // runs for BOTH materials on every job, not just the selected one, so a
    // broken table is caught even by a run that does not use it.
    CheckStokesSafety("DSB1",    dMPT);
    CheckStokesSafety("LuAG_Ce", lMPT);

    // --- Tyvek: needs n so a boundary exists; reflectivity is set by the surface below. ---
    auto tMPT = new G4MaterialPropertiesTable();
    tMPT->AddProperty("RINDEX", phE, std::vector<G4double>(6, 1.50));
    tyvek->SetMaterialPropertiesTable(tMPT);
}

// On/off flags for optional components. Each reads an environment variable
// once; "0" disables, anything else (or unset, if dflt=true) enables.
static bool flagOn(const char* envName, bool dflt) {
    const char* s = std::getenv(envName);
    if (!s) return dflt;
    return std::atof(s) != 0.;
}

// -------------------------------------------------------------------------
// GEOMETRY.
// -------------------------------------------------------------------------
G4VPhysicalVolume* DetectorConstruction::Construct() {
    DefineMaterials();
    const std::string cap = CapillaryChoice();

    auto air    = G4Material::GetMaterial("G4_AIR");
    auto lyso   = G4Material::GetMaterial("LYSO");
    auto tung   = G4Material::GetMaterial("G4_W");
    auto tyvek  = G4Material::GetMaterial("Tyvek");
    auto quartz = G4Material::GetMaterial("G4_SILICON_DIOXIDE");
    auto silic  = G4Material::GetMaterial("G4_Si");
    auto filMat = G4Material::GetMaterial(cap == "LUAG" ? "LuAG_Ce" : "DSB1");

    const G4double hXY = tileXY/2.*mm;

    // ---- Optional beam-line pieces --------------------------------------
    // Triggers ON (ScintA/ScintB were in the beam). MCP OFF: none was used in
    // the analysis; set RADSIMPLE_WITH_MCP=1 to put the SIMPLE model back.
    const bool useTrig = flagOn("RADSIMPLE_WITH_TRIGGERS", true);
    const bool useMCP  = flagOn("RADSIMPLE_WITH_MCP",      false);
    G4cout << "[TB26] capillary filament: " << cap
           << "   triggers=" << useTrig << " MCP=" << useMCP
           << "  (RADSIMPLE_CAPILLARY, RADSIMPLE_WITH_TRIGGERS, RADSIMPLE_WITH_MCP)"
           << G4endl;

    // World: room for the upstream counters (-400 mm) and an optional MCP.
    auto worldS = new G4Box("World", 70.*mm, 70.*mm, 620.*mm);
    auto worldLV = new G4LogicalVolume(worldS, air, "World");
    worldLV->SetVisAttributes(G4VisAttributes::GetInvisible());
    auto worldPV = new G4PVPlacement(nullptr, {}, worldLV, "World", nullptr, false, 0);

    // The 4 corner fibre (x,y) positions. Index convention (used everywhere):
    //   0 = (+,+)  1 = (+,-)  2 = (-,+)  3 = (-,-)   -> diagonals are 0-3 and 1-2.
    const G4double c = cornerOff*mm;
    const G4ThreeVector corner[4] =
        { {+c,+c,0}, {+c,-c,0}, {-c,+c,0}, {-c,-c,0} };

    // Drill the FIVE capillary holes through a plate (4 corners + the empty
    // centre hole, which is real: uninstrumented but present).
    auto drill = [&](G4VSolid* s, const G4String& nm) -> G4VSolid* {
        auto bore = new G4Tubs(nm+"_bore", 0, holeR*mm, 200.*mm, 0, 360*deg);
        G4VSolid* out = s;
        for (int k = 0; k < 4; ++k)
            out = new G4SubtractionSolid(nm+"_d"+std::to_string(k), out, bore,
                                         nullptr, corner[k]);
        out = new G4SubtractionSolid(nm+"_dc", out, bore, nullptr,
                                     G4ThreeVector(0,0,0));       // central hole
        return out;
    };

    // Reflective Tyvek surface (98% diffuse) on the foils.
    auto tyvekSurf = new G4OpticalSurface("Tyvek");
    tyvekSurf->SetType(dielectric_metal); tyvekSurf->SetFinish(ground);
    tyvekSurf->SetModel(unified);
    auto tsMPT = new G4MaterialPropertiesTable();
    tsMPT->AddProperty("REFLECTIVITY", {1.55*eV,3.54*eV}, {0.98,0.98});
    tyvekSurf->SetMaterialPropertiesTable(tsMPT);

    // Vis colours.
    auto lysoVis = new G4VisAttributes(G4Colour(0.3,0.5,1.0,0.3)); // blue
    auto wVis    = new G4VisAttributes(G4Colour(1.0,0.3,0.3,0.3)); // red
    wVis->SetForceSolid(true);
    auto filVis  = new G4VisAttributes(cap == "LUAG" ? G4Colour(0.2,0.9,0.2)     // green
                                                    : G4Colour(1.0,0.6,0.0));   // orange
    filVis->SetForceSolid(true);
    auto qVis    = new G4VisAttributes(G4Colour(0.7,0.9,1.0,0.4));
    auto pdVis   = new G4VisAttributes(G4Colour(1.0,1.0,0.0));     // yellow
    pdVis->SetForceSolid(true);

    // ---- Build the stack: LYSO | Tyvek | W | Tyvek | LYSO | ... ----
    G4double z = -stackZ/2.*mm;
    const int nPlates = nLYSO + nW;                 // 57
    for (int i = 0; i < nPlates; ++i) {
        const bool isLyso = (i % 2 == 0);
        const G4double th = (isLyso ? lysoThick : wThick) * mm;
        z += th/2;
        auto solid = drill(new G4Box("plate", hXY, hXY, th/2), "plate");
        auto lv = new G4LogicalVolume(solid, isLyso ? lyso : tung,
                                      isLyso ? "LYSO" : "W");
        lv->SetVisAttributes(isLyso ? lysoVis : wVis);
        new G4PVPlacement(nullptr, G4ThreeVector(0,0,z), lv,
                          isLyso ? "LYSO" : "W", worldLV, false, i);
        z += th/2;
        if (i < nPlates - 1) {
            z += tyvekThick*mm/2;
            auto ts = drill(new G4Box("tyv", hXY, hXY, tyvekThick*mm/2), "tyv");
            auto tlv = new G4LogicalVolume(ts, tyvek, "Tyvek");
            tlv->SetVisAttributes(G4VisAttributes::GetInvisible());
            new G4LogicalSkinSurface("TyvekSurf", tlv, tyvekSurf);
            new G4PVPlacement(nullptr, G4ThreeVector(0,0,z), tlv, "Tyvek",
                              worldLV, false, i);
            z += tyvekThick*mm/2;
        }
    }

    // ---- TYVEK WRAP: around the whole module, on all six sides ----
    // Same surface as the sheets between the plates. A 0.01 mm air film separates
    // the dry Tyvek from the plates (assumed, as in TestBeam/CrossTalk). The end
    // sheets have the plates' holes, so the fibres pass through them.
    const G4double film = 0.010*mm, half = stackZ/2.*mm, tyv = tyvekThick*mm;
    auto endLV = new G4LogicalVolume(drill(new G4Box("tyvEnd", hXY, hXY, tyv/2 - film), "tyvEnd"), tyvek, "TyvekEnd");
    auto sideLV = new G4LogicalVolume(new G4SubtractionSolid("tyvSide",
                      new G4Box("o", hXY + film + tyv, hXY + film + tyv, half),
                      new G4Box("i", hXY + film,       hXY + film,       half + 1.*mm)), tyvek, "TyvekSide");
    new G4LogicalSkinSurface("TyvekEndSurf",  endLV,  tyvekSurf);
    new G4LogicalSkinSurface("TyvekSideSurf", sideLV, tyvekSurf);
    endLV->SetVisAttributes(G4VisAttributes::GetInvisible());
    sideLV->SetVisAttributes(G4VisAttributes::GetInvisible());
    new G4PVPlacement(nullptr, {0,0,-half - tyv/2}, endLV,  "TyvekEnd",  worldLV, false, 0);
    new G4PVPlacement(nullptr, {0,0,+half + tyv/2}, endLV,  "TyvekEnd",  worldLV, false, 1);
    new G4PVPlacement(nullptr, {},                  sideLV, "TyvekSide", worldLV, false, 0);
    G4cout << "TYVEK: between all plates and wrapped around all six sides" << G4endl;

    // ---- The 4 corner fibres: quartz | filament | quartz, ONE sensor ----
    // T-type only (confirmed for every configuration of this beam test): a
    // 15 mm filament centred at the 120 GeV shower-max depth of 40.4 mm, the
    // rest of the bore filled with quartz rod. NOTE for 1-11 GeV: shower max
    // sits at roughly 21-33 mm depth, upstream of the 33-48 mm window. The
    // window was NOT moved for this beam test, so that mismatch is part of
    // what these simulations measure.
    const G4double front = -half - tyv;     // the fibres pass through the end sheets,
    const G4double back  = +half + tyv;     // so the sensors sit just outside the wrap
    const G4double filC  = -half + showerMaxDepth*mm;
    const G4double filLo = filC - wlsLen*mm/2, filHi = filC + wlsLen*mm/2;
    const G4double upLen = filLo - front, dnLen = back - filHi;

    auto qUpS = new G4Tubs("qUp", 0, fibreR*mm, upLen/2, 0, 360*deg);
    auto qDnS = new G4Tubs("qDn", 0, fibreR*mm, dnLen/2, 0, 360*deg);
    auto qUpLV = new G4LogicalVolume(qUpS, quartz, "QuartzUp"); qUpLV->SetVisAttributes(qVis);
    auto qDnLV = new G4LogicalVolume(qDnS, quartz, "QuartzDn"); qDnLV->SetVisAttributes(qVis);
    // THE CAPILLARY WALL (2026-09-18). Until now the filament was given the
    // capillary's full OUTER radius, 0.575 mm — it replaced the quartz wall as
    // well as the bore. The real T-type capillary is 1150 um outer / 950 um
    // inner diameter, a 100 um quartz wall, and the filament sits inside the
    // bore: 900 um diameter for the DSB1 organic plastic filament
    // (arXiv:2401.01747), and the full 950 um bore for the LuAG:Ce solid rod.
    // The modelled filament was therefore 1.63x too large in cross-section for
    // DSB1 and 1.47x for LuAG:Ce, which inflated BOTH the shower energy
    // deposited in it (hence LuAG:Ce self-scintillation, which scales with
    // volume) and the path available to the shift process. It also erased a
    // genuine 1.11x area difference between the two materials, so the
    // comparison was unfair in a way no parameter tuning could absorb.
    // THE DRY-FIT AIR GAP (2026-10-01). The rods are simply inserted into the
    // bore and nothing seals the outside — confirmed with the beam-test lead.
    // They are therefore NOT optically bonded to the quartz, and that is a
    // first-order fact about light collection, not a detail:
    //
    //   with optical contact   LuAG:Ce (n 1.85) against quartz (n 1.46) has a
    //                          critical angle of 52 deg, so light pours into the
    //                          wall and the wall guides it onward;
    //   with an air gap        the rod sees n 1.0, critical angle 33 deg, and
    //                          holds its light — it can escape only through the
    //                          rod's 15 mm end faces.
    //
    // The earlier version placed quartz right against the filament, i.e. assumed
    // perfect optical contact. That is Geant4's default for touching volumes and
    // was never a deliberate choice; it made the simulated LuAG:Ce response about
    // 4.5x the measurement (ROADMAP 7g, Discovery 24). DSB1 (n 1.50) is nearly
    // index-matched to the quartz, so the same change should barely move it —
    // which is the prediction this tests.
    //
    // DSB1's clearance is physical: a 900 um filament in a 950 um bore leaves
    // 25 um. LuAG:Ce fills the bore, so a nominal dry-fit clearance of
    // filGapUm (10 um) is used instead; real surfaces touch only at asperities,
    // so optically there is a gap either way.
    const G4double filR = (cap == "LUAG") ? filR_LUAG : filR_DSB1;
    auto filS  = new G4Tubs("fil", 0, filR*mm, wlsLen*mm/2, 0, 360*deg);
    auto filLV = new G4LogicalVolume(filS, filMat, "FIL");      filLV->SetVisAttributes(filVis);
    auto gapS   = new G4Tubs("filgap", filR*mm, capInnerR*mm, wlsLen*mm/2, 0, 360*deg);
    auto gapLV  = new G4LogicalVolume(gapS, G4Material::GetMaterial("G4_AIR"), "FilGap");
    auto wallS  = new G4Tubs("capwall", capInnerR*mm, fibreR*mm, wlsLen*mm/2, 0, 360*deg);
    auto wallLV = new G4LogicalVolume(wallS, quartz, "CapWall"); wallLV->SetVisAttributes(qVis);

    // Upstream silicon photomultiplier only: a thin silicon disc glued to the
    // upstream fibre face. The downstream face is left open to air.
    const G4double pdHz = 0.05*mm;
    auto pdS    = new G4Tubs("pd", 0, fibreR*mm, pdHz, 0, 360*deg);
    auto pdUpLV = new G4LogicalVolume(pdS, silic, "PD_Up");   pdUpLV->SetVisAttributes(pdVis);

    for (int k = 0; k < 4; ++k) {
        G4ThreeVector p = corner[k];
        new G4PVPlacement(nullptr, p + G4ThreeVector(0,0,(front+filLo)/2), qUpLV, "QuartzUp", worldLV, false, k);
        new G4PVPlacement(nullptr, p + G4ThreeVector(0,0,(filHi+back)/2),  qDnLV, "QuartzDn", worldLV, false, k);
        new G4PVPlacement(nullptr, p + G4ThreeVector(0,0,filC),            filLV, "FIL",      worldLV, false, k);
        new G4PVPlacement(nullptr, p + G4ThreeVector(0,0,filC),            gapLV, "FilGap",   worldLV, false, k);
        new G4PVPlacement(nullptr, p + G4ThreeVector(0,0,filC),            wallLV,"CapWall",  worldLV, false, k);
        new G4PVPlacement(nullptr, p + G4ThreeVector(0,0,front-pdHz),      pdUpLV,"PD_Up",    worldLV, false, k);
    }

    // ---- Beam line -----------------------------------------------------------
    // T10 positions relative to the module are not documented for this run;
    // the SIMPLE (H2) spacings are kept as placeholders. Two 2 x 2 cm^2 plastic
    // scintillator counters (5 mm thick) = ScintA/ScintB. No lead glass.
    auto trigVis = new G4VisAttributes(G4Colour(0.1,0.2,0.6,0.5)); trigVis->SetForceSolid(true);
    auto mcpVis  = new G4VisAttributes(G4Colour(0.6,0.8,1.0,0.5)); mcpVis->SetForceSolid(true);
    if (useTrig) {
        auto scint = G4NistManager::Instance()->FindOrBuildMaterial("G4_PLASTIC_SC_VINYLTOLUENE");
        auto tS  = new G4Box("trig", 10.*mm, 10.*mm, 2.5*mm);
        auto t1LV = new G4LogicalVolume(tS, scint, "Trig1"); t1LV->SetVisAttributes(trigVis);
        auto t2LV = new G4LogicalVolume(tS, scint, "Trig2"); t2LV->SetVisAttributes(trigVis);
        new G4PVPlacement(nullptr, {0,0,-400.*mm}, t1LV, "Trig1", worldLV, false, 0);
        new G4PVPlacement(nullptr, {0,0,-350.*mm}, t2LV, "Trig2", worldLV, false, 0);
    }
    if (useMCP) {
        auto alox = G4NistManager::Instance()->FindOrBuildMaterial("G4_ALUMINUM_OXIDE");
        auto rS  = new G4Box("mcpr", 13.5*mm, 13.5*mm, 1.5*mm);
        auto rLV = new G4LogicalVolume(rS, quartz, "MCPRadiator"); rLV->SetVisAttributes(mcpVis);
        auto bLV = new G4LogicalVolume(rS, alox,   "MCPBody");     bLV->SetVisAttributes(mcpVis);
        new G4PVPlacement(nullptr, {0,0,-250.*mm}, rLV, "MCPRadiator", worldLV, false, 0);
        new G4PVPlacement(nullptr, {0,0,-247.*mm}, bLV, "MCPBody",     worldLV, false, 0);
    }

    G4cout << "[TB26] stack " << stackZ << " mm, filament (" << cap << ") centre z = "
           << filC/mm << " mm, window " << (filLo+half)/mm << "-" << (filHi+half)/mm
           << " mm from the front face; 4 corner fibres, sensor at the UPSTREAM end only,"
           << " downstream end open." << G4endl;
    return worldPV;
}
