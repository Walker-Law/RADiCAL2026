// =============================================================================
//  crosstalk.cc — does light made in one RADiCAL capillary reach another
//  capillary's sensor?
//
//  Same style as ../H2/DSB1/testbeam.cc: one file, read it top to bottom.
//  The module and the eight sensors are those of the CERN H2 beam test
//  (NIM A 1068 (2024) 169737, "the paper" below; papers/2401.01747v1.pdf).
//
//  THE LIGHT
//      electron shower -> LYSO scintillates (blue, 420 nm)
//                      -> blue light crosses plates and enters capillaries
//                      -> a filament absorbs it and re-emits green
//                      -> green light travels along the capillary to a sensor.
//
//  THREE THINGS THAT ARE COUNTED SEPARATELY
//      own light      made in capillary A, arrives at a sensor of capillary A
//      CROSS-TALK     made in capillary A, arrives at a sensor of capillary B
//      direct LYSO    blue light that reaches a sensor without being shifted
//  LYSO light spreading over several capillaries BEFORE it is shifted is light
//  sharing, not cross-talk: each filament's green light is then its own light.
//
//  WHAT THE EARLIER STUDIES MISSED: in simulations/RADiCALopticalcrosstalk and
//  RADiCALphotonorigin the LYSO had no refractive index, and Geant4 deletes an
//  optical photon that enters such a material. No light could cross a plate.
//  Here LYSO has its refractive index, scintillates and transmits.
//
//  README.md says where every number comes from and which ones are assumed.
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
#include "G4OpticalSurface.hh"
#include "G4LogicalSkinSurface.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4SubtractionSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4Event.hh"
#include "G4PrimaryVertex.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4VProcess.hh"
#include "G4OpticalPhoton.hh"
#include "G4GenericMessenger.hh"
#include "G4SystemOfUnits.hh"
#include "G4UImanager.hh"
#include "G4AnalysisManager.hh"
#include "FTFP_BERT.hh"
#include "G4OpticalPhysics.hh"
#include "G4OpticalParameters.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "Randomize.hh"
#include <vector>
#include <string>
#include <cmath>

// ---------------------------------------------------------------------------
//  SETTINGS THAT A .mac FILE CAN CHANGE (no rebuild; set before /run/initialize)
// ---------------------------------------------------------------------------
namespace opt {
G4String filament      = "DSB1";  // /crosstalk/filament DSB1 or LuAG
G4double lightFraction = 0.01;    // /crosstalk/lightFraction  share of all light simulated
G4bool   tyvekWrap     = true;    // /crosstalk/tyvekWrap  Tyvek around the whole module, as in the real one
}

// ---------------------------------------------------------------------------
//  GEOMETRY NUMBERS, millimetres
// ---------------------------------------------------------------------------
namespace cfg {
constexpr double tileXY     = 14.0;    // plate width and height       (paper, Fig. 2)
constexpr double lysoThick  = 1.5;     // one LYSO:Ce plate            (paper, Sec. 2)
constexpr double wThick     = 2.5;     // one tungsten plate           (paper, Sec. 2)
constexpr int    nLYSO      = 29;      // plates                       (paper, Sec. 2)
constexpr int    nW         = 28;
constexpr double tyvekThick = 0.2032;  // Tyvek sheet, 0.008 inch      (paper, Sec. 2)
constexpr double airFilm    = 0.010;   // air between dry Tyvek and plate, taken out of the
                                       // Tyvek's thickness; any thickness acts the same (assumed)
constexpr double cornerOff  = 3.5;     // capillary from plate centre  (paper, Fig. 2)
constexpr double holeR      = 0.65;    // corner holes, 1.3 mm across  (paper, Fig. 2)
constexpr double centreR    = 0.45;    // empty centre hole, 0.9 mm    (paper, Fig. 2)
constexpr double capLength  = 183.0;   // capillary length             (paper, Sec. 2)
constexpr double capOuterR  = 0.575;   // capillary, 1.150 mm across   (paper, Sec. 2)
constexpr double capInnerR  = 0.475;   // its bore, 0.950 mm across    (paper, Sec. 2)
constexpr double filR_DSB1  = 0.450;   // DSB1 filament, 0.900 mm      (paper, Sec. 2)
constexpr double filR_LuAG  = 0.465;   // LuAG:Ce rod, dry in the bore (Aug26TestBeam)
constexpr double filLen     = 15.0;    // filament length              (paper, Sec. 2)
constexpr int    filPlate   = 9;       // LYSO plate it is centred on, first = 0 (paper, Fig. 7)
constexpr double sensorXY   = 3.0;     // sensor width                 (assumed 3 mm class)

constexpr double pitch  = lysoThick + wThick + 2*tyvekThick;
constexpr double stackZ = nLYSO*lysoThick + nW*wThick + (nLYSO+nW-1)*tyvekThick;  // 124.88
constexpr double filZ   = -stackZ/2 + filPlate*pitch + lysoThick/2;               // 40.4 deep

constexpr double beamStartZ = -200.0;
constexpr double lysoYield  = 33200.;  // photons per MeV, before lightFraction
constexpr double luagYield  = 25000.;  // LuAG:Ce scintillates by itself too
}

