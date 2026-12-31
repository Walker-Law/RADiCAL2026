// DetectorConstruction — all geometry and materials live here.
// August 2026 T10 test-beam variant: same 14 x 14 mm module as RADiCALsimSIMPLE,
// upstream-only readout, run-time-selectable corner filament material.
#ifndef DetectorConstruction_h
#define DetectorConstruction_h
#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"
#include <string>

class DetectorConstruction : public G4VUserDetectorConstruction {
public:
    G4VPhysicalVolume* Construct() override;

    // Which filament is in the corner capillaries this run: "LUAG" or "DSB1",
    // read from RADSIMPLE_CAPILLARY. Aborts loudly if unset, unknown, or EJ199
    // (whose optical properties are not known yet).
    static std::string CapillaryChoice();

    // Geometry constants — public so the analysis / other code can read them.
    // (All lengths in mm; see the .cc for where each number comes from.)
    static constexpr G4double tileXY      = 14.0;     // tile is 14 x 14 mm
    static constexpr G4double lysoThick   = 1.5;      // LYSO plate thickness
    static constexpr G4double wThick      = 2.5;      // tungsten plate thickness
    static constexpr G4double tyvekThick  = 0.2032;   // Tyvek foil (0.008 inch)
    static constexpr G4int    nLYSO       = 29;
    static constexpr G4int    nW          = 28;
    // stack length = 29*1.5 + 28*2.5 + 56*0.2032 = 124.88 mm
    static constexpr G4double stackZ = nLYSO*lysoThick + nW*wThick
                                       + (nLYSO+nW-1)*tyvekThick;
    static constexpr G4double showerMaxDepth = 40.4;  // from front face: LYSO plate 9 with Tyvek, the 20-30 GeV shower max (paper Fig 7); 120 GeV peaks deeper, plates 11-13
    static constexpr G4double wlsLen      = 15.0;     // filament length at shower max
    static constexpr G4double cornerOff   = 3.5;      // fibre centre, in from edge
    static constexpr G4double fibreR      = 0.575;    // capillary OUTER radius (1150 um OD, arXiv:2401.01747)
    static constexpr G4double capInnerR   = 0.475;    // capillary BORE radius (950 um ID) -> 100 um quartz wall
    static constexpr G4double filR_DSB1   = 0.450;    // DSB1 organic plastic filament, 900 um diameter (ibid.)
    static constexpr G4double filR_LUAG   = 0.465;    // LuAG:Ce rod, fills the bore less a dry-fit clearance
    static constexpr G4double filGapUm    = 10.0;     // dry-fit air clearance, rod to bore wall (LuAG; DSB1's is set by its 900 um diameter)
    static constexpr G4double holeR       = 0.65;     // drilled hole radius in tiles

private:
    void DefineMaterials();
};
#endif
