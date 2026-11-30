// =============================================================================
//  radsimple.cc — the August 2026 CERN T10 beam test, in one file.
//
//  This is Aug26TestBeam reduced to what the beam test actually had, with every
//  number you might want to change gathered into the block below instead of
//  being spread through six files and nineteen environment variables. Read it
//  top to bottom; edit the block; rebuild; run.
//
//  WHAT IS HERE          29 LYSO:Ce plates alternating with 28 tungsten, Tyvek
//                        between, four corner capillaries each holding a 15 mm
//                        wavelength-shifting filament at shower max, one
//                        silicon photomultiplier per corner at the UPSTREAM end.
//  WHAT IS NOT           the micro-channel-plate reference and the two trigger
//                        counters (neither was used in the analysis), the
//                        downstream sensors (physically removed for this test),
//                        and lead glass (none was installed).
//
//  OUTPUT                one ROOT ntuple row per event, including EVERY detected
//                        photon's arrival time, corner and origin. Branch names
//                        match Aug26TestBeam, so its analysis macros — including
//                        the waveform emulator that reproduces the beam test's
//                        own algorithm — run on this output unchanged.
//
//  BUILD AND RUN         see README.md. To look at the geometry:
//                            ./radsimple                 (no arguments)
// =============================================================================

#include "G4RunManagerFactory.hh"
#include "G4VUserDetectorConstruction.hh"
#include "G4VUserPrimaryGeneratorAction.hh"
#include "G4UserSteppingAction.hh"
#include "G4UserStackingAction.hh"
#include "G4UserEventAction.hh"
#include "G4UserRunAction.hh"
#include "G4VUserActionInitialization.hh"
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
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4Event.hh"
#include "G4PrimaryVertex.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4OpticalPhoton.hh"
#include "G4VProcess.hh"
#include "G4SystemOfUnits.hh"
#include "G4UImanager.hh"
#include "G4UIExecutive.hh"
#include "G4VisExecutive.hh"
#include "G4AnalysisManager.hh"
#include "FTFP_BERT.hh"
#include "G4OpticalPhysics.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "Randomize.hh"
#include <vector>
#include <array>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdlib>

// #############################################################################
// ##                                                                         ##
// ##   E D I T   H E R E  — everything tunable, in one place.                ##
// ##                                                                         ##
// #############################################################################
namespace cfg {

// ---- which filament ---------------------------------------------------------
// "DSB1"  organic plastic wavelength shifter (what runs 31-38 used)
// "LUAG"  LuAG:Ce ceramic, which also scintillates on its own
// Override at run time with the first command-line argument.
std::string filament = "DSB1";

// ---- geometry, millimetres --------------------------------------------------
// From the RADiCAL papers (arXiv:2203.12806, arXiv:2401.01747) and confirmed
// with the beam-test lead. These are measured; leave them alone unless the
// hardware changed.
constexpr double tileXY      = 14.0;    // module transverse size
constexpr double lysoThick   = 1.5;     // one LYSO:Ce plate
constexpr double wThick      = 2.5;     // one tungsten plate
constexpr double tyvekThick  = 0.2032;  // Tyvek between plates
constexpr int    nLYSO       = 29;
constexpr int    nW          = 28;
constexpr double stackZ      = 124.879; // total stack length (derived, kept explicit)
constexpr double showerMaxDepth = 40.4; // filament centre, from the module front
constexpr double filLen      = 15.0;    // filament length
constexpr double cornerOff   = 3.5;     // capillary centre, in from the module edge
constexpr double capOuterR   = 0.575;   // capillary outer radius (1150 um outer diameter)
constexpr double capInnerR   = 0.475;   // capillary bore radius  ( 950 um inner diameter)
constexpr double holeR       = 0.65;    // hole drilled through the plates
// Filament radius. DSB1 is a 900 um rod in a 950 um bore, so it genuinely has
// clearance; the LuAG:Ce rod fills the bore, so it gets only a nominal dry-fit
// clearance. The rods are INSERTED, not bonded, so whatever is left is air —
// and that matters enormously for light collection (see README).
constexpr double filR_DSB1   = 0.450;
constexpr double filR_LUAG   = 0.465;

// ---- beam -------------------------------------------------------------------
constexpr double beamSpotMM   = 2.9;    // Gaussian sigma, x and y. PLACEHOLDER (H2 value)
constexpr double beamOffsetX  = 0.0;    // beam centre. The real beam was NOT centred
constexpr double beamOffsetY  = 0.0;
constexpr double beamDp       = 0.01;   // relative momentum spread, Gaussian
constexpr double beamStartZ   = -450.0; // where the electron is launched

// ---- light ------------------------------------------------------------------
double lightScale             = 1.0;    // 1.0 = true light (cluster). Pass a number on the
                                        // command line for a quick local check: true light on a
                                        // laptop is hours for a handful of events, 1e-2 is seconds.
constexpr double sensorPDE    = 0.36;   // flat photon detection efficiency
constexpr int    photonStepCap = 20000; // anti-hang guard on steps per photon

// ---- the two LuAG:Ce numbers the beam test contradicts ----------------------
// Left at their literature values so nothing changes silently. The data says the
// self-scintillation should be 0.05 or less of this, and the time constant far
// shorter (ROADMAP 7g). Change them here and rebuild to test.
constexpr double luagSelfScint = 1.0;   // scales 25000 photons/MeV
constexpr double luagTimeNs    = 60.0;  // shift AND self-scintillation constant

// ---- shift efficiency, both filaments --------------------------------------
// Neither is measured. Equal is the neutral choice; making them differ biases
// the one number the beam test measures directly, the DSB1-over-LuAG ratio.
constexpr double shiftQE      = 1.0;

} // namespace cfg
// #############################################################################
// ##   end of the edit block — below here is machinery                       ##
// #############################################################################