// Capillary numbers: 0 (+x,+y)  1 (+x,-y)  2 (-x,+y)  3 (-x,-y)
static int cornerOf(const G4ThreeVector& p) { return (p.x() < 0 ? 2 : 0) + (p.y() < 0 ? 1 : 0); }
static bool isCapillary(const G4String& n)  { return n == "CapQuartz" || n == "CapWall" || n == "Filament"; }

// What is written out for every event.
struct EventData {
    int madeInCap = 0;       // photons made in any capillary
    int reachedOther = 0;    // of those, how many entered a DIFFERENT capillary
    int lastCounted = -1;
    double edepLYSO = 0;
    std::vector<int>   born, sensor, kind, viaAir;
    std::vector<float> wavelength, time;
    void clear() { madeInCap = reachedOther = 0; lastCounted = -1; edepLYSO = 0;
                   born.clear(); sensor.clear(); kind.clear(); viaAir.clear();
                   wavelength.clear(); time.clear(); }
};
static G4ThreadLocal EventData* gEvt = nullptr;

// ---------------------------------------------------------------------------
//  DETECTOR
// ---------------------------------------------------------------------------
class Detector : public G4VUserDetectorConstruction {
public:
    Detector() {
        fMsg = new G4GenericMessenger(this, "/crosstalk/", "cross-talk study settings");
        fMsg->DeclareProperty("filament",      opt::filament,      "DSB1 or LuAG").SetCandidates("DSB1 LuAG").SetToBeBroadcasted(false);
        fMsg->DeclareProperty("lightFraction", opt::lightFraction, "0 to 1").SetParameterName("lightFraction", false).SetRange("lightFraction>0 && lightFraction<=1").SetToBeBroadcasted(false);
        fMsg->DeclareProperty("tyvekWrap",     opt::tyvekWrap,     "true or false").SetToBeBroadcasted(false);
    }
    ~Detector() override { delete fMsg; }

