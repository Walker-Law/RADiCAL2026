// =============================================================================
//  testbeam.cc — a simplified RADiCAL module with DSB1 capillaries.
//
//  The module is a shashlik stack: LYSO:Ce plates alternating with tungsten,
//  with a Tyvek sheet between plates and Tyvek wrapped around all six sides, and
//  four quartz fibres running through the corners. Each fibre carries a
//  short wavelength-shifting segment at shower depth, and a photosensor on its
//  upstream end.
//
//  SETUP: the August 2026 CERN T10 beam test -- electrons, muons, pions and protons
//  of 1 to 11 GeV/c (positive beam up to 5 GeV/c, negative from 7 GeV/c), and
//  sensors read out on the UPSTREAM end only. At T10 the downstream sensor card was mounted
//  but had no power. By default the downstream fibre ends are open; downstream=1 puts the
//  unpowered sensors there (see "Fibre ends" below).
//  The CERN H2 version (25-150 GeV, sensors at both ends) is in ../../H2/.
//
//  The light chain, which is the whole point of tracking optical photons:
//      electron shower -> LYSO scintillates (blue, 420 nm)
//                      -> some blue light enters a corner fibre
//                      -> the wavelength shifter absorbs it and re-emits green
//                      -> green light is guided to the sensor and counted.
//
//  Everything you might want to change is in the block below.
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
#include <map>
#ifdef VIEWER                 // only for looking at the model: cmake -DVIEWER=ON (see view_module.mac)
#include "G4UIExecutive.hh"
#include "G4VisExecutive.hh"
#include "G4VisAttributes.hh"
#include "G4LogicalVolumeStore.hh"
#endif
#include <cmath>