static const double hc_eVnm = 1239.842;          // photon energy (eV) = hc / lambda (nm)

// Photon origin codes, stored per photon and summed per event.
enum Origin { kCherenkov = 0, kDirectLYSO = 1, kShifted = 2, kFilament = 3 };

// -----------------------------------------------------------------------------
// Per-event state. SteppingAction fills it; EventAction turns it into a row.
// -----------------------------------------------------------------------------
struct EventData {
    double Elyso = 0, Ew = 0, Efil = 0, Npe = 0;
    std::array<double,4> nOrigin{};
    std::array<std::vector<double>,4> tCorner;     // arrival times, per corner
    std::vector<double> Elayer, NpeCorner, t05Up, phT, phId, phOrigin;
    void clear() {
        Elyso = Ew = Efil = Npe = 0; nOrigin.fill(0);
        for (auto& v : tCorner) v.clear();
        Elayer.assign(cfg::nLYSO, 0.); NpeCorner.assign(4, 0.);
        t05Up.assign(4, -999.); phT.clear(); phId.clear(); phOrigin.clear();
    }
};
static G4ThreadLocal EventData* gEvt = nullptr;

// -----------------------------------------------------------------------------
// GEOMETRY AND MATERIALS
// -----------------------------------------------------------------------------
class Detector : public G4VUserDetectorConstruction {
public:
    G4VPhysicalVolume* Construct() override {
        DefineMaterials();
        const bool isLuAG = (cfg::filament == "LUAG");
        auto air    = G4Material::GetMaterial("G4_AIR");
        auto lyso   = G4Material::GetMaterial("LYSO");
        auto tung   = G4Material::GetMaterial("G4_W");
        auto tyvek  = G4Material::GetMaterial("Tyvek");
        auto quartz = G4Material::GetMaterial("G4_SILICON_DIOXIDE");
        auto silic  = G4Material::GetMaterial("G4_Si");
        auto filMat = G4Material::GetMaterial(isLuAG ? "LuAG_Ce" : "DSB1");
        const double filR = isLuAG ? cfg::filR_LUAG : cfg::filR_DSB1;

        auto worldS  = new G4Box("World", 70.*mm, 70.*mm, 620.*mm);
        auto worldLV = new G4LogicalVolume(worldS, air, "World");
        worldLV->SetVisAttributes(G4VisAttributes::GetInvisible());
        auto worldPV = new G4PVPlacement(nullptr, {}, worldLV, "World", nullptr, false, 0);

        const double hXY = cfg::tileXY/2.*mm, c = cfg::cornerOff*mm;
        // Corner convention 0=(+,+) 1=(+,-) 2=(-,+) 3=(-,-), which the analysis
        // maps to the experiment's TL, TR, BL, BR.
        const G4ThreeVector corner[4] = {{+c,+c,0},{+c,-c,0},{-c,+c,0},{-c,-c,0}};

        // Every plate has the four corner bores plus the empty central one.
        auto drill = [&](G4VSolid* s, const G4String& nm) -> G4VSolid* {
            auto bore = new G4Tubs(nm+"_b", 0, cfg::holeR*mm, 200.*mm, 0, 360*deg);
            G4VSolid* out = s;
            for (int k = 0; k < 4; ++k)
                out = new G4SubtractionSolid(nm+"_d"+std::to_string(k), out, bore, nullptr, corner[k]);
            return new G4SubtractionSolid(nm+"_dc", out, bore, nullptr, G4ThreeVector(0,0,0));
        };

        auto tyvekSurf = new G4OpticalSurface("Tyvek");
        tyvekSurf->SetType(dielectric_metal); tyvekSurf->SetFinish(ground); tyvekSurf->SetModel(unified);
        auto tsMPT = new G4MaterialPropertiesTable();
        tsMPT->AddProperty("REFLECTIVITY", {1.55*eV,3.54*eV}, {0.98,0.98});
        tyvekSurf->SetMaterialPropertiesTable(tsMPT);

        auto lysoVis = new G4VisAttributes(G4Colour(0.3,0.5,1.0,0.3));
        auto wVis    = new G4VisAttributes(G4Colour(1.0,0.3,0.3,0.3)); wVis->SetForceSolid(true);
        auto qVis    = new G4VisAttributes(G4Colour(0.7,0.9,1.0,0.4));
        auto filVis  = new G4VisAttributes(isLuAG ? G4Colour(0.2,0.9,0.2) : G4Colour(1.0,0.6,0.0));
        filVis->SetForceSolid(true);
        auto pdVis   = new G4VisAttributes(G4Colour(1.0,1.0,0.0)); pdVis->SetForceSolid(true);

        // ---- the plate stack ----
        double z = -cfg::stackZ/2.*mm;
        const int nPlates = cfg::nLYSO + cfg::nW;
        for (int i = 0; i < nPlates; ++i) {
            const bool isL = (i % 2 == 0);
            const double th = (isL ? cfg::lysoThick : cfg::wThick) * mm;
            z += th/2;
            auto lv = new G4LogicalVolume(drill(new G4Box("p", hXY, hXY, th/2), "p"),
                                          isL ? lyso : tung, isL ? "LYSO" : "W");
            lv->SetVisAttributes(isL ? lysoVis : wVis);
            new G4PVPlacement(nullptr, {0,0,z}, lv, isL ? "LYSO" : "W", worldLV, false, i);
            z += th/2;
            if (i < nPlates - 1) {
                z += cfg::tyvekThick*mm/2;
                auto tlv = new G4LogicalVolume(drill(new G4Box("t", hXY, hXY, cfg::tyvekThick*mm/2), "t"),
                                               tyvek, "Tyvek");
                tlv->SetVisAttributes(G4VisAttributes::GetInvisible());
                new G4LogicalSkinSurface("TyvekSurf", tlv, tyvekSurf);
                new G4PVPlacement(nullptr, {0,0,z}, tlv, "Tyvek", worldLV, false, i);
                z += cfg::tyvekThick*mm/2;
            }
        }

        // ---- the four corner capillaries ----
        // quartz rod | [filament + air gap + quartz wall] | quartz rod, with one
        // sensor on the upstream face. The downstream end is open to air.
        const double front = -cfg::stackZ/2.*mm, back = +cfg::stackZ/2.*mm;
        const double fc = front + cfg::showerMaxDepth*mm;
        const double fLo = fc - cfg::filLen*mm/2, fHi = fc + cfg::filLen*mm/2;

        auto qUpLV = new G4LogicalVolume(new G4Tubs("qU",0,cfg::capOuterR*mm,(fLo-front)/2,0,360*deg), quartz, "QuartzUp");
        auto qDnLV = new G4LogicalVolume(new G4Tubs("qD",0,cfg::capOuterR*mm,(back-fHi)/2,0,360*deg), quartz, "QuartzDn");
        auto filLV = new G4LogicalVolume(new G4Tubs("f",0,filR*mm,cfg::filLen*mm/2,0,360*deg), filMat, "FIL");
        auto gapLV = new G4LogicalVolume(new G4Tubs("g",filR*mm,cfg::capInnerR*mm,cfg::filLen*mm/2,0,360*deg), air, "FilGap");
        auto walLV = new G4LogicalVolume(new G4Tubs("w",cfg::capInnerR*mm,cfg::capOuterR*mm,cfg::filLen*mm/2,0,360*deg), quartz, "CapWall");
        const double pdHz = 0.05*mm;
        auto pdLV  = new G4LogicalVolume(new G4Tubs("pd",0,cfg::capOuterR*mm,pdHz,0,360*deg), silic, "PD_Up");
        qUpLV->SetVisAttributes(qVis); qDnLV->SetVisAttributes(qVis);
        walLV->SetVisAttributes(qVis); filLV->SetVisAttributes(filVis); pdLV->SetVisAttributes(pdVis);

        for (int k = 0; k < 4; ++k) {
            const G4ThreeVector p = corner[k];
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,(front+fLo)/2), qUpLV, "QuartzUp", worldLV, false, k);
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,(fHi+back)/2),  qDnLV, "QuartzDn", worldLV, false, k);
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,fc),            filLV, "FIL",      worldLV, false, k);
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,fc),            gapLV, "FilGap",   worldLV, false, k);
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,fc),            walLV, "CapWall",  worldLV, false, k);
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,front-pdHz),    pdLV,  "PD_Up",    worldLV, false, k);
        }
        G4cout << "[SIM] filament " << cfg::filament << " (radius " << filR
               << " mm in a " << cfg::capInnerR << " mm bore, dry fit), light scale "
               << cfg::lightScale << G4endl;
        return worldPV;
    }