    G4VPhysicalVolume* Construct() override {
        Materials();
        auto mat = [](const char* n) { return G4Material::GetMaterial(n); };
        const double hXY = cfg::tileXY/2*mm, c = cfg::cornerOff*mm, half = cfg::stackZ/2*mm;
        const G4ThreeVector pos[4] = {{+c,+c,0},{+c,-c,0},{-c,+c,0},{-c,-c,0}};

        auto worldLV = new G4LogicalVolume(new G4Box("World", 30*mm, 30*mm, 250*mm), mat("G4_AIR"), "World");
        auto worldPV = new G4PVPlacement(nullptr, {}, worldLV, "World", nullptr, false, 0);
        auto place = [&](G4LogicalVolume* lv, G4ThreeVector p, int copy) {
            new G4PVPlacement(nullptr, p, lv, lv->GetName(), worldLV, false, copy, true);  // true = check overlaps
        };

        // A plate or sheet with its five holes.
        auto drilled = [&](double thick) {
            G4VSolid* s = new G4Box("plate", hXY, hXY, thick/2);
            auto corner = new G4Tubs("corner", 0, cfg::holeR*mm,   5*mm, 0, 360*deg);
            auto centre = new G4Tubs("centre", 0, cfg::centreR*mm, 5*mm, 0, 360*deg);
            for (int k = 0; k < 4; ++k) s = new G4SubtractionSolid("drilled", s, corner, nullptr, pos[k]);
            return new G4SubtractionSolid("drilled", s, centre);
        };
        const double sheet = (cfg::tyvekThick - 2*cfg::airFilm)*mm;
        auto lysoLV  = new G4LogicalVolume(drilled(cfg::lysoThick*mm), mat("LYSO"),  "LYSO");
        auto wLV     = new G4LogicalVolume(drilled(cfg::wThick*mm),    mat("G4_W"),  "W");
        auto tyvekLV = new G4LogicalVolume(drilled(sheet),             mat("Tyvek"), "Tyvek");
        new G4LogicalSkinSurface("TyvekSkin", tyvekLV, Mirror("TyvekSurface", ground,   0.97));
        new G4LogicalSkinSurface("WSkin",     wLV,     Mirror("WSurface",     polished, 0.47));

        // ---- the stack: LYSO, Tyvek, W, Tyvek, LYSO, ... ----
        double z = -half;
        for (int i = 0; i < cfg::nLYSO + cfg::nW; ++i) {
            const double t = (i%2 == 0 ? cfg::lysoThick : cfg::wThick)*mm;
            place(i%2 == 0 ? lysoLV : wLV, {0,0,z+t/2}, i/2);
            z += t;
            if (i < cfg::nLYSO + cfg::nW - 1) { place(tyvekLV, {0,0,z + cfg::tyvekThick*mm/2}, i); z += cfg::tyvekThick*mm; }
        }
        // ---- the wrap: four long sides, and both end faces with holes for the capillaries ----
        if (opt::tyvekWrap) {
            const double in = hXY + cfg::airFilm*mm, out = in + cfg::tyvekThick*mm;
            auto sideLV = new G4LogicalVolume(new G4SubtractionSolid("side", new G4Box("o", out, out, half),
                                              new G4Box("i", in, in, half + 1*mm)), mat("Tyvek"), "SideTyvek");
            new G4LogicalSkinSurface("SideSkin", sideLV, Mirror("SideSurface", ground, 0.97));
            place(sideLV, {}, 0);
            auto endLV = new G4LogicalVolume(drilled(sheet), mat("Tyvek"), "EndTyvek");
            new G4LogicalSkinSurface("EndSkin", endLV, Mirror("EndSurface", ground, 0.97));
            place(endLV, {0,0,-half - cfg::tyvekThick*mm/2}, 0);
            place(endLV, {0,0,+half + cfg::tyvekThick*mm/2}, 1);
        }

        // ---- four capillaries: solid quartz, except 15 mm holding the filament ----
        const bool   luag = (opt::filament == "LuAG");
        const double fR = (luag ? cfg::filR_LuAG : cfg::filR_DSB1)*mm, rO = cfg::capOuterR*mm, rI = cfg::capInnerR*mm;
        const double end = cfg::capLength/2*mm, fH = cfg::filLen/2*mm, lo = cfg::filZ*mm - fH, hi = cfg::filZ*mm + fH;
        const double sH = 0.05*mm;
        auto quartz = mat("G4_SILICON_DIOXIDE");
        auto upLV   = new G4LogicalVolume(new G4Tubs("up",   0,  rO, (lo+end)/2, 0, 360*deg), quartz, "CapQuartz");
        auto dnLV   = new G4LogicalVolume(new G4Tubs("down", 0,  rO, (end-hi)/2, 0, 360*deg), quartz, "CapQuartz");
        auto wallLV = new G4LogicalVolume(new G4Tubs("wall", rI, rO, fH, 0, 360*deg),         quartz, "CapWall");
        auto filLV  = new G4LogicalVolume(new G4Tubs("fil",  0,  fR, fH, 0, 360*deg), mat(luag ? "LuAG" : "DSB1"), "Filament");
        auto senLV  = new G4LogicalVolume(new G4Box("sensor", cfg::sensorXY/2*mm, cfg::sensorXY/2*mm, sH), mat("G4_Si"), "Sensor");
        // The ring between filament and wall is not placed: it stays world air.
        for (int k = 0; k < 4; ++k) {
            place(upLV,   pos[k] + G4ThreeVector(0,0,(lo-end)/2),   k);
            place(dnLV,   pos[k] + G4ThreeVector(0,0,(hi+end)/2),   k);
            place(wallLV, pos[k] + G4ThreeVector(0,0,cfg::filZ*mm), k);
            place(filLV,  pos[k] + G4ThreeVector(0,0,cfg::filZ*mm), k);
            place(senLV,  pos[k] + G4ThreeVector(0,0,-end-sH),      k);      // sensors 0-3 upstream
            place(senLV,  pos[k] + G4ThreeVector(0,0,+end+sH),      k+4);    // sensors 4-7 downstream
        }
        return worldPV;
    }

private:
    G4GenericMessenger* fMsg;

