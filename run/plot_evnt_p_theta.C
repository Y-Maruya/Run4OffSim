#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

#include "TChain.h"
#include "TFile.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TH3D.h"
#include "TTreeFormula.h"

namespace {

constexpr Long64_t kFlukaCollisions = 137130000;
constexpr double kFlukaCrossSectionMb = 80.0;
constexpr double kFemtoBarnsPerMilliBarn = 1.0e12;
constexpr double kBaseCrossSectionFb =
    kFlukaCrossSectionMb * kFemtoBarnsPerMilliBarn /
    static_cast<double>(kFlukaCollisions);

double eval(TTreeFormula& formula, int instance = 0)
{
  return formula.GetNdata() > instance ? formula.EvalInstance(instance) : 0.0;
}

}  // namespace

// Make one- and multi-dimensional p, theta, and phi distributions directly
// from ATLAS EVNT CollectionTree files. theta is measured from +z and phi from
// +x towards +y. Histogram contents are weighted cross sections in fb.
void plot_evnt_p_theta(
    const char* input =
        "/eos/experiment/faser/gen/MC22/Fluka/"
        "fluka_ALL_lhc_ir1_coll_2023_exp_largescoplane001_z448p6_d25p1_"
        "zsim3p99_xflip_bugfix_resample50.part1*.root",
    const char* output = "evnt_p_theta.root",
    bool onlyFinalMuons = true,
    bool ahcalregion = true,
    Long64_t maxEntries = -1)
{
  TChain tree("CollectionTree");
  const int nInputFiles = tree.Add(input);
  std::cout << "Input files: " << nInputFiles << '\n';
  if (nInputFiles == 0) {
    std::cerr << "No input files matched: " << input << '\n';
    return;
  }

  tree.SetCacheSize(128LL * 1024LL * 1024LL);

  TTreeFormula fWeight("fWeight", "m_genEvents.m_weights", &tree);
  TTreeFormula fVx("fVx", "m_genVertices.m_x", &tree);
  TTreeFormula fVy("fVy", "m_genVertices.m_y", &tree);
  TTreeFormula fPx("fPx", "m_genParticles.m_px", &tree);
  TTreeFormula fPy("fPy", "m_genParticles.m_py", &tree);
  TTreeFormula fPz("fPz", "m_genParticles.m_pz", &tree);
  TTreeFormula fPdg("fPdg", "m_genParticles.m_pdgId", &tree);
  TTreeFormula fStatus("fStatus", "m_genParticles.m_status", &tree);
  const std::array<TTreeFormula*, 8> formulas = {
      &fWeight, &fVx, &fVy, &fPx, &fPy, &fPz, &fPdg, &fStatus};

  constexpr int nPBins = 100;
  constexpr double pMinGeV = 1.0;
  constexpr double pMaxGeV = 1.0e4;
  constexpr int nThetaBins = 200;
  constexpr double thetaMaxMrad = 200.0;
  constexpr int nPhiBins = 72;
  constexpr double pi = 3.14159265358979323846;

  std::vector<double> pBins(nPBins + 1);
  std::vector<double> thetaBins(nThetaBins + 1);
  std::vector<double> phiBins(nPhiBins + 1);
  const double logPMin = std::log(pMinGeV);
  const double logPMax = std::log(pMaxGeV);
  for (int i = 0; i <= nPBins; ++i) {
    pBins[i] = std::exp(logPMin +
                        (logPMax - logPMin) * i / nPBins);
  }
  for (int i = 0; i <= nThetaBins; ++i) {
    thetaBins[i] = thetaMaxMrad * i / nThetaBins;
  }
  for (int i = 0; i <= nPhiBins; ++i) {
    phiBins[i] = -pi + 2.0 * pi * i / nPhiBins;
  }

  TH1D pHist("p", ";p [GeV];weighted particles [fb / bin]",
             nPBins, pBins.data());
  TH1D thetaHist("theta",
                 ";#theta from +z [mrad];weighted particles [fb / bin]",
                 nThetaBins, 0.0, thetaMaxMrad);
  TH1D phiHist("phi", ";#phi [rad];weighted particles [fb / bin]",
               nPhiBins, -pi, pi);
  TH2D pTheta("p_theta",
              ";p [GeV];#theta from +z [mrad]",
              nPBins, pBins.data(), nThetaBins, 0.0, thetaMaxMrad);
  TH3D pThetaPhi("p_theta_phi",
                 ";p [GeV];#theta from +z [mrad];#phi [rad]",
                 nPBins, pBins.data(), nThetaBins, thetaBins.data(),
                 nPhiBins, phiBins.data());

  pHist.Sumw2();
  thetaHist.Sumw2();
  phiHist.Sumw2();
  pTheta.Sumw2();
  pThetaPhi.Sumw2();

  const Long64_t availableEntries = tree.GetEntries();
  const Long64_t nEntries =
      maxEntries < 0 ? availableEntries
                     : std::min(maxEntries, availableEntries);
  Long64_t selectedParticles = 0;
  Long64_t selectedEvents = 0;
  int currentTreeNumber = -1;

  for (Long64_t entry = 0; entry < nEntries; ++entry) {
    if (entry % 10000 == 0) {
      std::cout << "Processing entry " << entry << " / " << nEntries
                << " (selected particles: " << selectedParticles << ")\n";
    }

    if (tree.LoadTree(entry) < 0) {
      std::cerr << "Failed to load input entry " << entry << '\n';
      continue;
    }
    if (tree.GetTreeNumber() != currentTreeNumber) {
      currentTreeNumber = tree.GetTreeNumber();
      for (TTreeFormula* formula : formulas) {
        formula->UpdateFormulaLeaves();
      }
    }
    if (tree.GetEntry(entry) <= 0) {
      std::cerr << "Failed to read input entry " << entry << '\n';
      continue;
    }

    // EVNT positions are in mm. Use the same AHCAL region as the no-sampling
    // converter after conversion to metres.
    const double vx = eval(fVx) * 1.0e-3;
    const double vy = eval(fVy) * 1.0e-3;
    const bool eventInAhcal =
        std::abs(vx - 0.7) < 1.5 && std::abs(vy - 0.3) < 1.5;
    if (ahcalregion && !eventInAhcal) {
      continue;
    }

    const double eventWeight = eval(fWeight) * kBaseCrossSectionFb;
    if (!(eventWeight > 0.0) || !std::isfinite(eventWeight)) {
      continue;
    }

    bool eventSelected = false;
    const int nParticles = fPx.GetNdata();
    for (int ip = 0; ip < nParticles; ++ip) {
      const int pdg = static_cast<int>(eval(fPdg, ip));
      const int status = static_cast<int>(eval(fStatus, ip));
      if (onlyFinalMuons && (status != 1 || std::abs(pdg) != 13)) {
        continue;
      }

      // EVNT momenta are in MeV; all histogram momenta use GeV.
      const double px = eval(fPx, ip) * 1.0e-3;
      const double py = eval(fPy, ip) * 1.0e-3;
      const double pz = eval(fPz, ip) * 1.0e-3;
      const double pt = std::hypot(px, py);
      const double p = std::hypot(pt, pz);
      if (!(p > 0.0) || !std::isfinite(p)) {
        continue;
      }

      const double thetaMrad = std::atan2(pt, pz) * 1.0e3;
      const double phi = std::atan2(py, px);
      pHist.Fill(p, eventWeight);
      thetaHist.Fill(thetaMrad, eventWeight);
      phiHist.Fill(phi, eventWeight);
      pTheta.Fill(p, thetaMrad, eventWeight);
      pThetaPhi.Fill(p, thetaMrad, phi, eventWeight);
      ++selectedParticles;
      eventSelected = true;
    }

    if (eventSelected) {
      ++selectedEvents;
    }
  }

  TFile out(output, "RECREATE");
  if (out.IsZombie()) {
    std::cerr << "Failed to create output file: " << output << '\n';
    return;
  }
  pHist.Write();
  thetaHist.Write();
  phiHist.Write();
  pTheta.Write();
  pThetaPhi.Write();
  out.Close();

  std::cout << "Selected events: " << selectedEvents << '\n';
  std::cout << "Selected particles: " << selectedParticles << '\n';
  std::cout << "Wrote p, theta, phi, p_theta, and p_theta_phi to "
            << output << '\n';
}