private:
    // G4OpWLS samples a shifter's emission without reference to the absorbed
    // photon's energy and ABORTS the run if the draw comes out higher. So the
    // emission band must lie entirely below the absorption band. Both filaments
    // once violated this and both killed production runs; this check makes that
    // impossible to reintroduce silently.
    static void CheckStokes(const G4String& name, G4MaterialPropertiesTable* m) {
        auto* a = m->GetProperty("WLSABSLENGTH"); auto* e = m->GetProperty("WLSCOMPONENT");
        if (!a || !e) return;
        double eAbs = -1;
        for (size_t i = 0; i < a->GetVectorLength(); ++i)
            if ((*a)[i] < 100.*mm) { eAbs = a->Energy(i); break; }
        if (eAbs < 0) return;
        size_t last = 0;
        for (size_t i = 0; i < e->GetVectorLength(); ++i) if ((*e)[i] > 0.) last = i;
        const double eEm = e->Energy(std::min(last+1, e->GetVectorLength()-1));
        G4cout << "[SIM] " << name << ": absorbs above " << eAbs/eV << " eV, emits below "
               << eEm/eV << " eV, margin " << (eAbs-eEm)/eV << " eV" << G4endl;
        if (eEm >= eAbs)
            G4Exception("Detector","STOKES",FatalException,
                ("Shifter "+name+" can emit at or above the energy it absorbs; "
                 "G4OpWLS will abort the run. Separate the two tables.").c_str());
    }

    void DefineMaterials() {
        auto nist = G4NistManager::Instance();
        for (const char* n : {"G4_AIR","G4_W","G4_Si","G4_SILICON_DIOXIDE"}) nist->FindOrBuildMaterial(n);
        auto O=nist->FindOrBuildElement("O");   auto Si=nist->FindOrBuildElement("Si");
        auto C=nist->FindOrBuildElement("C");   auto H =nist->FindOrBuildElement("H");
        auto Lu=nist->FindOrBuildElement("Lu"); auto Y =nist->FindOrBuildElement("Y");
        auto Ce=nist->FindOrBuildElement("Ce"); auto Al=nist->FindOrBuildElement("Al");

        auto lyso = new G4Material("LYSO", 7.1*g/cm3, 4);
        lyso->AddElement(Lu,0.714); lyso->AddElement(Y,0.040);
        lyso->AddElement(Si,0.064); lyso->AddElement(O,0.182);
        auto dsb1 = new G4Material("DSB1", 1.05*g/cm3, 4);
        dsb1->AddElement(Si,0.379); dsb1->AddElement(O,0.216);
        dsb1->AddElement(C,0.324);  dsb1->AddElement(H,0.081);
        auto luag = new G4Material("LuAG_Ce", 6.73*g/cm3, 4);
        luag->AddElement(Lu,0.615); luag->AddElement(Al,0.158);
        luag->AddElement(O,0.226);  luag->AddElement(Ce,0.001);
        auto tyvek = new G4Material("Tyvek", 0.38*g/cm3, 2);
        tyvek->AddElement(C,1); tyvek->AddElement(H,2);

        // Coarse grid for spectra (800..350 nm); dense grid for refractive index,
        // because Geant4 derives the photon group velocity from dn/dE.
        const std::vector<double> E6 = {1.55*eV,2.07*eV,2.48*eV,2.76*eV,3.10*eV,3.54*eV};
        const std::vector<double> E16 = {1.5498*eV,1.7712*eV,1.9997*eV,2.2140*eV,2.4311*eV,2.5830*eV,
                                         2.6953*eV,2.8178*eV,2.9173*eV,3.0240*eV,3.0996*eV,3.1791*eV,
                                         3.2627*eV,3.3509*eV,3.4440*eV,3.5424*eV};

        auto q = new G4MaterialPropertiesTable();                       // fused quartz
        q->AddProperty("RINDEX", E16, {1.4533,1.4553,1.4574,1.4595,1.4618,1.4635,1.4648,1.4663,
                                       1.4676,1.4691,1.4701,1.4713,1.4725,1.4738,1.4753,1.4769});
        q->AddProperty("ABSLENGTH", E6, {10.*m,10.*m,10.*m,10.*m,8.*m,5.*m});
        G4Material::GetMaterial("G4_SILICON_DIOXIDE")->SetMaterialPropertiesTable(q);

        auto a = new G4MaterialPropertiesTable();                       // air: n=1 so boundaries work
        a->AddProperty("RINDEX", E6, std::vector<double>(6, 1.0));
        G4Material::GetMaterial("G4_AIR")->SetMaterialPropertiesTable(a);

        auto y = new G4MaterialPropertiesTable();                       // LYSO:Ce scintillator
        y->AddProperty("RINDEX", E16, {1.7756,1.7805,1.7864,1.7926,1.7996,1.8051,1.8093,1.8143,
                                       1.8185,1.8232,1.8267,1.8305,1.8347,1.8392,1.8442,1.8497});
        y->AddProperty("ABSLENGTH", E6, std::vector<double>(6, 40.*cm));
        y->AddProperty("SCINTILLATIONCOMPONENT1", E6, {0.00,0.02,0.25,0.70,0.80,0.00});  // 420 nm
        y->AddConstProperty("SCINTILLATIONYIELD", 33200./MeV * cfg::lightScale);
        y->AddConstProperty("RESOLUTIONSCALE", 1.0);
        y->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 36.*ns);
        y->AddConstProperty("SCINTILLATIONYIELD1", 1.0);
        lyso->SetMaterialPropertiesTable(y);

        // DSB1: organic plastic shifter. Absorbs blue (LYSO's 420 nm), emits
        // green at 495 nm, 3.5 ns (arXiv:2401.01747). Absorption is zero in the
        // red and emission is zero inside the absorbing band — see CheckStokes.
        auto d = new G4MaterialPropertiesTable();
        d->AddProperty("RINDEX", E16, {1.4782,1.4825,1.4875,1.4927,1.4986,1.5030,1.5065,1.5104,
                                       1.5138,1.5174,1.5201,1.5230,1.5262,1.5296,1.5333,1.5373});
        d->AddProperty("ABSLENGTH", E6, std::vector<double>(6, 1.*m));
        d->AddProperty("WLSABSLENGTH", {1.55*eV,2.48*eV,2.58*eV,2.76*eV,3.10*eV,3.54*eV},
                                       { 1e9*mm, 1e9*mm, 1e9*mm,  2.*mm,  2.*mm,  5.*mm});
        d->AddProperty("WLSCOMPONENT",  {1.55*eV,2.07*eV,2.48*eV,2.58*eV,3.54*eV},
                                        {   0.08,   0.45,   1.00,   0.00,   0.00});
        d->AddConstProperty("WLSTIMECONSTANT", 3.5*ns);
        d->AddConstProperty("WLSMEANNUMBERPHOTONS", cfg::shiftQE);
        dsb1->SetMaterialPropertiesTable(d);

        // LuAG:Ce: ceramic shifter that ALSO scintillates from shower energy
        // deposited in it. Every number here is literature for bulk Ce:LuAG, not
        // measured for these filaments, and the beam test contradicts two of them.
        auto l = new G4MaterialPropertiesTable();
        {
            std::vector<double> nE, nV;
            for (double lam : {800.,700.,620.,560.,510.,480.,460.,440.,425.,410.,400.,390.,380.,370.,360.,350.}) {
                nE.push_back(hc_eVnm/lam*eV);
                nV.push_back(1.8205 + 0.0086/((lam/1000.)*(lam/1000.)));   // Cauchy
            }
            l->AddProperty("RINDEX", nE, nV);
            std::vector<double> aE, aL;                                    // two Ce3+ bands
            for (double lam = 800.; lam >= 350.; lam -= 10.) {
                const double alpha = 2.0*std::exp(-0.5*std::pow((lam-450.)/20.,2))
                                   + 2.0*std::exp(-0.5*std::pow((lam-345.)/15.,2));   // per mm
                aE.push_back(hc_eVnm/lam*eV);
                aL.push_back(((lam > 480.) || alpha < 1e-6 ? 1e9 : 1./alpha)*mm);
            }
            l->AddProperty("WLSABSLENGTH", aE, aL);
            l->AddProperty("ABSLENGTH", E6, std::vector<double>(6, 1.*m));
            std::vector<double> eE, eV_;                                   // Gaussian at 530 nm
            for (double lam = 800.; lam >= 500.; lam -= 10.) {             // blue side dropped:
                eE.push_back(hc_eVnm/lam*eV);                              // it is self-absorbed
                eV_.push_back(std::max(1e-6, std::exp(-0.5*std::pow((lam-530.)/40.,2))));
            }
            l->AddProperty("WLSCOMPONENT", eE, eV_);
            l->AddProperty("SCINTILLATIONCOMPONENT1", eE, eV_);
        }
        l->AddConstProperty("WLSTIMECONSTANT", cfg::luagTimeNs*ns);
        l->AddConstProperty("WLSMEANNUMBERPHOTONS", cfg::shiftQE);
        l->AddConstProperty("SCINTILLATIONYIELD", 25000./MeV * cfg::lightScale * cfg::luagSelfScint);
        l->AddConstProperty("RESOLUTIONSCALE", 1.0);
        l->AddConstProperty("SCINTILLATIONTIMECONSTANT1", cfg::luagTimeNs*ns);
        l->AddConstProperty("SCINTILLATIONYIELD1", 1.0);
        luag->SetMaterialPropertiesTable(l);

        CheckStokes("DSB1", d); CheckStokes("LuAG_Ce", l);
    }
};

