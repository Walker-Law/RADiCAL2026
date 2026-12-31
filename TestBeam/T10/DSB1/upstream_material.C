// upstream_material.C — does material in the T10 beam in front of the module make the dim showers?
//
//   cd ~/Research/RADiCAL2026/TestBeam/T10/DSB1
//   root -l -b -q upstream_material.C+          (under a minute)
//
// beamline_quick/up_<GeV>_<metres>.root: 20 000 electrons sent through the material alone (testbeam.cc, beamline=1 stop=1),
// with everything that arrives at the module written down. Each arriving electron or photon is then replaced by a simulated
// shower at the same place and nearest energy (cluster_scan_wide), scaled to its own energy. Light is saturated per sensor.
// cluster_scan_beamline/beamline_<GeV>GeV.root: the same in one go, with the module (used when the files are here).
// The trigger counter stood at the module, so events are placed by where the ELECTRON ARRIVES: an even spread of start
// points is assumed, weighted to a Gaussian at the module whose width gives the share of missed electrons in the data.
// Dim: 10 to 50 % of the median of central showers without material, as a share of all above 10 % (as in ../dim_showers.C).
// Data: dim_showers.C, DSB1, runs 35, 37, 33, 32, 31.
#include "TFile.h"
#include "TTree.h"
#include "TCanvas.h"
#include "TGraphErrors.h"
#include "TGraphAsymmErrors.h"
#include "TLegend.h"
#include "TStyle.h"
#include "TSystem.h"
#include "TMath.h"
#include "TRandom3.h"
#include <vector>
#include <array>
#include <cmath>
const int M = 5, E[M] = {3, 5, 7, 9, 11};
const double miss[M] = {15.2, 11.2, 20.7, 23.1, 7.4}, dim[M] = {21.8, 19.3, 15.7, 14.9, 12.0}, dimError[M] = {0.7, 1.1, 1.0, 1.0, 1.8};
const double epsilon = 0.117;
struct Shower { double x, y, q[4]; }; std::vector<Shower> shower[M]; struct Part { double e, x, y; };
double light(const double* q) { double s = 0; for (int j = 0; j < 4; ++j) s += 5676/epsilon*(1 - std::exp(-epsilon*q[j]/5676)); return s; }
void read(const char* file, std::vector<Shower>& v, double weight, bool arrival)
{
    TFile f(file); auto t = (TTree*)f.Get("ev"); double x, y; std::vector<double> *b = nullptr, *e = nullptr, *fx = nullptr, *fy = nullptr, *id = nullptr; t->SetBranchAddress("x", &x); t->SetBranchAddress("y", &y); t->SetBranchAddress("photonFibre", &b);
    if (arrival) { t->SetBranchAddress("frontE", &e); t->SetBranchAddress("frontX", &fx); t->SetBranchAddress("frontY", &fy); t->SetBranchAddress("frontPdg", &id); }
    for (Long64_t n = 0; n < t->GetEntries(); ++n) { t->GetEntry(n); Shower s{x, y, {0, 0, 0, 0}}; for (double k : *b) s.q[int(k)] += weight;
        if (arrival) { double best = 0; for (size_t k = 0; k < e->size(); ++k) if ((*id)[k] == 11 && (*e)[k] > best) { best = (*e)[k]; s.x = (*fx)[k]; s.y = (*fy)[k]; } if (best == 0) continue; } v.push_back(s); }
}
std::array<double, 4> quick(int i, int metres, double p)                      // missed share, dim share, its error, beam width
{
    std::vector<std::vector<Part>> ev; TRandom3 g(3);
    if (metres == 0) ev.assign(20000, {{double(E[i]), 0, 0}});
    else { TFile f(Form("beamline_quick/up_%d_%d.root", E[i], metres)); auto t = (TTree*)f.Get("ev"); std::vector<double> *e = nullptr, *x = nullptr, *y = nullptr, *id = nullptr; t->SetBranchAddress("frontE", &e); t->SetBranchAddress("frontX", &x); t->SetBranchAddress("frontY", &y); t->SetBranchAddress("frontPdg", &id);
        for (Long64_t n = 0; n < t->GetEntries(); ++n) { t->GetEntry(n); double best = 0, bx = 0, by = 0; std::vector<Part> a; for (size_t k = 0; k < e->size(); ++k) { a.push_back({(*e)[k], (*x)[k], (*y)[k]}); if ((*id)[k] == 11 && (*e)[k] > best) { best = (*e)[k]; bx = (*x)[k]; by = (*y)[k]; } } if (best == 0) continue; for (auto& c : a) { c.x -= bx; c.y -= by; } ev.push_back(a); } }
    double near = 1e9; std::array<double, 4> r{};
    for (double w = 2; w < 7; w += 0.25) { double all = 0, on = 0, d = 0;
        for (auto& a : ev) { double bx = g.Gaus(0, w), by = g.Gaus(0, w), q[4] = {0, 0, 0, 0};
            for (auto& c : a) { double x = c.x + bx, y = c.y + by; if (std::fabs(x) > 8 || std::fabs(y) > 8) continue; int m = 0; for (int k = 0; k < M; ++k) if (std::fabs(std::log(E[k]/c.e)) < std::fabs(std::log(E[m]/c.e))) m = k;
                for (int z = 0; z < 4000; ++z) { auto& s = shower[m][g.Integer(shower[m].size())]; if (std::hypot(s.x - x, s.y - y) > 0.8 + z/2000.) continue; for (int k = 0; k < 4; ++k) q[k] += s.q[k]*c.e/E[m]; break; } }
            double z = light(q)/p; ++all; on += z > 0.1; d += z > 0.1 && z < 0.5; }
        double lost = 100*(1 - on/all); if (std::fabs(lost - miss[i]) < near) { near = std::fabs(lost - miss[i]); double u = d/on; r = {lost, 100*u, 100*std::sqrt(u*(1 - u)/on), w}; } }
    return r;
}
void upstream_material()
{
    gStyle->SetOptTitle(1); TGraphErrors gd, g0, gc; TGraphAsymmErrors band;
    for (int i = 0; i < M; ++i) read(Form("cluster_scan_wide/wide_electron_%dGeV.root", E[i]), shower[i], 72, false);
    for (int i = 0; i < M; ++i) { std::vector<double> v; for (auto& s : shower[i]) if (std::hypot(s.x, s.y) < 4) v.push_back(light(s.q)); const double p = TMath::Median(v.size(), v.data());
        auto a = quick(i, 0, p), b = quick(i, 2, p), c = quick(i, 5, p), d = quick(i, 8, p); double lo = std::min({b[1], c[1], d[1]}), hi = std::max({b[1], c[1], d[1]});
        printf("%2d GeV: data %.1f | no material %.1f | material, 2, 5, 8 m away: %.1f, %.1f, %.1f (missed %.1f, data %.1f; beam %.2f mm)\n", E[i], dim[i], a[1], b[1], c[1], d[1], c[0], miss[i], c[3]);
        gd.AddPoint(E[i], dim[i]); gd.SetPointError(i, 0, dimError[i]); g0.AddPoint(E[i], a[1]); g0.SetPointError(i, 0, a[2]); band.AddPoint(E[i], c[1]); band.SetPointError(i, 0, 0, c[1] - lo, hi - c[1]);
        const char* file = Form("cluster_scan_beamline/beamline_%dGeV.root", E[i]); if (gSystem->AccessPathName(file)) continue;
        std::vector<Shower> s; read(file, s, 72, true); double near = 1e9, D = 0, De = 0, W = 0, L = 0;
        std::vector<double> count(24, 0); auto ring = [](const Shower& e) { return int(std::hypot(e.x, e.y)); }; for (auto& e : s) if (ring(e) < 24) ++count[ring(e)];       // electrons arriving in each 1 mm ring
        for (double w = 2; w < 7; w += 0.25) { double all = 0, on = 0, d2 = 0, w2 = 0;
            for (auto& e : s) { const int k = ring(e); if (k > 23) continue; const double r = (std::exp(-k*k/2./w/w) - std::exp(-(k + 1)*(k + 1)/2./w/w))/count[k], z = light(e.q)/p; all += r; if (z > 0.1) { on += r; w2 += r*r; if (z < 0.5) d2 += r; } }
            double lost = 100*(1 - on/all); if (std::fabs(lost - miss[i]) < near) { near = std::fabs(lost - miss[i]); D = d2/on; De = std::sqrt(D*(1 - D)*w2)/on; W = w; L = lost; } }
        printf("        cluster run: %.1f +- %.1f (missed %.1f, beam %.2f mm)\n", 100*D, 100*De, L, W); gc.AddPoint(E[i] + 0.12, 100*D); gc.SetPointError(gc.GetN() - 1, 0, 100*De); }
    TCanvas c("c", "", 1100, 850); c.SetGrid(); c.SetLeftMargin(0.12); c.DrawFrame(2, 0, 12, 40, "T10, DSB1 electrons: dim showers, data and simulation;beam energy (GeV);showers with 10 to 50 % of the normal signal (%)");
    band.SetFillColorAlpha(kRed + 1, 0.3); band.SetLineColor(kRed + 1); band.SetLineWidth(3); band.Draw("3"); band.Draw("LX"); g0.SetMarkerStyle(24); g0.SetMarkerColor(kGray + 2); g0.SetLineColor(kGray + 2); gd.SetMarkerStyle(20); for (auto g : {&g0, &gd}) { g->SetMarkerSize(1.7); g->SetLineWidth(3); } g0.Draw("PL"); gd.Draw("P");
    auto l = new TLegend(0.24, 0.68, 0.89, 0.89); l->SetBorderSize(0); l->SetFillColor(kWhite); l->SetTextSize(0.027); l->SetMargin(0.10); l->AddEntry(&gd, "data, runs 35, 37, 33, 32, 31", "pe"); l->AddEntry(&band, "simulation, material in the beam, 5 m away (band: 2 to 8 m)", "lf"); l->AddEntry(&g0, "simulation, nothing in the beam", "pl");
    if (gc.GetN()) { gc.SetMarkerStyle(21); gc.SetMarkerColor(kBlue + 1); gc.SetLineColor(kBlue + 1); gc.SetMarkerSize(1.7); gc.SetLineWidth(3); gc.Draw("P"); l->AddEntry(&gc, "full simulation from the cluster, 5 m", "pe"); } l->Draw(); c.SaveAs("T10_DSB1_upstream_material.png");
}
