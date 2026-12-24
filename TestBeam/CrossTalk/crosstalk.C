// crosstalk.C — cross-talk fraction from the crosstalk_*.root files.
// Run it in the folder that holds them:   root -l ../crosstalk.C
//
//   cross-talk fraction = (made in one capillary, arrived at ANOTHER one's sensor)
//                       / (made in any capillary, arrived at any sensor)
//
// Error bars are 68% Clopper-Pearson intervals: right for small counts, and
// when no photon crossed they give an upper limit.  Missing files are skipped,
// and a file with the wrong number of events or beam energy is refused (a run that
// was stopped early, or a mixed-up name).  If you change /run/beamOn in the
// _wrapped macros, pass the new
// number:   root -l '../crosstalk.C(400)'
#include "TFile.h"
#include "TTree.h"
#include "TCanvas.h"
#include "TH1F.h"
#include "TGraphAsymmErrors.h"
#include "TEfficiency.h"
#include "TLegend.h"
#include "TLatex.h"
#include "TArrow.h"
#include "TSystem.h"
#include <vector>
#include <cstdio>
#include <cmath>

void crosstalk(int expectedEvents = 4000)
{
    struct Case { const char* file; double E; int group; };
    // Main result: Tyvek wrapped around the whole module, as in the real one.
    // The runs without "_wrapped" have no wrap and lose all light that leaves the plates; comparison only.
    const std::vector<Case> cases = {
        {"DSB1_5GeV_wrapped",5,0}, {"DSB1_25GeV_wrapped",25,0}, {"DSB1_50GeV_wrapped",50,0}, {"DSB1_100GeV_wrapped",100,0},
        {"LuAG_25GeV_wrapped",25,1},
        {"DSB1_5GeV",5,2}, {"DSB1_25GeV",25,2}, {"DSB1_50GeV",50,2}, {"DSB1_100GeV",100,2}, {"test",25,3} };
    const char* label[3] = {"DSB1 filaments, Tyvek-wrapped module", "LuAG:Ce filaments, Tyvek-wrapped module", "DSB1, no wrap (comparison)"};
    const int colour[3] = {kBlue+1, kOrange+7, kGray+2}, marker[3] = {20, 21, 24};
    TGraphAsymmErrors* g[3];
    for (int i = 0; i < 3; ++i) { g[i] = new TGraphAsymmErrors; g[i]->SetMarkerStyle(marker[i]);
        g[i]->SetMarkerColor(colour[i]); g[i]->SetLineColor(colour[i]); g[i]->SetMarkerSize(1.4); g[i]->SetLineWidth(2); }

    std::vector<std::vector<double>> arrows;           // x, upper limit, colour
    double sw = 0, swx = 0, swxx = 0; int np = 0;      // for the "same at every energy?" test
    for (auto& c : cases) {
        const TString name = TString::Format("crosstalk_%s.root", c.file);
        if (gSystem->AccessPathName(name)) continue;   // (returns true when the file is absent)
        TFile f(name); auto t = (TTree*)f.Get("ev");
        const Long64_t want = c.group == 3 ? 8 : c.group == 2 ? 400 : expectedEvents;   // test.mac has 8, the unwrapped runs 400
        if (!t || t->GetEntries() != want || t->GetMinimum("beamEnergy") != c.E || t->GetMaximum("beamEnergy") != c.E) {
            printf("\n%s REFUSED: expected %lld events at %g GeV, found %lld. Repeat this run.\n", name.Data(), want, c.E, t ? t->GetEntries() : 0LL);
            continue;
        }
        std::vector<int> *born = nullptr, *sensor = nullptr; int made, reached;
        t->SetBranchAddress("born", &born); t->SetBranchAddress("sensor", &sensor);
        t->SetBranchAddress("madeInCap", &made); t->SetBranchAddress("reachedOther", &reached);
        double all = 0, cross = 0, direct = 0, sumMade = 0, sumReached = 0, m[4][4] = {};
        std::vector<double> evAll, evCross;
        for (Long64_t i = 0; i < t->GetEntries(); ++i) {
            t->GetEntry(i); sumMade += made; sumReached += reached; double a = 0, x = 0;
            for (size_t p = 0; p < born->size(); ++p) {
                const int b = (*born)[p], s = (*sensor)[p] % 4;
                if (b < 0) { direct++; continue; }
                m[b][s]++; a++; if (b != s) x++;
            }
            all += a; cross += x; evAll.push_back(a); evCross.push_back(x);
        }
        if (all == 0) { printf("\n%s: no light arrived\n", c.file); continue; }
        const double X = cross/all;
        const double lo = TEfficiency::ClopperPearson(all, cross, 0.6827, false);
        const double hi = TEfficiency::ClopperPearson(all, cross, 0.6827, true);
        const double up95 = TEfficiency::ClopperPearson(all, cross, 0.90, true);   // one-sided 95%
        double v = 0;                                  // error from event-to-event scatter
        for (size_t i = 0; i < evAll.size(); ++i) v += std::pow(evCross[i] - X*evAll[i], 2);

        printf("\n%s  (SIMULATION, %g GeV electrons, %lld events)\n", c.file, c.E, t->GetEntries());
        printf("  made in a capillary                 %10.0f photons\n", sumMade);
        printf("  ... that entered another capillary  %10.0f  (%.2f%%)\n", sumReached, 100*sumReached/sumMade);
        printf("  arrived at a sensor                 %10.0f\n", all);
        printf("  ... at another capillary's sensor   %10.0f\n", cross);
        printf("  CROSS-TALK FRACTION  %.2e  (68%%: %.2e to %.2e;  95%% upper limit %.2e)\n", X, lo, hi, up95);
        printf("  error from event-to-event scatter   %.2e\n", std::sqrt(v)/all);
        printf("  light not made in any capillary (almost all direct LYSO)  %.0f\n", direct);
        printf("  rows: made in capillary 0-3; columns: arrived at capillary 0-3\n");
        for (auto& r : m) printf("   %9.0f %9.0f %9.0f %9.0f\n", r[0], r[1], r[2], r[3]);

        if (c.group > 2) continue;                     // the test run is not plotted
        const double xx = c.E*(1 + 0.05*c.group);      // shift so points do not overlap
        const int n = g[c.group]->GetN();
        g[c.group]->SetPoint(n, xx, cross > 0 ? X : hi);
        g[c.group]->SetPointError(n, 0, 0, cross > 0 ? X-lo : 0, cross > 0 ? hi-X : 0);
        if (cross == 0) arrows.push_back({xx, hi, (double)colour[c.group]});
        if (c.group == 0 && cross > 0) { const double w = std::pow(2/(hi-lo), 2); sw += w; swx += w*X; swxx += w*X*X; np++; }
    }
    if (np > 1) printf("\nDSB1 with Tyvek-wrapped module, same fraction at every energy?  average %.2e +- %.1e, chi2/ndf = %.1f/%d\n",
                       swx/sw, 1/std::sqrt(sw), swxx - swx*swx/sw, np-1);

    auto cv = new TCanvas("cv", "cross-talk", 1000, 700);
    cv->SetLogx(); cv->SetLogy(); cv->SetGridy(); cv->SetLeftMargin(0.13); cv->SetBottomMargin(0.12);
    auto fr = cv->DrawFrame(3, 1e-6, 200, 1e-1);
    fr->SetTitle("SIMULATION: optical cross-talk between RADiCAL capillaries;Electron beam energy (GeV);Cross-talk fraction of capillary light at the sensors");
    fr->GetXaxis()->SetTitleOffset(1.2); fr->GetYaxis()->SetTitleOffset(1.5); fr->GetXaxis()->SetMoreLogLabels(); fr->GetXaxis()->SetNoExponent();
    auto leg = new TLegend(0.40, 0.72, 0.89, 0.89);
    for (int i = 0; i < 3; ++i) if (g[i]->GetN()) { g[i]->Draw("P SAME"); leg->AddEntry(g[i], label[i], "pe"); }
    leg->Draw();
    for (auto& a : arrows) { auto ar = new TArrow(a[0], a[1], a[0], a[1]/3, 0.015, "|>");
        ar->SetLineColor((int)a[2]); ar->SetFillColor((int)a[2]); ar->SetLineWidth(2); ar->Draw(); }
    TLatex tx; tx.SetNDC(); tx.SetTextSize(0.028);
    tx.SetTextFont(42);
    tx.DrawLatex(0.16, 0.20, "Geant4 simulation, electrons spread over the 14 mm by 14 mm face, 8 sensors");
    tx.DrawLatex(0.16, 0.16, "Error bars: 68% interval.  Arrow: no photon crossed, 68% upper limit");
    cv->SaveAs("crosstalk.png");
}