// -----------------------------------------------------------------------------
// BEAM: one electron per event, Gaussian in position and momentum.
// -----------------------------------------------------------------------------
class Beam : public G4VUserPrimaryGeneratorAction {
public:
    Beam() {
        fGun = new G4ParticleGun(1);
        fGun->SetParticleDefinition(G4ParticleTable::GetParticleTable()->FindParticle("e-"));
        fGun->SetParticleMomentumDirection({0,0,1});
        fGun->SetParticleEnergy(5.*GeV);          // the macro overrides this
        fGun->SetParticlePosition({0,0,cfg::beamStartZ*mm});
    }
    ~Beam() override { delete fGun; }
    void GeneratePrimaries(G4Event* e) override {
        // Detect a /gun/energy change: if the gun holds something other than what
        // WE last set, the macro moved it, and that is the new nominal energy.
        const double now = fGun->GetParticleEnergy();
        if (fNominal < 0 || std::fabs(now - fLast) > 1e-9) fNominal = now;
        const double en = cfg::beamDp > 0 ? fNominal*(1. + G4RandGauss::shoot(0., cfg::beamDp)) : fNominal;
        fGun->SetParticleEnergy(en); fLast = en;
        // A finite spot is required physics: the plates have a real central hole
        // on the axis, and a pencil beam would travel down it unshowered.
        fGun->SetParticlePosition({cfg::beamOffsetX*mm + G4RandGauss::shoot(0., cfg::beamSpotMM*mm),
                                   cfg::beamOffsetY*mm + G4RandGauss::shoot(0., cfg::beamSpotMM*mm),
                                   cfg::beamStartZ*mm});
        fGun->GeneratePrimaryVertex(e);
    }
private:
    G4ParticleGun* fGun; double fNominal = -1, fLast = -1;
};