    // An opaque surface: reflects this share of the light and absorbs the rest.
    // "ground" reflects diffusely (Tyvek), "polished" like a mirror (tungsten).
    static G4OpticalSurface* Mirror(const char* name, G4OpticalSurfaceFinish finish, double reflectivity) {
        auto s = new G4OpticalSurface(name, unified, finish, dielectric_metal);
        auto t = new G4MaterialPropertiesTable();
        t->AddProperty("REFLECTIVITY", std::vector<double>{1.0*eV, 7.0*eV}, std::vector<double>(2, reflectivity));
        s->SetMaterialPropertiesTable(t);
        return s;
    }

    static void Materials() {
        auto nist = G4NistManager::Instance();
        for (const char* n : {"G4_AIR","G4_W","G4_Si","G4_SILICON_DIOXIDE"}) nist->FindOrBuildMaterial(n);
        auto el = [&](const char* n) { return nist->FindOrBuildElement(n); };
        auto lyso = new G4Material("LYSO", 7.1*g/cm3, 4);
        lyso->AddElement(el("Lu"),0.714); lyso->AddElement(el("Y"),0.040);
        lyso->AddElement(el("Si"),0.064); lyso->AddElement(el("O"),0.182);
        auto tyvek = new G4Material("Tyvek", 0.38*g/cm3, 2);
        tyvek->AddElement(el("C"),1); tyvek->AddElement(el("H"),2);
        auto dsb1 = new G4Material("DSB1", 1.05*g/cm3, 4);
        dsb1->AddElement(el("Si"),0.379); dsb1->AddElement(el("O"),0.216);
        dsb1->AddElement(el("C"),0.324);  dsb1->AddElement(el("H"),0.081);
        auto luag = new G4Material("LuAG", 6.73*g/cm3, 4);
        luag->AddElement(el("Lu"),0.615); luag->AddElement(el("Al"),0.158);
        luag->AddElement(el("O"),0.226);  luag->AddElement(el("Ce"),0.001);

        // Photon energies: 800, 599, 500, 449, 400, 350 nm.
        const std::vector<double> E = {1.55*eV, 2.07*eV, 2.48*eV, 2.76*eV, 3.10*eV, 3.54*eV};
        auto flat = [](double v) { return std::vector<double>(6, v); };

        auto air = new G4MaterialPropertiesTable();
        air->AddProperty("RINDEX", E, flat(1.0));
        G4Material::GetMaterial("G4_AIR")->SetMaterialPropertiesTable(air);

        auto q = new G4MaterialPropertiesTable();                    // fused quartz
        q->AddProperty("RINDEX",    E, {1.453,1.458,1.462,1.466,1.470,1.477});
        q->AddProperty("ABSLENGTH", E, flat(10.*m));
        G4Material::GetMaterial("G4_SILICON_DIOXIDE")->SetMaterialPropertiesTable(q);

        auto y = new G4MaterialPropertiesTable();                    // LYSO:Ce -- TRANSPARENT
        y->AddProperty("RINDEX",    E, {1.776,1.789,1.801,1.812,1.827,1.850});   // 1.82 at 420 nm
        y->AddProperty("ABSLENGTH", E, flat(40.*cm));
        y->AddProperty("SCINTILLATIONCOMPONENT1", E, {0.00,0.02,0.25,0.70,0.80,0.00});
        y->AddConstProperty("SCINTILLATIONYIELD", cfg::lysoYield*opt::lightFraction/MeV);
        y->AddConstProperty("RESOLUTIONSCALE", 1.0);
        y->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 36.*ns);
        lyso->SetMaterialPropertiesTable(y);

