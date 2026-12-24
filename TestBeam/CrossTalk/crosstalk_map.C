// crosstalk_map.C — a picture of where the light made in ONE capillary goes.
// Run it in the folder with the output files:
//   root -l '../crosstalk_map.C("crosstalk_DSB1_25GeV_wrapped.root")'
//
// The view is along the beam onto the 14 x 14 mm module face. Colour is how much
// capillary-made light passes through each spot (path length per 0.1 x 0.1 mm bin,
// brightest bin = 1, logarithmic). All four capillaries are overlaid by mirroring,
// so the light source is always the top-right one. The labels give the share of
// that light that arrives at each capillary's two sensors.
#include "TFile.h"
#include "TTree.h"
#include "TH2D.h"
#include "TCanvas.h"
#include "TStyle.h"
#include "TEllipse.h"
#include "TLatex.h"
#include "TPad.h"
#include "TEfficiency.h"
#include "TString.h"
#include <vector>
#include <cstdio>

void crosstalk_map(const char* file = "crosstalk_DSB1_25GeV_wrapped.root", int expectedEvents = 4000)
{
    TFile* f = TFile::Open(file);
    if (!f || f->IsZombie()) { printf("cannot open %s\n", file); return; }
    auto map = (TH2*)f->Get("lightMap"); auto t = (TTree*)f->Get("ev");
    if (!map || !t || map->GetMaximum() <= 0) { printf("no light map in %s\n", file); return; }

    if (t->GetEntries() != expectedEvents) {
        printf("%s REFUSED: expected %d events, found %lld. Repeat the run, or pass the right number as a second argument.\n",
               file, expectedEvents, t->GetEntries()); return; }
    std::vector<int> *born = nullptr, *sensor = nullptr; double E; int luag, side;
    t->SetBranchAddress("born", &born); t->SetBranchAddress("sensor", &sensor);
    t->SetBranchAddress("beamEnergy", &E); t->SetBranchAddress("luag", &luag); t->SetBranchAddress("tyvekWrap", &side);
    // Mirrored capillary number: 0 = its own, 1 and 2 = the two neighbours, 3 = the diagonal one.
    double n[4] = {}, all = 0;
    for (Long64_t i = 0; i < t->GetEntries(); ++i) {
        t->GetEntry(i);
        for (size_t p = 0; p < born->size(); ++p)
            if ((*born)[p] >= 0) { n[(*born)[p] ^ ((*sensor)[p] % 4)]++; all++; }
    }

    gStyle->SetOptStat(0); gStyle->SetPalette(kDarkBodyRadiator); gStyle->SetNumberContours(100);
    auto c = new TCanvas("map", "light map", 1000, 1000);
    c->SetLogz(); c->SetLeftMargin(0.10); c->SetRightMargin(0.17); c->SetTopMargin(0.17); c->SetBottomMargin(0.10);
    map->Scale(1/map->GetMaximum());
    map->SetTitle(";x (mm);y (mm);Light passing through, relative to the brightest spot");
    for (TAxis* a : {map->GetXaxis(), map->GetYaxis(), map->GetZaxis()}) {
        a->SetTitleSize(0.032); a->SetLabelSize(0.030); a->SetTitleFont(42); a->SetLabelFont(42); a->SetTitleOffset(1.3); a->CenterTitle(); }
    map->GetZaxis()->SetTitleOffset(1.7); map->SetMinimum(1e-5); map->SetMaximum(1);
    gPad->SetFrameFillColor(kBlack);
    map->Draw("COLZ");

    const double px[4] = {3.5, 3.5, -3.5, -3.5}, py[4] = {3.5, -3.5, 3.5, -3.5};
    TLatex tx; tx.SetTextAlign(22); tx.SetTextColor(kWhite); tx.SetTextFont(62);
    for (int k = 0; k < 4; ++k) {
        auto e = new TEllipse(px[k], py[k], 0.575); e->SetFillStyle(0); e->SetLineColor(kCyan); e->SetLineWidth(3); e->Draw();
        const double up = 100*TEfficiency::ClopperPearson(all, n[k], 0.90, true);   // one-sided 95%
        TString s = n[k] > 0 ? TString::Format(k == 0 ? "%.2f%%" : "%.2g%%", 100*n[k]/all) : TString::Format("< %.2g%%", up);
        tx.SetTextSize(0.034); tx.DrawLatex(px[k], py[k] - 1.15, s);
        tx.SetTextSize(0.020); tx.DrawLatex(px[k], py[k] + 1.05, k == 0 ? "light made here" : "another capillary");
        printf("capillary %d: %.0f of %.0f photons\n", k, n[k], all);
    }
    auto hole = new TEllipse(0, 0, 0.45); hole->SetFillStyle(0); hole->SetLineColor(kGray+1); hole->SetLineStyle(2); hole->Draw();

    TLatex h; h.SetNDC(); h.SetTextFont(62); h.SetTextSize(0.030);
    h.DrawLatex(0.10, 0.955, "SIMULATION: where the light made in one RADiCAL capillary goes");
    h.SetTextFont(42); h.SetTextSize(0.023);
    h.DrawLatex(0.10, 0.918, TString::Format("%s filaments%s, %g GeV electrons, %lld events, beam's-eye view",
        luag ? "LuAG:Ce" : "DSB1", side ? ", Tyvek-wrapped module" : ", no Tyvek wrap (comparison)", E, t->GetEntries()));
    h.DrawLatex(0.10, 0.885, "Percentages: share of the arriving capillary light found at each capillary's sensors");
    h.DrawLatex(0.10, 0.852, "\"<\" means no photon arrived there (95% upper limit). Dashed circle: empty centre hole");
    c->SaveAs(TString(file).ReplaceAll(".root", "_map.png"));
}