// -----------------------------------------------------------------------------
// STEPPING: tally energy, detect photons at the upstream sensors, tag origin.
// -----------------------------------------------------------------------------
class Stepping : public G4UserSteppingAction {
public:
    void UserSteppingAction(const G4Step* step) override {
        auto tr = step->GetTrack();
        auto pre = step->GetPreStepPoint()->GetTouchableHandle()->GetVolume();
        if (!pre) return;
        const G4String& vn = pre->GetLogicalVolume()->GetName();

        if (tr->GetDefinition() == G4OpticalPhoton::Definition()) {
            if (tr->GetCurrentStepNumber() > cfg::photonStepCap) { tr->SetTrackStatus(fStopAndKill); return; }
            auto post = step->GetPostStepPoint()->GetTouchableHandle()->GetVolume();
            if (post && post->GetLogicalVolume()->GetName() == "PD_Up") {
                // Light reaches the sensor through the upstream quartz rod. A flat
                // detection efficiency stands in for the real sensor curve.
                if (vn != "QuartzUp") { tr->SetTrackStatus(fStopAndKill); return; }
                if (G4UniformRand() < cfg::sensorPDE) {
                    const int k = post->GetCopyNo();
                    const double t = tr->GetGlobalTime()/ns;
                    const int o = OriginOf(tr);
                    if (k >= 0 && k < 4) {
                        gEvt->tCorner[k].push_back(t);
                        gEvt->phT.push_back(t); gEvt->phId.push_back(k); gEvt->phOrigin.push_back(o);
                        gEvt->Npe += 1; gEvt->NpeCorner[k] += 1;
                        if (o >= 0 && o < 4) gEvt->nOrigin[o] += 1;
                    }
                }
                tr->SetTrackStatus(fStopAndKill);
            }
            return;
        }
        const double e = step->GetTotalEnergyDeposit();
        if (e <= 0) return;
        if      (vn == "LYSO") { gEvt->Elyso += e; const int i = pre->GetCopyNo()/2;
                                 if (i >= 0 && i < cfg::nLYSO) gEvt->Elayer[i] += e/GeV; }
        else if (vn == "W")    gEvt->Ew   += e;
        else if (vn == "FIL")  gEvt->Efil += e;
    }
private:
    // Cherenkov is prompt; scintillation is LYSO's unless it was born in the
    // filament; OpWLS means the photon was absorbed and re-emitted by the shifter.
    static int OriginOf(const G4Track* tr) {
        auto p = tr->GetCreatorProcess();
        if (!p) return kDirectLYSO;
        const G4String& n = p->GetProcessName();
        if (n == "Cerenkov" || n == "Scintillation") {
            if (n == "Cerenkov") return kCherenkov;
            auto lv = tr->GetLogicalVolumeAtVertex();
            return (lv && lv->GetName() == "FIL") ? kFilament : kDirectLYSO;
        }
        return (n == "OpWLS") ? kShifted : kDirectLYSO;
    }
};