// ---------------------------------------------------------------------------
//  SETTINGS — edit these, then rebuild.
// ---------------------------------------------------------------------------
namespace cfg {

// Module, in millimetres.
constexpr double tileXY     = 14.0;    // plate width and height
constexpr double lysoThick  = 1.5;     // one LYSO:Ce plate
constexpr double wThick     = 2.5;     // one tungsten plate
constexpr int    nLYSO      = 29;      // plates, alternating with tungsten
constexpr int    nW         = 28;
constexpr double tyvekThick = 0.2032;  // Tyvek sheet, 0.008 inch (NIM A 1068 (2024) 169737, Sec. 2)
constexpr double airFilm    = 0.010;   // air between the dry Tyvek and what it touches, taken
                                       // out of the sheet's thickness (assumed)
double           tyvekRefl  = 0.97;    // share of light Tyvek reflects; the rest is absorbed
double           lysoRough  = 0.0;     // roughness of the LYSO faces: spread of their tilt, radians; 0 = polished
double           beamSigma  = 0.0;     // 0 = even square, below; else a centred Gaussian beam of this width, mm
// Light-spreading tests: arguments 4, 5 and 6 override these three, e.g.
//   ./testbeam run.mac 0.05 40.41 0.90 0 3.1
constexpr double cornerOff  = 3.5;     // fibre centre, in from the plate centre
constexpr double fibreR     = 0.5;     // fibre radius
constexpr double holeR      = 0.6;     // hole drilled through the plates
// Where the shifter sits: centred on LYSO plate 9 (counting the first plate as
// 0), 40.4 mm deep. That is shower maximum for 20-30 GeV electrons (NIM A 1068
// (2024) 169737, Fig. 7), NOT for 120 GeV, which peaks deeper (plates 11-13).
constexpr int    wlsPlate   = 9;       // LYSO plate the shifter is centred on
double           wlsDepth   = wlsPlate*(lysoThick + wThick + 2*tyvekThick) + lysoThick/2;  // = 40.41 mm
// A third argument overrides the depth, e.g.  ./testbeam run.mac 0.005 60
constexpr double wlsLen     = 15.0;    // shifter length

// Beam: one particle per event, parallel to z, spread EVENLY over a square a little
// larger than the 14.4 mm wide module. The real beam's width and offset are put in afterwards:
// weight each event by exp(-((x-x0)^2 + (y-y0)^2)/(2 sigma^2)), using the x and y
// in the output. One run then serves every beam shape. (A particle outside the square
// would miss the module, so the missing part of a wider beam is known without simulating it.)
// Particle and momentum come from the macro: /gun/particle and /gun/momentumAmp.
constexpr double beamEnergy = 5.0;     // GeV  (used if the macro does not set one)
constexpr double beamHalf   = 8.0;     // half-width of the square, mm
constexpr double beamStartZ = -200.0;  // launch point, mm

// Light.
constexpr double lysoYield  = 33200.;  // photons per MeV, before lightFraction
constexpr double lysoDecay  = 36.;     // ns
constexpr double wlsDecay   = 3.5;     // ns
constexpr double sensorPDE  = 0.36;    // flat photon detection efficiency
// Wrapped in Tyvek, light bounces for so long that following all of it would take
// days. So only this share is followed, and every photon that arrives stands for
// sensorPDE/lightFraction = 72 detected ones. The mean npe is unchanged, but npe
// fluctuates a little more: its variance gains 71 x npe. (At 0.36 each arriving
// photon is exactly one detected photon and nothing is approximated.)
// Muons and pions make far less light than electrons, so follow more of it for them:
// a second argument overrides this value, e.g.  ./testbeam run_pions.mac 0.05
double lightFraction = 0.005;

// Fibre ends. Set these on the command line by name, in any order, after the other arguments:
//   ./testbeam run.mac 0.06 40.41 0.97 0 3.1 downstream=1 gap=0.01 reflect=0.20 length=183
// Known: the card was there, unpowered, with the fibre ends pressed dry onto the sensors by
// cushions. (NIM A 1068 (2024) 169737, Sec. 3, also says no optical grease, and 183 mm long.)
double downstream = 0;       // 1 = unpowered sensors behind the downstream ends: they reflect or absorb, no signal
double upstream   = 0;       // 1 = upstream sensors with a window, so a particle crossing one makes light in it
double gap        = 0.010;   // mm of air between fibre end and sensor window; 0 = full contact    (ASSUMED)
double reflect    = 0.20;    // share of light the unpowered silicon reflects, like a mirror       (ASSUMED)
double window     = 0.30;    // mm, thickness of the sensor window                                 (ASSUMED)
double windowN    = 1.57;    // its refractive index: silicone, Hamamatsu S14160 data sheet        (ASSUMED the same)
double sensorXY   = 3.0;     // mm, width of one sensor
double aimX = 0, aimY = 0;   // mm, moves the beam sideways: x=3.5 y=3.5 aims at one capillary
double windowOnly = 0;       // 1 = follow only light made in the upstream windows: seconds instead of hours, for sensor hits alone
double length     = 0;       // mm, fibre length, sticking out equally at both ends; 0 = ends at the Tyvek wrap
// Material in the beam in front of the module, after the last magnet. Switched on with beamline=1.
// Amounts: arXiv 2507.02567, Sec. 1. Order and spacing: its Fig. 1. "distance" is NOT in our notes (ASSUMED).
//   1.8 % X0 of windows, short air gaps and fibre detector  (all put at the start: ASSUMED)
//   scintillator S0, 1 % | first Cherenkov counter: aluminium windows 2 x 1.6 %, 3.63 m of CO2
//   second Cherenkov counter: 3.25 m of CO2 | scintillator S1, 1 % | air, "distance" metres | module
// S0 to S1 is 8.17 m. The mirrors in the counters are not in that list, so they are left out here too.
double beamline   = 0;       // 1 = put this material in; the beam then starts in front of it
double distance   = 5;       // m of air from S1 to the front of the module                        (ASSUMED)
double gas        = 0.4;     // bar of CO2 in both counters: 1.3 at 3 GeV, 0.4 at 5, 0.2 at 7, 0.15 at 9, 0.06 at 11
double thick      = 1;       // multiplies all the solid material, to see how the result depends on it
double slabXY     = 150;     // mm, half-width of that material; larger only to see it better in the viewer
double stopFront  = 0;       // 1 = stop everything at the front of the module: only the material is simulated
double frontZ     = 0;       // z of the plane where arriving particles are written down, filled in by the geometry
// These act only with downstream=1 or upstream=1, except length. Not included: the few cells a particle
// fires by crossing the silicon itself, and light the powered silicon reflects.
double fibreEnd   = 0;       // z of the downstream fibre ends, filled in by the geometry

} // namespace cfg
// ---------------------------------------------------------------------------

// Per-event totals, filled by the stepping action.
struct EventData {
    double edepLYSO = 0, edepW = 0, edepTotal = 0, npe = 0;
    std::vector<double> photonTime, photonFibre, photonOrigin, frontE, frontX, frontY, frontPdg;
    void clear() { edepLYSO = edepW = edepTotal = npe = 0;
                   photonTime.clear(); photonFibre.clear(); photonOrigin.clear();
                   frontE.clear(); frontX.clear(); frontY.clear(); frontPdg.clear(); }
};
static G4ThreadLocal EventData* gEvt = nullptr;