        // The two shifters. Geant4 aborts if a shifter emits at an energy it also
        // absorbs, so absorption is switched off (1e9 mm) in the emission band.
        // Real filaments do have a small overlap, which this model leaves out.
        const std::vector<double> aE = {1.55*eV, 2.48*eV, 2.58*eV, 2.76*eV, 3.10*eV, 3.54*eV};
        auto d = new G4MaterialPropertiesTable();                    // DSB1: 425 -> 495 nm
        d->AddProperty("RINDEX",       E,  {1.48,1.49,1.50,1.51,1.52,1.54});
        d->AddProperty("ABSLENGTH",    E,  flat(1.*m));
        d->AddProperty("WLSABSLENGTH", aE, {1e9*mm,1e9*mm,1e9*mm,2.*mm,2.*mm,5.*mm});
        d->AddProperty("WLSCOMPONENT", {1.55*eV,2.07*eV,2.48*eV,2.58*eV,3.54*eV}, {0.08,0.45,1.00,0.00,0.00});
        d->AddConstProperty("WLSTIMECONSTANT", 3.5*ns);
        dsb1->SetMaterialPropertiesTable(d);

        auto l = new G4MaterialPropertiesTable();                    // LuAG:Ce: 450 -> 530 nm
        const std::vector<double> eE = {1.55*eV,1.771*eV,2.066*eV,2.254*eV,2.339*eV,2.48*eV,2.58*eV};
        const std::vector<double> eV_ = {1e-6,   1e-4,    0.216,   0.883,   1.000,   0.755,  0.00};
        l->AddProperty("RINDEX",       E,  {1.829,1.838,1.847,1.855,1.865,1.881});
        l->AddProperty("ABSLENGTH",    E,  flat(1.*m));
        l->AddProperty("WLSABSLENGTH", aE, {1e9*mm,1e9*mm,1e9*mm,0.5*mm,11.*mm,0.53*mm});
        l->AddProperty("WLSCOMPONENT", eE, eV_);
        l->AddConstProperty("WLSTIMECONSTANT", 60.*ns);
        l->AddProperty("SCINTILLATIONCOMPONENT1", eE, eV_);
        l->AddConstProperty("SCINTILLATIONYIELD", cfg::luagYield*opt::lightFraction/MeV);
        l->AddConstProperty("RESOLUTIONSCALE", 1.0);
        l->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 60.*ns);
        luag->SetMaterialPropertiesTable(l);
    }
};

// ---------------------------------------------------------------------------
//  BEAM — one electron per event, spread evenly over the 14 x 14 mm face, as in
//  RADiCALphotonorigin, so the answer is an average over where the shower lands.
// ---------------------------------------------------------------------------
class Beam : public G4VUserPrimaryGeneratorAction {
public:
    Beam() : fGun(new G4ParticleGun(1)) {
        fGun->SetParticleDefinition(G4ParticleTable::GetParticleTable()->FindParticle("e-"));
        fGun->SetParticleMomentumDirection({0,0,1});
        fGun->SetParticleEnergy(25*GeV);                             // /gun/energy overrides this
    }
    ~Beam() override { delete fGun; }
    void GeneratePrimaries(G4Event* e) override {
        fGun->SetParticlePosition({(G4UniformRand()-0.5)*cfg::tileXY*mm,
                                   (G4UniformRand()-0.5)*cfg::tileXY*mm, cfg::beamStartZ*mm});
        fGun->GeneratePrimaryVertex(e);
    }
private:
    G4ParticleGun* fGun;
};