// -----------------------------------------------------------------------------
// STACKING: keep the light scale COHERENT.
//
// cfg::lightScale thins scintillation by setting a lower yield, but Cherenkov
// has no yield parameter — Geant4 produces it from the particle's velocity. So
// at a thinned light scale Cherenkov would survive in full and its share of the
// detected light would be inflated by 1/f, which is exactly wrong for the one
// component that drives the leading edge of the pulse. Thinning it here keeps
// every light source scaled by the same factor. At lightScale = 1.0 this does
// nothing at all.
// -----------------------------------------------------------------------------
class Stacking : public G4UserStackingAction {
public:
    G4ClassificationOfNewTrack ClassifyNewTrack(const G4Track* tr) override {
        if (cfg::lightScale < 1.0 && tr->GetDefinition() == G4OpticalPhoton::Definition()) {
            auto p = tr->GetCreatorProcess();
            if (p && p->GetProcessName() == "Cerenkov" && G4UniformRand() >= cfg::lightScale)
                return fKill;
        }
        return fUrgent;
    }
};

// -----------------------------------------------------------------------------
// EVENT: the electronics-free trigger and the ntuple row.
// -----------------------------------------------------------------------------
class Event : public G4UserEventAction {
public:
    void BeginOfEventAction(const G4Event*) override { if (!gEvt) gEvt = new EventData; gEvt->clear(); }
    void EndOfEventAction(const G4Event* evt) override {
        auto an = G4AnalysisManager::Instance();
        // Per corner: the arrival time of the 5%-of-light photon. This is the
        // light-level stand-in for a constant-fraction trigger; the strict
        // comparison with the beam test is done offline on the stored photons.
        int n = 0; double sum = 0;
        for (int k = 0; k < 4; ++k) {
            auto& v = gEvt->tCorner[k];
            if (v.empty()) continue;
            size_t i = (size_t)std::ceil(0.05*v.size()); if (i) --i;
            std::nth_element(v.begin(), v.begin()+i, v.end());
            gEvt->t05Up[k] = v[i]; sum += v[i]; ++n;
        }
        const double tUpMean = n ? sum/n : -999.;
        // The beam test's reference-free estimator: the difference of the two
        // diagonal corner-pair means. It cancels the event start time and, to
        // first order, a beam-position shift in x and in y.
        const double dTpair = (n == 4)
            ? 0.5*(gEvt->t05Up[0]+gEvt->t05Up[3]) - 0.5*(gEvt->t05Up[1]+gEvt->t05Up[2]) : -999.;
        double x = 0, y = 0;
        if (auto* v = evt->GetPrimaryVertex()) { x = v->GetX0()/mm; y = v->GetY0()/mm; }

        int c = 0;
        an->FillNtupleDColumn(c++, gEvt->Elyso/GeV);
        an->FillNtupleDColumn(c++, gEvt->Npe);
        an->FillNtupleDColumn(c++, dTpair);
        an->FillNtupleDColumn(c++, tUpMean);
        an->FillNtupleDColumn(c++, (double)n);
        an->FillNtupleDColumn(c++, x);
        an->FillNtupleDColumn(c++, y);
        an->FillNtupleDColumn(c++, gEvt->Ew/GeV);
        an->FillNtupleDColumn(c++, gEvt->Efil/MeV);
        for (int o = 0; o < 4; ++o) an->FillNtupleDColumn(c++, gEvt->nOrigin[o]);
        an->AddNtupleRow();
    }
};