// ---------------------------------------------------------------------------
//  GEOMETRY
// ---------------------------------------------------------------------------
class Detector : public G4VUserDetectorConstruction {
public:
    G4VPhysicalVolume* Construct() override {
        Materials();
        auto air    = G4Material::GetMaterial("G4_AIR");
        auto lyso   = G4Material::GetMaterial("LYSO");
        auto tung   = G4Material::GetMaterial("G4_W");
        auto quartz = G4Material::GetMaterial("G4_SILICON_DIOXIDE");
        auto wls    = G4Material::GetMaterial("DSB1");
        auto silic  = G4Material::GetMaterial("G4_Si");
        auto tyvek  = G4Material::GetMaterial("Tyvek");

        // The air around the module is a box of its own. With beamline=1 it sits in a much longer hall: one long box for
        // everything makes Geant4 search for the plates in coarse steps, and following the light then takes about 3 times longer.
        auto worldLV = new G4LogicalVolume(new G4Box("World", 50.*mm, 50.*mm, 300.*mm), air, "World");
        G4LogicalVolume* hallLV = worldLV;
        if (cfg::beamline) hallLV = new G4LogicalVolume(new G4Box("Hall", (cfg::slabXY + 50.)*mm, (cfg::slabXY + 50.)*mm, (cfg::distance + 9.5)*m), air, "Hall");
        if (cfg::beamline) new G4PVPlacement(nullptr, {}, worldLV, "World", hallLV, false, 0);
        auto worldPV = new G4PVPlacement(nullptr, {}, hallLV, cfg::beamline ? "Hall" : "World", nullptr, false, 0);

        const double hXY = cfg::tileXY/2.*mm, c = cfg::cornerOff*mm;
        const G4ThreeVector fibrePos[4] = {{+c,+c,0},{+c,-c,0},{-c,+c,0},{-c,-c,0}};

        // Each plate has four holes for the fibres to pass through.
        auto drill = [&](G4VSolid* s, const G4String& nm) {
            auto bore = new G4Tubs(nm+"_b", 0, cfg::holeR*mm, 100.*mm, 0, 360*deg);
            G4VSolid* out = s;
            for (int k = 0; k < 4; ++k)
                out = new G4SubtractionSolid(nm+"_d"+std::to_string(k), out, bore, nullptr, fibrePos[k]);
            return out;
        };

        // ---- the plate stack: LYSO, Tyvek, W, Tyvek, LYSO, ... ----
        const double stackZ = cfg::nLYSO*cfg::lysoThick + cfg::nW*cfg::wThick
                            + (cfg::nLYSO + cfg::nW - 1)*cfg::tyvekThick;       // = 124.88 mm
        auto rough = new G4OpticalSurface("LysoSurface", unified, ground, dielectric_dielectric);
        rough->SetSigmaAlpha(cfg::lysoRough);
        double z = -stackZ/2.*mm;
        for (int i = 0; i < cfg::nLYSO + cfg::nW; ++i) {
            const bool isLyso = (i % 2 == 0);
            const double th = (isLyso ? cfg::lysoThick : cfg::wThick) * mm;
            z += th/2;
            auto lv = new G4LogicalVolume(drill(new G4Box("p", hXY, hXY, th/2), "p"),
                                          isLyso ? lyso : tung, isLyso ? "LYSO" : "W");
            if (isLyso && cfg::lysoRough > 0) new G4LogicalSkinSurface("LysoSkin", lv, rough);
            new G4PVPlacement(nullptr, {0,0,z}, lv, isLyso ? "LYSO" : "W", worldLV, false, i);
            z += th/2 + cfg::tyvekThick*mm;                  // leave room for a Tyvek sheet
        }

        // ---- TYVEK: a sheet in every gap between plates, and a wrap on all six sides ----
        // Same geometry and surface as ../../CrossTalk. Light never enters the Tyvek:
        // its surface reflects 97% diffusely, in all directions, and absorbs the rest.
        const double half = stackZ/2.*mm, tyv = cfg::tyvekThick*mm, film = cfg::airFilm*mm;
        auto white = new G4OpticalSurface("TyvekSurface", unified, ground, dielectric_metal);
        auto whiteTable = new G4MaterialPropertiesTable();
        whiteTable->AddProperty("REFLECTIVITY", std::vector<double>{1.0*eV, 7.0*eV},
                                                std::vector<double>(2, cfg::tyvekRefl));
        white->SetMaterialPropertiesTable(whiteTable);

        // Flat sheets, with holes for the fibres: 56 between the plates, 1 on each end face.
        auto sheetLV = new G4LogicalVolume(drill(new G4Box("t", hXY, hXY, tyv/2 - film), "t"), tyvek, "Tyvek");
        new G4LogicalSkinSurface("TyvekSkin", sheetLV, white);
        z = -half - tyv/2;                                   // centre of the front end sheet
        for (int i = 0; i <= cfg::nLYSO + cfg::nW; ++i) {
            new G4PVPlacement(nullptr, {0,0,z}, sheetLV, "Tyvek", worldLV, false, i);
            z += (i % 2 == 0 ? cfg::lysoThick : cfg::wThick)*mm + tyv;
        }
        // The four long sides: a square tube around the stack.
        const double in = hXY + film, out = in + tyv;
        auto sideLV = new G4LogicalVolume(new G4SubtractionSolid("side", new G4Box("o", out, out, half),
                                          new G4Box("i", in, in, half + 1.*mm)), tyvek, "TyvekSide");
        new G4LogicalSkinSurface("TyvekSideSkin", sideLV, white);
        new G4PVPlacement(nullptr, {}, sideLV, "TyvekSide", worldLV, false, 0);
        G4cout << "TYVEK: between all plates and wrapped around all six sides; stack "
               << stackZ << " mm, shifter centred " << cfg::wlsDepth << " mm deep" << G4endl;

        // ---- four fibres: quartz, with a shifter segment at shower depth ----
        // They pass through the end sheets, so the sensors sit just outside the wrap.
        const double extra = cfg::length > 0 ? (cfg::length*mm - 2*(half + tyv))/2 : 0;   // sticking out, each end
        if (extra < 0) G4Exception("Detector", "length", FatalException, "length is shorter than the module");
        const double front = -half - tyv - extra, back = +half + tyv + extra;
        cfg::fibreEnd = back;
        const double wLo = -half + (cfg::wlsDepth - cfg::wlsLen/2)*mm;
        const double wHi = -half + (cfg::wlsDepth + cfg::wlsLen/2)*mm;
        auto upLV  = new G4LogicalVolume(new G4Tubs("u",0,cfg::fibreR*mm,(wLo-front)/2,0,360*deg), quartz, "FibreUp");
        auto dnLV  = new G4LogicalVolume(new G4Tubs("d",0,cfg::fibreR*mm,(back-wHi)/2,0,360*deg), quartz, "FibreDn");
        auto wlsLV = new G4LogicalVolume(new G4Tubs("w",0,cfg::fibreR*mm,cfg::wlsLen*mm/2,0,360*deg), wls, "WLS");
        const double pdHz = 0.05*mm;
        auto pdLV  = new G4LogicalVolume(new G4Tubs("s",0,cfg::fibreR*mm,pdHz,0,360*deg), silic, "Sensor");

        for (int k = 0; k < 4; ++k) {
            const G4ThreeVector p = fibrePos[k];
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,(front+wLo)/2), upLV,  "FibreUp", worldLV, false, k);
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,(wHi+back)/2),  dnLV,  "FibreDn", worldLV, false, k);
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,(wLo+wHi)/2),   wlsLV, "WLS",     worldLV, false, k);
            if (!cfg::upstream)
            new G4PVPlacement(nullptr, p+G4ThreeVector(0,0,front-pdHz),    pdLV,  "Sensor",  worldLV, false, k);
        }

        // ---- material in the beam ----
        cfg::frontZ = front - 5.*mm;                          // just in front of the upstream sensors
        if (cfg::beamline) {
            const double s1 = cfg::frontZ - cfg::distance*m, s0 = s1 - 8.17*m;
            auto slab = [&](const char* name, double x0, const char* material, double at) {      // x0: share of a radiation length
                auto mat = G4Material::GetMaterial(material); const double t = x0*cfg::thick*mat->GetRadlen();
                auto lv = new G4LogicalVolume(new G4Box(name, cfg::slabXY*mm, cfg::slabXY*mm, t/2), mat, name);
                new G4PVPlacement(nullptr, {0,0,at}, lv, name, hallLV, false, 0);
                G4cout << "BEAMLINE: " << name << " " << 100*x0*cfg::thick << " % X0, " << t/mm << " mm of " << material
                       << ", " << (cfg::frontZ - at)/m << " m before the module" << G4endl; };
            auto counter = [&](const char* name, double from, double len) {
                auto lv = new G4LogicalVolume(new G4Box(name, cfg::slabXY*mm, cfg::slabXY*mm, len/2), G4Material::GetMaterial("Co2"), name);
                new G4PVPlacement(nullptr, {0,0,from + len/2}, lv, name, hallLV, false, 0);
                G4cout << "BEAMLINE: " << name << " gas " << 100*len/G4Material::GetMaterial("Co2")->GetRadlen() << " % X0" << G4endl; };
            slab("Other", 0.018, "G4_Al", s0 - 50.*mm);
            slab("S0", 0.010, "G4_POLYSTYRENE", s0);
            const double c0 = s0 + 0.40*m, c1 = s1 - 0.40*m - 3.25*m;
            slab("C0in", 0.016, "G4_Al", c0 - 5.*mm); counter("C0", c0, 3.63*m); slab("C0out", 0.016, "G4_Al", c0 + 3.63*m + 5.*mm);
            counter("C1", c1, 3.25*m);
            slab("S1", 0.010, "G4_POLYSTYRENE", s1);
        }

        // ---- sensors with a window: fibre end, thin air gap, window, silicon ----
        auto clear = G4Material::GetMaterial("Window");
        const double hS = cfg::sensorXY/2*mm, hW = cfg::window/2*mm, g = cfg::gap*mm;
        auto winBox = new G4Box("win", hS, hS, hW), siBox = new G4Box("si", hS, hS, pdHz);
        if (cfg::downstream) {
            auto winLV = new G4LogicalVolume(winBox, clear, "DnWindow");
            auto siLV  = new G4LogicalVolume(siBox,  silic, "DnSilicon");
            auto mirror = new G4OpticalSurface("SiliconSurface", unified, polished, dielectric_metal);
            auto table  = new G4MaterialPropertiesTable();
            table->AddProperty("REFLECTIVITY", std::vector<double>{1.0*eV, 7.0*eV}, std::vector<double>(2, cfg::reflect));
            mirror->SetMaterialPropertiesTable(table);
            new G4LogicalSkinSurface("SiliconSkin", siLV, mirror);
            for (int k = 0; k < 4; ++k) {
                new G4PVPlacement(nullptr, fibrePos[k]+G4ThreeVector(0,0,back+g+hW),          winLV, "DnWindow",  worldLV, false, k);
                new G4PVPlacement(nullptr, fibrePos[k]+G4ThreeVector(0,0,back+g+2*hW+pdHz),   siLV,  "DnSilicon", worldLV, false, k);
            }
        }
        if (cfg::upstream) {
            auto winLV = new G4LogicalVolume(winBox, clear, "UpWindow");
            auto siLV  = new G4LogicalVolume(siBox,  silic, "Sensor");
            for (int k = 0; k < 4; ++k) {
                new G4PVPlacement(nullptr, fibrePos[k]+G4ThreeVector(0,0,front-g-hW),         winLV, "UpWindow",  worldLV, false, k);
                new G4PVPlacement(nullptr, fibrePos[k]+G4ThreeVector(0,0,front-g-2*hW-pdHz),  siLV,  "Sensor",    worldLV, false, k);
            }
        }
