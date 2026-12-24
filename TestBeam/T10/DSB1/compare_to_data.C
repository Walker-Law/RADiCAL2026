// compare_to_data.C — the T10 DSB1 simulation against the August 2026 T10 data.
//
// The matching observable on each side:
//   data:       Sum of the four upstream low-gain pulse amplitudes (ADC-equivalent)
//               for Cherenkov-tagged electrons that hit the module. The peak and
//               width come from the analysis repository's EnergyScanDSB1.C, which
//               writes them to Output/scan_dsb1/EnergyScanDSB1_summary.txt.
//   simulation: npe, the photoelectrons summed over the four upstream sensors,
//               for electrons that hit the module (edepTotal > 0).
//
// The two are in different units (ADC counts versus photoelectrons) and the
// simulation has no electronics, so the plot compares SHAPES:
//   left panel:  response divided by its own 5 GeV value (linearity)
//   right panel: width / peak (energy resolution, percent)
// Both sides use the same kind of peak finder: a Gaussian fitted to the core of
// the spectrum, refitted three times within +/-1.7 sigma, as EnergyScanDSB1.C
// does (here as a likelihood fit, because a simulation run has few events).
//
// Run it from the build folder (where the six simulation files are written):
//   root -l '../compare_to_data.C("/Users/macro-2/Research/radical-t10-2026/Output/scan_dsb1/EnergyScanDSB1_summary.txt")'

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TF1.h"
#include "TGraphErrors.h"
#include "TCanvas.h"
#include "TLegend.h"
#include "TMultiGraph.h"
#include <cstdio>
#include <cmath>
#include <fstream>
#include <string>

// Gaussian core fit, the same recipe as EnergyScanDSB1.C.
static void coreFit(TH1D* h, double& mean, double& meanErr, double& sigma, double& sigmaErr)
{
    double m = h->GetMean(), s = h->GetRMS();
    TF1 g("g", "gaus", m - 2*s, m + 2*s);
    g.SetParameters(h->GetMaximum(), m, s);
    // "L" = likelihood fit: correct for the few events per bin a short
    // simulation run gives (a chi-squared fit is biased there).
    for (int it = 0; it < 3; ++it) {
        g.SetRange(m - 1.7*s, m + 1.7*s);
        h->Fit(&g, "QNRL");
        m = g.GetParameter(1); s = std::fabs(g.GetParameter(2));
    }
    mean = m; meanErr = g.GetParError(1);
    sigma = s; sigmaErr = g.GetParError(2);
}