// -----------------------------------------------------------------------------
// RUN: ntuple schema. Branch names match Aug26TestBeam so its analysis macros
// run on this output unchanged.
// -----------------------------------------------------------------------------
class Run : public G4UserRunAction {
public:
    Run() {
        auto an = G4AnalysisManager::Instance();
        an->SetDefaultFileType("root");
        an->SetFileName("radsimple_output");       // a macro overrides with /analysis/setFileName
        an->SetVerboseLevel(0);
        an->SetNtupleMerging(true);
        if (!gEvt) gEvt = new EventData;
        gEvt->clear();
        an->CreateNtuple("ev", "one row per event");
        for (const char* n : {"Elyso","Npe","dTpair","tUpMean","nT05","x","y","Ew","Efil",
                              "NpeCher","NpeDirect","NpeWLS","NpeFil"})
            an->CreateNtupleDColumn(n);
        // Vector columns bound BY REFERENCE to the per-thread event data.
        an->CreateNtupleDColumn("Elayer",    gEvt->Elayer);
        an->CreateNtupleDColumn("NpeCorner", gEvt->NpeCorner);
        an->CreateNtupleDColumn("t05Up",     gEvt->t05Up);
        an->CreateNtupleDColumn("phT",       gEvt->phT);        // THE PERFECT WAVEFORM:
        an->CreateNtupleDColumn("phId",      gEvt->phId);       // every detected photon,
        an->CreateNtupleDColumn("phOrigin",  gEvt->phOrigin);   // always stored
        an->FinishNtuple();
    }
    void BeginOfRunAction(const G4Run*) override { G4AnalysisManager::Instance()->OpenFile(); }
    void EndOfRunAction(const G4Run*) override {
        auto an = G4AnalysisManager::Instance(); an->Write(); an->CloseFile();
    }
};