#ifdef VIEWER
        // colours: red, green, blue, how solid
        const std::map<std::string, G4Colour> colours = {
            {"LYSO", {0.2,0.7,1.0,0.22}}, {"W", {0.35,0.35,0.4,0.18}}, {"FibreUp", {0.75,0.9,1.0,0.5}}, {"FibreDn", {0.75,0.9,1.0,0.5}}, {"WLS", {0.1,0.9,0.1,1}},
            {"Sensor", {1.0,0.1,0.1,1}}, {"UpWindow", {0.2,0.6,1.0,0.35}}, {"DnSilicon", {1.0,0.55,0.0,1}}, {"DnWindow", {0.2,0.6,1.0,0.35}},
            {"S0", {1.0,0.85,0.0,1}}, {"S1", {1.0,0.85,0.0,1}}, {"C0", {0.7,0.4,1.0,0.6}}, {"C1", {0.7,0.4,1.0,0.6}},
            {"C0in", {0.8,0.8,0.8,1}}, {"C0out", {0.8,0.8,0.8,1}}, {"Other", {0.6,0.6,0.6,1}}};
        for (auto lv : *G4LogicalVolumeStore::GetInstance()) {
            auto c = colours.find(lv->GetName());
            if (c == colours.end()) { lv->SetVisAttributes(G4VisAttributes::GetInvisible()); continue; }   // air and Tyvek are not drawn
            auto look = new G4VisAttributes(c->second); look->SetForceSolid(true); lv->SetVisAttributes(look);
        }