void compare_to_data(const char* dataSummary)
{
    const int N = 6;
    const double E[N] = {1, 3, 5, 7, 9, 11};   // GeV
    const int ref = 2;                          // normalise to 5 GeV

    // ---- simulation: fit npe at each energy ----
    double sPk[N], sPkE[N], sSg[N], sSgE[N];
    printf("\nsimulation (photoelectrons, electrons that hit the module)\n");
    for (int i = 0; i < N; ++i) {
        TFile f(Form("testbeam_%gGeV.root", E[i]));
        TTree* t = (TTree*)f.Get("ev");
        TH1D h("h", "", 50, 0, 0);             // 0,0: ROOT picks the range
        t->Draw("npe>>h", "edepTotal>0", "goff");
        coreFit(&h, sPk[i], sPkE[i], sSg[i], sSgE[i]);
        printf("  %4.0f GeV: %lld events, peak %.0f +/- %.0f, sigma %.0f, sigma/E %.1f %%\n",
               E[i], (long long)h.GetEntries(), sPk[i], sPkE[i], sSg[i], 100*sSg[i]/sPk[i]);
    }

    // ---- data: read peak and sigma from the EnergyScanDSB1 summary ----
    double dPk[N] = {0}, dPkE[N] = {0}, dSg[N] = {0}, dRes[N] = {0}, dResE[N] = {0};
    std::ifstream in(dataSummary);
    std::string line;
    while (std::getline(in, line)) {
        double e, pk, pkE, sg, res, resE; int run;
        if (sscanf(line.c_str(), "%lf GeV (run %d): N(e,on-module) %*d | peak %lf +/- %lf, sigma %lf => sigma/E %lf +/- %lf",
                   &e, &run, &pk, &pkE, &sg, &res, &resE) == 7)
            for (int i = 0; i < N; ++i)
                if (std::fabs(e - E[i]) < 0.1) { dPk[i]=pk; dPkE[i]=pkE; dSg[i]=sg; dRes[i]=res; dResE[i]=resE; }
    }
    printf("\ndata (ADC-equivalent, tagged electrons on the module)\n");
    for (int i = 0; i < N; ++i)
        printf("  %4.0f GeV: peak %.0f +/- %.0f, sigma %.0f, sigma/E %.1f %%\n", E[i], dPk[i], dPkE[i], dSg[i], dRes[i]);

    // ---- graphs ----
    auto gSimLin = new TGraphErrors(N), gDatLin = new TGraphErrors();
    auto gSimRes = new TGraphErrors(N), gDatRes = new TGraphErrors();
    for (int i = 0; i < N; ++i) {
        gSimLin->SetPoint(i, E[i], sPk[i]/sPk[ref]);  gSimLin->SetPointError(i, 0, sPkE[i]/sPk[ref]);
        // A data point with sigma/E above 100 % is not an electron peak (at 1 GeV the fit lands on the
        // ridge of electrons that missed the module), so it is left off the plots.
        if (dPk[i] > 0 && dRes[i] < 100) {
            gDatLin->AddPoint(E[i], dPk[i]/dPk[ref]);  gDatLin->SetPointError(gDatLin->GetN()-1, 0, dPkE[i]/dPk[ref]);
            gDatRes->AddPoint(E[i], dRes[i]);          gDatRes->SetPointError(gDatRes->GetN()-1, 0, dResE[i]);
        } else printf("  (data at %.0f GeV left off the plots: sigma/E %.0f %% is not an electron peak)\n", E[i], dRes[i]);
        const double r = 100*sSg[i]/sPk[i];
        gSimRes->SetPoint(i, E[i], r);
        gSimRes->SetPointError(i, 0, r*std::sqrt(std::pow(sSgE[i]/sSg[i],2) + std::pow(sPkE[i]/sPk[i],2)));
    }
    for (auto g : {gSimLin, gSimRes}) { g->SetMarkerStyle(21); g->SetMarkerColor(kAzure+2); g->SetLineColor(kAzure+2); }
    for (auto g : {gDatLin, gDatRes}) { g->SetMarkerStyle(20); g->SetMarkerColor(kBlack);    g->SetLineColor(kBlack); }

    auto c = new TCanvas("c", "T10 DSB1: simulation versus data", 1400, 600);
    c->Divide(2, 1);

    c->cd(1);
    auto mLin = new TMultiGraph();
    mLin->Add(gDatLin, "P"); mLin->Add(gSimLin, "P");
    mLin->SetTitle("Response, normalised to 5 GeV;beam energy [GeV];peak / peak(5 GeV)");
    mLin->Draw("A");
    TF1* ideal = new TF1("ideal", "x/5", 0, 12); ideal->SetLineStyle(2); ideal->SetLineColor(kGray+1); ideal->Draw("same");
    auto leg = new TLegend(0.15, 0.72, 0.6, 0.88);
    leg->AddEntry(gDatLin, "data: sum of 4 low-gain amplitudes", "p");
    leg->AddEntry(gSimLin, "simulation: photoelectrons, 4 sensors", "p");
    leg->AddEntry(ideal, "perfectly linear", "l");
    leg->Draw();

    c->cd(2);
    auto mRes = new TMultiGraph();
    mRes->Add(gDatRes, "P"); mRes->Add(gSimRes, "P");
    mRes->SetTitle("Energy resolution;beam energy [GeV];#sigma / peak [%]");
    mRes->Draw("A");
    mRes->SetMinimum(0);

    c->SaveAs("compare_to_data.png");
}