class Actions : public G4VUserActionInitialization {
public:
    void BuildForMaster() const override { SetUserAction(new Run); }
    void Build() const override {
        SetUserAction(new Beam); SetUserAction(new Run);
        SetUserAction(new Event); SetUserAction(new Stepping); SetUserAction(new Stacking);
    }
};

// -----------------------------------------------------------------------------
int main(int argc, char** argv) {
    // Usage:  ./radsimple                      -> interactive, for the viewer
    //         ./radsimple macros/run.mac       -> batch
    //         ./radsimple DSB1 macros/run.mac  -> batch, filament overridden
    //         ./radsimple DSB1 1e-2 macros/run.mac -> and light thinned, for a fast local check
    const char* macro = nullptr;
    for (int i = 1; i < argc; ++i) {
        std::string s = argv[i];
        if      (s == "DSB1" || s == "LUAG")           cfg::filament = s;
        else if (s.find_first_not_of("0123456789.eE-+") == std::string::npos && !s.empty())
                                                       cfg::lightScale = std::atof(argv[i]);
        else                                           macro = argv[i];
    }
    auto* rm = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);
    rm->SetUserInitialization(new Detector);
    auto* phys = new FTFP_BERT;
    phys->ReplacePhysics(new G4EmStandardPhysics_option4);
    phys->RegisterPhysics(new G4OpticalPhysics);
    rm->SetUserInitialization(phys);
    rm->SetUserInitialization(new Actions);

    auto* vis = new G4VisExecutive; vis->Initialize();
    auto* ui = G4UImanager::GetUIpointer();
    if (macro) {
        ui->ApplyCommand(G4String("/control/execute ") + macro);
    } else {
        auto* session = new G4UIExecutive(argc, argv);     // viewer
        ui->ApplyCommand("/control/execute macros/vis.mac");
        session->SessionStart();
        delete session;
    }
    delete vis; delete rm;
    return 0;
}