#endif
        return worldPV;
    }

private:
    void Materials() {
        auto nist = G4NistManager::Instance();
        for (const char* n : {"G4_AIR","G4_W","G4_Si","G4_SILICON_DIOXIDE","G4_Al","G4_POLYSTYRENE"}) nist->FindOrBuildMaterial(n);
        auto O  = nist->FindOrBuildElement("O");  auto Si = nist->FindOrBuildElement("Si");
        auto C  = nist->FindOrBuildElement("C");  auto H  = nist->FindOrBuildElement("H");
        auto Lu = nist->FindOrBuildElement("Lu"); auto Y  = nist->FindOrBuildElement("Y");

        auto lyso = new G4Material("LYSO", 7.1*g/cm3, 4);
        lyso->AddElement(Lu,0.714); lyso->AddElement(Y,0.040);
        lyso->AddElement(Si,0.064); lyso->AddElement(O,0.182);
        auto wls = new G4Material("DSB1", 1.05*g/cm3, 4);          // DSB1: an organic plastic shifter
        wls->AddElement(Si,0.379); wls->AddElement(O,0.216);
        wls->AddElement(C,0.324);  wls->AddElement(H,0.081);

        auto tyvek = new G4Material("Tyvek", 0.38*g/cm3, 2);       // polyethylene fibres, (CH2)n
        tyvek->AddElement(C,1); tyvek->AddElement(H,2);

        auto co2 = new G4Material("Co2", 1.84*mg/cm3*std::max(cfg::gas, 1e-3), 2, kStateGas, 293.*kelvin, std::max(cfg::gas, 1e-3)*bar);
        co2->AddElement(C,1); co2->AddElement(O,2);

        auto win = new G4Material("Window", 1.05*g/cm3, 4);        // silicone resin over the sensor
        win->AddElement(Si,0.379); win->AddElement(O,0.216);
        win->AddElement(C,0.324);  win->AddElement(H,0.081);

        // Photon energies: 1.55 eV = 800 nm (red) up to 3.54 eV = 350 nm (near UV).
        const std::vector<double> E = {1.55*eV, 2.07*eV, 2.48*eV, 2.76*eV, 3.10*eV, 3.54*eV};

        auto air = new G4MaterialPropertiesTable();                 // n = 1, so photons
        air->AddProperty("RINDEX", E, std::vector<double>(6, 1.0)); // can cross gaps
        G4Material::GetMaterial("G4_AIR")->SetMaterialPropertiesTable(air);

        auto q = new G4MaterialPropertiesTable();                   // quartz: clear guide
        q->AddProperty("RINDEX",    E, {1.455,1.459,1.462,1.466,1.470,1.477});
        q->AddProperty("ABSLENGTH", E, std::vector<double>(6, 10.*m));
        G4Material::GetMaterial("G4_SILICON_DIOXIDE")->SetMaterialPropertiesTable(q);

        auto n = new G4MaterialPropertiesTable();
        n->AddProperty("RINDEX",    E, std::vector<double>(6, cfg::windowN));
        n->AddProperty("ABSLENGTH", E, std::vector<double>(6, 1.*m));
        win->SetMaterialPropertiesTable(n);

        auto y = new G4MaterialPropertiesTable();                   // LYSO:Ce: scintillates blue
        y->AddProperty("RINDEX",    E, {1.78,1.79,1.80,1.81,1.82,1.85});
        y->AddProperty("ABSLENGTH", E, std::vector<double>(6, 40.*cm));
        y->AddProperty("SCINTILLATIONCOMPONENT1", E, {0.00,0.02,0.25,0.70,0.80,0.00});   // peak ~420 nm
        y->AddConstProperty("SCINTILLATIONYIELD", cfg::lysoYield*cfg::lightFraction/MeV);
        y->AddConstProperty("RESOLUTIONSCALE", 1.0);
        y->AddConstProperty("SCINTILLATIONTIMECONSTANT1", cfg::lysoDecay*ns);
        y->AddConstProperty("SCINTILLATIONYIELD1", 1.0);
        lyso->SetMaterialPropertiesTable(y);

        // The shifter absorbs blue and re-emits green. Geant4 requires the two
        // bands not to overlap in energy: it samples the emission spectrum
        // without looking at the absorbed photon, and aborts if the new photon
        // comes out with MORE energy than the one it replaced. So absorption is
        // switched off (1e9 mm) everywhere the material can emit.
        auto w = new G4MaterialPropertiesTable();
        w->AddProperty("RINDEX",    E, {1.48,1.49,1.50,1.51,1.52,1.54});
        w->AddProperty("ABSLENGTH", E, std::vector<double>(6, 1.*m));
        w->AddProperty("WLSABSLENGTH", {1.55*eV,2.48*eV,2.58*eV,2.76*eV,3.10*eV,3.54*eV},
                                       { 1e9*mm, 1e9*mm, 1e9*mm,  2.*mm,  2.*mm,  5.*mm});
        w->AddProperty("WLSCOMPONENT", {1.55*eV,2.07*eV,2.48*eV,2.58*eV,3.54*eV},
                                       {   0.08,   0.45,   1.00,   0.00,   0.00});   // peak ~500 nm
        w->AddConstProperty("WLSTIMECONSTANT", cfg::wlsDecay*ns);
        // No WLSMEANNUMBERPHOTONS on purpose: without it Geant4 re-emits exactly
        // one photon per absorbed photon, i.e. a shift efficiency of 1. Setting it
        // would draw the count from a POISSON distribution, which emits two or
        // more photons from a single absorption about a quarter of the time at
        // a mean of 1 -- not physical. To model an efficiency below 1, discard
        // shifted photons at that rate instead.
        wls->SetMaterialPropertiesTable(w);
    }
};

