#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <vector>

#include "TChain.h"
#include "TFile.h"
#include "TString.h"
#include "TTree.h"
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

TString outputName(const char* output, int index, int nFiles)
{
  if (nFiles <= 1) {
    return TString(output);
  }

  TString name(output);
  if (name.EndsWith(".root")) {
    name.Remove(name.Length() - 5);
  }
  return TString::Format("%s_%05d.root", name.Data(), index);
}

}  // namespace

void convert_evnt_to_gfaser_nosampling(
    const char* input =
        "/eos/experiment/faser/gen/MC22/Fluka/"
        "fluka_ALL_lhc_ir1_coll_2023_exp_largescoplane001_z448p6_d25p1_"
        "zsim3p99_xflip_bugfix_resample50.part1*.root",
    const char* output =
        "/eos/project/f/faser-upgrade/AHCAL/Sim/Fluka/"
        "muon_smeared_extralarge_50/muon.gfaser.root",
    bool onlyFinalMuons = true,
    bool ahcalregion = true,
    int nFiles = 4000)
{
  if (nFiles < 1) {
    nFiles = 1;
  }

  TChain tin("CollectionTree");
  const int nInputFiles = tin.Add(input);
  std::cout << "Input files: " << nInputFiles << '\n';
  if (nInputFiles == 0) {
    std::cerr << "No input files matched: " << input << '\n';
    return;
  }

  tin.SetCacheSize(128LL * 1024LL * 1024LL);

  TTreeFormula fWeight("fWeight", "m_genEvents.m_weights", &tin);
  TTreeFormula fVx("fVx", "m_genVertices.m_x", &tin);
  TTreeFormula fVy("fVy", "m_genVertices.m_y", &tin);
  TTreeFormula fVz("fVz", "m_genVertices.m_z", &tin);
  TTreeFormula fPx("fPx", "m_genParticles.m_px", &tin);
  TTreeFormula fPy("fPy", "m_genParticles.m_py", &tin);
  TTreeFormula fPz("fPz", "m_genParticles.m_pz", &tin);
  TTreeFormula fMass("fMass", "m_genParticles.m_generated_mass", &tin);
  TTreeFormula fPdg("fPdg", "m_genParticles.m_pdgId", &tin);
  TTreeFormula fStatus("fStatus", "m_genParticles.m_status", &tin);

  // TTreeFormula caches pointers to the leaves of the current TTree.  A
  // TChain replaces that TTree whenever it crosses an input-file boundary,
  // so every formula must refresh its cached leaf pointers at each switch.
  // Relying on TChain::SetNotify is unsafe here because several independent
  // TTreeFormula objects compete for the single notify slot.
  const std::array<TTreeFormula*, 10> formulas = {
      &fWeight, &fVx,   &fVy,  &fVz,     &fPx,
      &fPy,     &fPz,   &fMass, &fPdg,   &fStatus};
  int currentTreeNumber = -1;

  const Long64_t nIn = tin.GetEntries();
  if (nIn <= 0) {
    std::cerr << "CollectionTree contains no entries.\n";
    return;
  }

  // Do not create more output files than there are input entries.
  nFiles = std::min<Long64_t>(nFiles, nIn);
  const Long64_t entriesPerFile = (nIn + nFiles - 1) / nFiles;

  double vx = 0.0;
  double vy = 0.0;
  double vz = 0.0;
  std::vector<double> px;
  std::vector<double> py;
  std::vector<double> pz;
  std::vector<double> E;
  std::vector<int> pdgc;
  std::vector<int> firstMother;
  std::vector<int> status;
  double weight = 0.0;

  std::unique_ptr<TFile> out;
  TTree* tout = nullptr;
  int fileIndex = -1;
  int openedFiles = 0;

  Long64_t filled = 0;
  Long64_t skippedEmpty = 0;
  Long64_t positiveWeightEntries = 0;
  double sumWeight = 0.0;

  auto closeOutput = [&]() {
    if (!out) {
      return;
    }
    out->cd();
    if (tout) {
      tout->Write();
    }
    out->Close();
    tout = nullptr;
    out.reset();
  };

  auto openOutput = [&](int index) -> bool {
    closeOutput();

    const TString name = outputName(output, index, nFiles);
    out = std::make_unique<TFile>(name, "RECREATE");
    if (!out || out->IsZombie()) {
      std::cerr << "Failed to open output file: " << name << '\n';
      out.reset();
      return false;
    }

    out->cd();
    tout = new TTree("gFaser", "gFaser");
    tout->SetDirectory(out.get());
    tout->Branch("vx", &vx);
    tout->Branch("vy", &vy);
    tout->Branch("vz", &vz);
    tout->Branch("px", &px);
    tout->Branch("py", &py);
    tout->Branch("pz", &pz);
    tout->Branch("E", &E);
    tout->Branch("pdgc", &pdgc);
    tout->Branch("firstMother", &firstMother);
    tout->Branch("status", &status);
    tout->Branch("weight", &weight);

    fileIndex = index;
    ++openedFiles;
    std::cout << "Opened " << name << '\n';
    return true;
  };

  for (Long64_t entry = 0; entry < nIn; ++entry) {
    if (entry % 10000 == 0) {
      std::cout << "Processing entry " << entry << " / " << nIn
                << " (written entries so far: " << filled << ")\n";
    }

    const int desiredFileIndex = std::min<Long64_t>(
        entry / entriesPerFile, static_cast<Long64_t>(nFiles - 1));
    if (desiredFileIndex != fileIndex &&
        !openOutput(desiredFileIndex)) {
      return;
    }

    // LoadTree() performs a possible TChain file switch.  Refresh all formula
    // leaves before evaluating any expression from the new underlying tree.
    const Long64_t localEntry = tin.LoadTree(entry);
    if (localEntry < 0) {
      std::cerr << "Failed to load input entry " << entry << '\n';
      ++skippedEmpty;
      continue;
    }

    if (tin.GetTreeNumber() != currentTreeNumber) {
      currentTreeNumber = tin.GetTreeNumber();
      for (TTreeFormula* formula : formulas) {
        formula->UpdateFormulaLeaves();
      }
      std::cout << "Switched to input tree " << currentTreeNumber;
      if (tin.GetFile()) {
        std::cout << ": " << tin.GetFile()->GetName();
      }
      std::cout << '\n';
    }

    if (tin.GetEntry(entry) <= 0) {
      std::cerr << "Failed to read input entry " << entry << '\n';
      ++skippedEmpty;
      continue;
    }

    px.clear();
    py.clear();
    pz.clear();
    E.clear();
    pdgc.clear();
    firstMother.clear();
    status.clear();

    // ATLAS EVNT stores positions in mm and momenta in MeV.
    // gFaser uses positions in m and momenta/energies in GeV.
    vx = eval(fVx) * 1.0e-3;
    vy = eval(fVy) * 1.0e-3;
    vz = eval(fVz) * 1.0e-3;
    weight = eval(fWeight) * kBaseCrossSectionFb;

    const bool eventInAhcal =
        std::abs(vx - 0.7) < 1.5 && std::abs(vy - 0.3) < 1.5;
    if (ahcalregion && !eventInAhcal) {
      ++skippedEmpty;
      continue;
    }

    const int nParticles = fPx.GetNdata();
    for (int ip = 0; ip < nParticles; ++ip) {
      const int pdg = static_cast<int>(eval(fPdg, ip));
      const int st = static_cast<int>(eval(fStatus, ip));

      if (onlyFinalMuons && (st != 1 || std::abs(pdg) != 13)) {
        continue;
      }

      const double pxi = eval(fPx, ip) * 1.0e-3;
      const double pyi = eval(fPy, ip) * 1.0e-3;
      const double pzi = eval(fPz, ip) * 1.0e-3;
      const double mi = eval(fMass, ip) * 1.0e-3;
      const double ei =
          std::sqrt(pxi * pxi + pyi * pyi + pzi * pzi + mi * mi);

      px.push_back(pxi);
      py.push_back(pyi);
      pz.push_back(pzi);
      E.push_back(ei);
      pdgc.push_back(pdg);
      firstMother.push_back(0);
      status.push_back(st);
    }

    if (px.empty()) {
      ++skippedEmpty;
      continue;
    }

    tout->Fill();
    ++filled;
    sumWeight += weight;
    if (weight > 0.0) {
      ++positiveWeightEntries;
    }
  }

  closeOutput();

  std::cout << "Input entries: " << nIn << '\n';
  std::cout << "Written entries with positive weight: "
            << positiveWeightEntries << '\n';
  std::cout << "Sum of written event weights [fb]: " << sumWeight << '\n';
  std::cout << "Skipped entries with no selected particles: "
            << skippedEmpty << '\n';
  std::cout << "Wrote " << filled << " entries to " << openedFiles
            << " file(s) with prefix " << output << '\n';
}

int main()
{
  convert_evnt_to_gfaser_nosampling();
  return 0;
}