// ---------------------------------------------------------------------------
//  Keep the same fraction of Cherenkov light as of scintillation light.
//  (Shifted photons are never thinned: the photon they came from already was.)
// ---------------------------------------------------------------------------
class Stacking : public G4UserStackingAction {
public:
    G4ClassificationOfNewTrack ClassifyNewTrack(const G4Track* t) override {
        if (t->GetDefinition() == G4OpticalPhoton::Definition() && t->GetCreatorProcess()
            && t->GetCreatorProcess()->GetProcessName() == "Cerenkov"
            && G4UniformRand() > opt::lightFraction) return fKill;
        return fUrgent;
    }
};

// ---------------------------------------------------------------------------
//  STEPPING — follow each photon from where it was made to where it arrives.
// ---------------------------------------------------------------------------
class Stepping : public G4UserSteppingAction {
public:
    void UserSteppingAction(const G4Step* step) override {
        auto t   = step->GetTrack();
        auto pre = step->GetPreStepPoint()->GetPhysicalVolume();
        if (t->GetDefinition() != G4OpticalPhoton::Definition()) {
            if (pre->GetName() == "LYSO") gEvt->edepLYSO += step->GetTotalEnergyDeposit();
            return;
        }
        // Which capillary was this photon made in? -1 = not in a capillary.
        const bool fromCap = isCapillary(t->GetLogicalVolumeAtVertex()->GetName());
        const int  born    = fromCap ? cornerOf(t->GetVertexPosition()) : -1;
        if (fromCap && t->GetCurrentStepNumber() == 1) gEvt->madeInCap++;

        // Light map: add the path length of capillary-made light, at a random point
        // of the step. x and y are mirrored so that the capillary the photon was made
        // in is always the one at (+3.5, +3.5) mm. Only inside the plate stack.
        if (fromCap) {
            const G4ThreeVector a = step->GetPreStepPoint()->GetPosition(), b = step->GetPostStepPoint()->GetPosition();
            const G4ThreeVector p = a + G4UniformRand()*(b - a);
            if (std::abs(p.z()) < cfg::stackZ/2*mm)
                G4AnalysisManager::Instance()->FillH2(0, (born & 2 ? -1 : 1)*p.x()/mm, (born & 1 ? -1 : 1)*p.y()/mm,
                                                      step->GetStepLength()/mm);
        }

        auto post = step->GetPostStepPoint()->GetPhysicalVolume();
        if (!post || post == pre) return;

        // Did it get into a different capillary? Count each photon once.
        if (fromCap && isCapillary(post->GetName()) && post->GetCopyNo() != born
            && gEvt->lastCounted != t->GetTrackID()) {
            gEvt->reachedOther++; gEvt->lastCounted = t->GetTrackID();
        }

        if (post->GetName() != "Sensor") return;
        const G4String& how = t->GetCreatorProcess()->GetProcessName();
        gEvt->born.push_back(born);
        gEvt->sensor.push_back(post->GetCopyNo());
        gEvt->kind.push_back(how == "OpWLS" ? 0 : how == "Scintillation" ? 1 : how == "Cerenkov" ? 2 : 3);
        gEvt->viaAir.push_back(isCapillary(pre->GetName()) ? 0 : 1);
        gEvt->wavelength.push_back(1239.842/(t->GetTotalEnergy()/eV));
        gEvt->time.push_back(t->GetGlobalTime()/ns);
        t->SetTrackStatus(fStopAndKill);
    }
};