// ---------------------------------------------------------------------------
//  BEAM — one particle per event (an electron unless the macro says otherwise), even square.
// ---------------------------------------------------------------------------
class Beam : public G4VUserPrimaryGeneratorAction {
public:
    Beam() {
        fGun = new G4ParticleGun(1);
        fGun->SetParticleDefinition(G4ParticleTable::GetParticleTable()->FindParticle("e-"));
        fGun->SetParticleMomentumDirection({0,0,1});
        fGun->SetParticleEnergy(cfg::beamEnergy*GeV);
    }
    ~Beam() override { delete fGun; }
    void GeneratePrimaries(G4Event* e) override {
        const double startZ = cfg::beamline ? cfg::frontZ - (cfg::distance + 8.4)*m : cfg::beamStartZ*mm;
        if (cfg::beamSigma > 0) fGun->SetParticlePosition({(cfg::aimX + G4RandGauss::shoot(0., cfg::beamSigma))*mm,
                                   (cfg::aimY + G4RandGauss::shoot(0., cfg::beamSigma))*mm, startZ});
        else fGun->SetParticlePosition({(cfg::aimX + (2*G4UniformRand() - 1)*cfg::beamHalf)*mm,
                                   (cfg::aimY + (2*G4UniformRand() - 1)*cfg::beamHalf)*mm,
                                   startZ});
        fGun->GeneratePrimaryVertex(e);
    }
private:
    G4ParticleGun* fGun;
};

// ---------------------------------------------------------------------------
//  Keep the same share of Cherenkov light as of scintillation light. (Shifted
//  photons are never thinned: the photon they came from already was.)
// ---------------------------------------------------------------------------
class Stacking : public G4UserStackingAction {
public:
    G4ClassificationOfNewTrack ClassifyNewTrack(const G4Track* t) override {
        if (cfg::windowOnly && t->GetDefinition() == G4OpticalPhoton::Definition() && t->GetVolume()
            && t->GetVolume()->GetLogicalVolume()->GetName() != "UpWindow") return fKill;
        if (t->GetDefinition() == G4OpticalPhoton::Definition() && t->GetCreatorProcess()
            && t->GetCreatorProcess()->GetProcessName() == "Cerenkov"
            && G4UniformRand() > cfg::lightFraction) return fKill;
        return fUrgent;
    }
};

