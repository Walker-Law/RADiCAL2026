// beamfit.C — fit the beam spot and position to the module's OWN alignment data.
//
// WHY. The beam spot in this simulation is an H2 placeholder (sigma = 2.9 mm,
// centred) and the beam was neither that width nor centred: run 37 measures
// bottom-over-top 1.143 and left-over-right 1.088 in MIP-normalised capillary
// light, where a centred beam gives 1.00. Until this is fixed, sigma_E/E cannot
// be compared at all — the measurement is position-smearing dominated by the
// experiment's own account.
//
// HOW, WITHOUT BURNING BEAM TIME. Fire ONE run with the beam uniform over a
// square (RADSIMPLE_BEAM_UNIFORM_MM) and reweight it offline. A uniform sample
// covers every plausible Gaussian, so for a target spot (sigma, x0, y0) each
// event just carries w = exp(-((x-x0)^2+(y-y0)^2) / 2 sigma^2). Scanning the
// three parameters is then arithmetic on a file you already have, and the
// weights never blow up the way they would reweighting one Gaussian to a wider
// one.
//
// WHAT IS MATCHED, all three from the experiment's QCv2 output:
//   bottom/top   (BL+BR)/(TL+TR) of per-capillary light  -> fixes the y offset
//   left/right   (TL+BL)/(TR+BR)                         -> fixes the x offset
//   miss         fraction with Sum-LG below 300 ADC-eq   -> fixes the width
// The two asymmetries alone cannot separate offset from width (a wider beam
// dilutes any offset), which is why the miss fraction has to be in the fit.
//
// Corner convention 0=(+,+) 1=(+,-) 2=(-,+) 3=(-,-) mapped to TL,TR,BL,BR, the
// same mapping tb26_emulate.C uses. If the fitted offsets come out with the
// signs swapped between x and y, that mapping is the thing to check first.
//
// Usage:  root -l -b -q 'analysis/beamfit.C("build/rootfiles/dsb1_uniform/E5GeV.root", 1.143, 1.088, 7.8)'
//         (defaults are run 37, DSB1 at 5 GeV)

#include "TFile.h"
#include "TTree.h"
#include <vector>
#include <cstdio>
#include <cmath>

void beamfit(const char* file = "build/rootfiles/dsb1_uniform/E5GeV.root",
             double measBT = 1.143, double measLR = 1.088, double measMissPct = 7.8,
             double errBT = 0.014, double errLR = 0.014, double errMiss = 1.0,
             double npeMiss = 560.)
{
    TFile f(file);
    if (f.IsZombie()) { printf("cannot open %s\n", file); return; }
    TTree* t = (TTree*)f.Get("ev");
    if (!t) { printf("no tree\n"); return; }
    std::vector<double>* nc = nullptr; double x, y, Npe;
    t->SetBranchAddress("NpeCorner", &nc); t->SetBranchAddress("x", &x);
    t->SetBranchAddress("y", &y);        t->SetBranchAddress("Npe", &Npe);

    const long n = t->GetEntries();
    std::vector<double> ex(n), ey(n), eN(n), c0(n), c1(n), c2(n), c3(n);
    long kept = 0;
    for (long i = 0; i < n; ++i) {
        t->GetEntry(i);
        if (!nc || nc->size() < 4) continue;
        ex[kept]=x; ey[kept]=y; eN[kept]=Npe;
        c0[kept]=(*nc)[0]; c1[kept]=(*nc)[1]; c2[kept]=(*nc)[2]; c3[kept]=(*nc)[3];
        ++kept;
    }
    printf("%ld events from %s\n", kept, file);
    { double mnx=1e9,mxx=-1e9,mny=1e9,mxy=-1e9;
      for (long i=0;i<kept;++i){ mnx=std::min(mnx,ex[i]); mxx=std::max(mxx,ex[i]);
                                 mny=std::min(mny,ey[i]); mxy=std::max(mxy,ey[i]); }
      printf("generated over x [%.1f, %.1f], y [%.1f, %.1f] mm\n", mnx,mxx,mny,mxy);
      if (mxx-mnx < 10.) printf("  [!] that is narrow for a reweighting fit — was this run made with "
                                "RADSIMPLE_BEAM_UNIFORM_MM? Results outside the generated range are unreliable.\n"); }

    printf("\ntarget (measured): bottom/top %.3f +/- %.3f, left/right %.3f +/- %.3f, miss %.1f%% +/- %.1f\n",
           measBT, errBT, measLR, errLR, measMissPct, errMiss);
    printf("%-7s %-7s %-7s %9s %9s %8s %9s %8s\n",
           "sigma", "x0", "y0", "bot/top", "left/rt", "miss%", "chi2", "N_eff");

    double best = 1e30, bs=0, bx=0, by=0, bBT=0, bLR=0, bM=0, bNeff=0;
    for (double sig = 1.5; sig <= 6.01; sig += 0.25)
    for (double x0 = -3.0; x0 <= 3.01; x0 += 0.25)
    for (double y0 = -3.0; y0 <= 3.01; y0 += 0.25) {
        const double inv2s2 = 1.0/(2.0*sig*sig);
        double w[4] = {0,0,0,0}, sw = 0, sw2 = 0, swMiss = 0;
        for (long i = 0; i < kept; ++i) {
            const double dx = ex[i]-x0, dy = ey[i]-y0;
            const double ww = std::exp(-(dx*dx + dy*dy)*inv2s2);
            if (ww < 1e-12) continue;
            sw += ww; sw2 += ww*ww;
            w[0]+=ww*c0[i]; w[1]+=ww*c1[i]; w[2]+=ww*c2[i]; w[3]+=ww*c3[i];
            if (eN[i] < npeMiss) swMiss += ww;
        }
        if (sw <= 0) continue;
        const double neff = sw*sw/sw2;                 // effective sample size
        if (neff < 100) continue;                      // too few events carry the weight
        const double bt = (w[2]+w[3])/(w[0]+w[1]);
        const double lr = (w[0]+w[2])/(w[1]+w[3]);
        const double ms = 100.0*swMiss/sw;
        const double chi2 = std::pow((bt-measBT)/errBT,2) + std::pow((lr-measLR)/errLR,2)
                          + std::pow((ms-measMissPct)/errMiss,2);
        if (chi2 < best) { best=chi2; bs=sig; bx=x0; by=y0; bBT=bt; bLR=lr; bM=ms; bNeff=neff; }
    }
    if (best > 1e29) { printf("no acceptable point — the generated sample does not cover the target.\n"); return; }
    printf("%-7.2f %-7.2f %-7.2f %9.3f %9.3f %8.1f %9.1f %8.0f   <-- best\n",
           bs, bx, by, bBT, bLR, bM, best, bNeff);
    printf("\nBest fit: sigma = %.2f mm, centre (%.2f, %.2f) mm, chi2 = %.1f for 3 points\n", bs, bx, by, best);
    printf("Set it with:  RADSIMPLE_BEAM_SPOT_MM=%.2f RADSIMPLE_BEAM_OFFSET_X_MM=%.2f RADSIMPLE_BEAM_OFFSET_Y_MM=%.2f\n", bs, bx, by);
    printf("\nN_eff %.0f of %ld events carry the weight at the best point. Below a few hundred the\n"
           "fit is sampling noise, not physics — widen RADSIMPLE_BEAM_UNIFORM_MM or add events.\n", bNeff, kept);
}