// ---------------------------------------------------------------------------
//  OUTPUT — tree "ev", one row per event.
// ---------------------------------------------------------------------------
class Event : public G4UserEventAction {
public:
    void BeginOfEventAction(const G4Event*) override { gEvt->clear(); }
    void EndOfEventAction(const G4Event* e) override {
        auto an = G4AnalysisManager::Instance();
        auto v = e->GetPrimaryVertex();
        an->FillNtupleDColumn(0, v->GetPrimary()->GetKineticEnergy()/GeV);
        an->FillNtupleDColumn(1, v->GetX0()/mm);
        an->FillNtupleDColumn(2, v->GetY0()/mm);
        an->FillNtupleDColumn(3, gEvt->edepLYSO/GeV);
        an->FillNtupleIColumn(4, gEvt->madeInCap);
        an->FillNtupleIColumn(5, gEvt->reachedOther);
        an->FillNtupleDColumn(6, opt::lightFraction);
        an->FillNtupleIColumn(7, opt::filament == "LuAG" ? 1 : 0);
        an->FillNtupleIColumn(8, opt::tyvekWrap ? 1 : 0);
        an->AddNtupleRow();
    }
};

class Run : public G4UserRunAction {
public:
    Run() {
        if (!gEvt) gEvt = new EventData;
        auto an = G4AnalysisManager::Instance();
        an->SetDefaultFileType("root");
        an->SetFileName("crosstalk");             // /analysis/setFileName overrides this
        an->SetVerboseLevel(0);
        an->SetNtupleMerging(true);
        an->CreateH2("lightMap", "path length of light made in one capillary (mm)", 140, -7., 7., 140, -7., 7.);
        an->CreateNtuple("ev", "one row per event");
        an->CreateNtupleDColumn("beamEnergy");    // GeV
        an->CreateNtupleDColumn("x");             // where the electron entered, mm
        an->CreateNtupleDColumn("y");
        an->CreateNtupleDColumn("edepLYSO");      // GeV
        an->CreateNtupleIColumn("madeInCap");     // photons made in any capillary
        an->CreateNtupleIColumn("reachedOther");  // of those, entered a different capillary
        an->CreateNtupleDColumn("lightFraction");
        an->CreateNtupleIColumn("luag");          // 0 = DSB1, 1 = LuAG:Ce
        an->CreateNtupleIColumn("tyvekWrap");
        // One entry per photon arriving at a sensor:
        an->CreateNtupleIColumn("born",       gEvt->born);        // capillary it was made in, -1 = none
        an->CreateNtupleIColumn("sensor",     gEvt->sensor);      // 0-3 upstream, 4-7 downstream; capillary = sensor % 4
        an->CreateNtupleIColumn("kind",       gEvt->kind);        // 0 shifted, 1 scintillation, 2 Cherenkov, 3 other
        an->CreateNtupleIColumn("viaAir",     gEvt->viaAir);      // 1 = hit the sensor from the air, not through a capillary
        an->CreateNtupleFColumn("wavelength", gEvt->wavelength);  // nm
        an->CreateNtupleFColumn("time",       gEvt->time);        // ns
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
        SetUserAction(new Beam); SetUserAction(new Run); SetUserAction(new Event);
        SetUserAction(new Stepping); SetUserAction(new Stacking);
    }
};

// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    auto* rm = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);
    rm->SetUserInitialization(new Detector);
    auto* phys = new FTFP_BERT;
    phys->ReplacePhysics(new G4EmStandardPhysics_option4);
    phys->RegisterPhysics(new G4OpticalPhysics);
    // Without this line Geant4 delays every shifted photon by exactly the decay time, instead of by a random decay.
    G4OpticalParameters::Instance()->SetWLSTimeProfile("exponential");
    rm->SetUserInitialization(phys);
    rm->SetUserInitialization(new Actions);
    const int status = G4UImanager::GetUIpointer()->ApplyCommand(
        G4String("/control/execute ") + (argc > 1 ? argv[1] : "../test.mac"));
    delete rm;
    return status;
}