// ---------------------------------------------------------------------------
//  STEPPING — add up energy in the LYSO, and count photons at the sensors.
// ---------------------------------------------------------------------------
class Stepping : public G4UserSteppingAction {
public:
    void UserSteppingAction(const G4Step* step) override {
        auto tr  = step->GetTrack();
        auto pre = step->GetPreStepPoint()->GetTouchableHandle()->GetVolume();
        if (!pre) return;

        if (tr->GetDefinition() == G4OpticalPhoton::Definition()) {
            auto post = step->GetPostStepPoint()->GetTouchableHandle()->GetVolume();
            if (tr->GetCurrentStepNumber() == 1) fTurned = false;       // a new photon
            if (step->GetPostStepPoint()->GetPosition().z() > cfg::fibreEnd - 1e-6*mm) fTurned = true;
            if (post && post->GetLogicalVolume()->GetName() == "Sensor") {
                gEvt->npe += cfg::sensorPDE/cfg::lightFraction;
                gEvt->photonTime.push_back(tr->GetGlobalTime()/ns);
                gEvt->photonFibre.push_back(post->GetCopyNo());
                const bool cherenkov = tr->GetCreatorProcess()->GetProcessName() == "Cerenkov";
                const bool inWindow  = tr->GetLogicalVolumeAtVertex()->GetName() == "UpWindow";
                gEvt->photonOrigin.push_back((cherenkov ? (inWindow ? 2 : 1) : 0) + (fTurned ? 10 : 0));
                tr->SetTrackStatus(fStopAndKill);
            }
            return;
        }
        // Everything arriving at the front of the module, above 10 MeV: with the beam material switched on
        if (cfg::beamline) {
            const auto a = step->GetPreStepPoint()->GetPosition(), b = step->GetPostStepPoint()->GetPosition();
            if (a.z() < cfg::frontZ && b.z() >= cfg::frontZ) {
                const double f = (cfg::frontZ - a.z())/(b.z() - a.z());
                if (step->GetPostStepPoint()->GetKineticEnergy() > 10*MeV) {
                    gEvt->frontE.push_back(step->GetPostStepPoint()->GetKineticEnergy()/GeV);
                    gEvt->frontX.push_back((a.x() + f*(b.x() - a.x()))/mm); gEvt->frontY.push_back((a.y() + f*(b.y() - a.y()))/mm);
                    gEvt->frontPdg.push_back(tr->GetDefinition()->GetPDGEncoding());
                }
                if (cfg::stopFront) { tr->SetTrackStatus(fStopAndKill); return; }
            }
        }
        // Where the energy goes. The LYSO is the ACTIVE medium -- the only part
        // that makes light -- but the tungsten is where most of the shower
        // actually develops, so counting only the LYSO shows roughly a tenth of
        // the beam energy. Keeping all three apart makes the sampling fraction
        // (LYSO / total) and the containment (total / beam energy) separable.
        const double e = step->GetTotalEnergyDeposit();
        if (e <= 0) return;
        const G4String& vn = pre->GetLogicalVolume()->GetName();
        if (vn == "World" || vn == "Hall" || (cfg::beamline && step->GetPreStepPoint()->GetPosition().z() < cfg::frontZ)) return;   // air, and material in the beam
        gEvt->edepTotal += e;
        if      (vn == "LYSO") gEvt->edepLYSO += e;
        else if (vn == "W")    gEvt->edepW    += e;
    }
private:
    bool fTurned = false;     // has this photon been to the downstream end of a fibre?
};

// ---------------------------------------------------------------------------
//  OUTPUT — one row per event.
// ---------------------------------------------------------------------------
class Event : public G4UserEventAction {
public:
    void BeginOfEventAction(const G4Event*) override { if (!gEvt) gEvt = new EventData; gEvt->clear(); }
    void EndOfEventAction(const G4Event* evt) override {
        double x = 0, y = 0;
        if (auto* v = evt->GetPrimaryVertex()) { x = v->GetX0()/mm; y = v->GetY0()/mm; }
        auto an = G4AnalysisManager::Instance();
        an->FillNtupleDColumn(0, gEvt->edepLYSO /GeV);
        an->FillNtupleDColumn(1, gEvt->edepW    /GeV);
        an->FillNtupleDColumn(2, gEvt->edepTotal/GeV);
        an->FillNtupleDColumn(3, gEvt->npe);
        an->FillNtupleDColumn(4, x);
        an->FillNtupleDColumn(5, y);
        an->AddNtupleRow();
    }
};

class Run : public G4UserRunAction {
public:
    Run() {
        auto an = G4AnalysisManager::Instance();
        an->SetDefaultFileType("root");
        an->SetFileName("testbeam");          // /analysis/setFileName overrides this
        an->SetVerboseLevel(0);
        an->SetNtupleMerging(true);
        if (!gEvt) gEvt = new EventData;
        gEvt->clear();
        an->CreateNtuple("ev", "one row per event");
        an->CreateNtupleDColumn("edepLYSO");  // GeV in the LYSO plates -- the active medium
        an->CreateNtupleDColumn("edepW");     // GeV in the tungsten absorber
        an->CreateNtupleDColumn("edepTotal"); // GeV anywhere in the module, fibres included
        an->CreateNtupleDColumn("npe");       // photons detected, all four sensors
        an->CreateNtupleDColumn("x");         // where the particle entered, mm
        an->CreateNtupleDColumn("y");
        an->CreateNtupleDColumn("photonTime", gEvt->photonTime);   // ns, one entry per photon followed to a sensor
        an->CreateNtupleDColumn("photonFibre", gEvt->photonFibre); // which fibre, 0-3
        an->CreateNtupleDColumn("photonOrigin", gEvt->photonOrigin); // 0 shifted, 1 Cherenkov, 2 Cherenkov in an upstream
                                                                     // sensor window; +10 = came back from the downstream end
        an->CreateNtupleDColumn("frontE", gEvt->frontE);     // GeV, particles arriving at the module (beamline=1 only)
        an->CreateNtupleDColumn("frontX", gEvt->frontX);     // mm
        an->CreateNtupleDColumn("frontY", gEvt->frontY);
        an->CreateNtupleDColumn("frontPdg", gEvt->frontPdg); // 11 electron, 22 photon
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
        SetUserAction(new Event); SetUserAction(new Stepping);
        SetUserAction(new Stacking);
    }
};

// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    // name=value settings for the fibre ends are taken out first; the rest keep their order
    std::map<std::string, double*> named = {{"downstream", &cfg::downstream}, {"upstream", &cfg::upstream}, {"gap", &cfg::gap},
        {"reflect", &cfg::reflect}, {"window", &cfg::window}, {"index", &cfg::windowN}, {"sensor", &cfg::sensorXY}, {"length", &cfg::length}, {"beamline", &cfg::beamline}, {"distance", &cfg::distance}, {"gas", &cfg::gas},
        {"thick", &cfg::thick}, {"wide", &cfg::slabXY}, {"stop", &cfg::stopFront}, {"x", &cfg::aimX}, {"y", &cfg::aimY}, {"only", &cfg::windowOnly}};
    int kept = 1;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i]; const size_t eq = a.find('=');
        if (eq == std::string::npos) { argv[kept++] = argv[i]; continue; }
        if (!named.count(a.substr(0, eq))) { G4cerr << "Unknown setting: " << a << G4endl; return 1; }
        *named[a.substr(0, eq)] = std::stod(a.substr(eq + 1));
    }
    argc = kept;
    G4cout << "FIBRE ENDS: downstream sensors " << cfg::downstream << ", upstream window " << cfg::upstream << ", air gap " << cfg::gap
           << " mm, silicon reflects " << cfg::reflect << ", window " << cfg::window << " mm, index " << cfg::windowN << ", sensor " << cfg::sensorXY << " mm, fibre length " << cfg::length << " mm (0 = to the wrap)" << G4endl;
    if (argc > 2) cfg::lightFraction = std::stod(argv[2]);
    if (argc > 3) cfg::wlsDepth      = std::stod(argv[3]);
    if (argc > 4) cfg::tyvekRefl     = std::stod(argv[4]);
    if (argc > 5) cfg::lysoRough     = std::stod(argv[5]);
    if (argc > 6) cfg::beamSigma     = std::stod(argv[6]);
    G4cout << "SURFACES: Tyvek reflects " << cfg::tyvekRefl << ", LYSO roughness " << cfg::lysoRough
           << " rad; beam width " << cfg::beamSigma << " mm (0 = even square)" << G4endl;
    G4cout << "LIGHT: following " << cfg::lightFraction << " of it" << G4endl;
    auto* rm = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);
    rm->SetUserInitialization(new Detector);
    auto* phys = new FTFP_BERT;
    phys->ReplacePhysics(new G4EmStandardPhysics_option4);   // better low-energy EM
    phys->RegisterPhysics(new G4OpticalPhysics);             // scintillation, WLS, boundaries
    // Without this line Geant4 delays every shifted photon by exactly the decay time, instead of by a random decay.
    G4OpticalParameters::Instance()->SetWLSTimeProfile("exponential");
    rm->SetUserInitialization(phys);
    rm->SetUserInitialization(new Actions);
#ifdef VIEWER
    auto* window = new G4UIExecutive(argc, argv);
    auto* vis = new G4VisExecutive("quiet"); vis->Initialize();
    G4UImanager::GetUIpointer()->ApplyCommand(G4String("/control/execute ") + argv[1]);
    window->SessionStart(); delete window; delete vis; delete rm; return 0;
#endif
    G4UImanager::GetUIpointer()->ApplyCommand(
        G4String("/control/execute ") + (argc > 1 ? argv[1] : "run.mac"));
    delete rm;
    return 0;
}
