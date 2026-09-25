#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "TFile.h"
#include "TRandom3.h"
#include "TString.h"
#include "TTree.h"
#include "TChain.h"
#include "TTreeFormula.h"
#include "TCanvas.h"
#include "TH1D.h"
namespace {

double eval(TTreeFormula &formula, int instance = 0)
{
  return formula.GetNdata() > instance ? formula.EvalInstance(instance) : 0.0;
}

TString outputName(const char *output, int index, int nFiles)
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

} // namespace

void convert_evnt_to_gfaser(
    const char *input =
        "/eos/experiment/faser/gen/MC22/Fluka/fluka_ALL_lhc_ir1_coll_2023_exp_largescoplane001_z448p6_d25p1_zsim3p99_xflip_bugfix_resample50.part1*.root",
    // const char *output = " /eos/project/f/faser-upgrade/AHCAL/Sim/Fluka/muon/muon_test.gfaser.root",
    const char *output = "/eos/project/f/faser-upgrade/AHCAL/Sim/Fluka/muon_smeared_extralarge_50/muon.gfaser.root",
    // const char *output = "/tmp/muon_test.gfaser.root",
    Long64_t nOut = 70000*324*4,
    UInt_t seed = 12345,
    bool onlyFinalMuons = true,
    bool ahcalregion = true,
    int nFiles = 400,
    bool smearing = true,
    double pSmearPercent = 0.05,
    double xSmearSigma_m = 0.04
  )
{
  // TFile in(input, "READ");
  // if (in.IsZombie()) {
  //   std::cerr << "Failed to open input file: " << input << std::endl;
  //   return;
  // }

  // auto *tin = static_cast<TTree *>(in.Get("CollectionTree"));
  // if (!tin) {
  //   std::cerr << "CollectionTree was not found in: " << input << std::endl;
  //   return;
  // }
  TChain *tin = new TChain("CollectionTree");
  tin->Add(input);
  std::cout << "Input files: " << tin->GetNtrees() << std::endl;

  tin->SetCacheSize(128 * 1024 * 1024);

  TTreeFormula fWeight("fWeight", "m_genEvents.m_weights", tin);
  TTreeFormula fVx("fVx", "m_genVertices.m_x", tin);
  TTreeFormula fVy("fVy", "m_genVertices.m_y", tin);
  TTreeFormula fVz("fVz", "m_genVertices.m_z", tin);
  TTreeFormula fPx("fPx", "m_genParticles.m_px", tin);
  TTreeFormula fPy("fPy", "m_genParticles.m_py", tin);
  TTreeFormula fPz("fPz", "m_genParticles.m_pz", tin);
  TTreeFormula fMass("fMass", "m_genParticles.m_generated_mass", tin);
  TTreeFormula fPdg("fPdg", "m_genParticles.m_pdgId", tin);
  TTreeFormula fStatus("fStatus", "m_genParticles.m_status", tin);

  const Long64_t nIn = tin->GetEntries();
  std::vector<double> cumulative;
  cumulative.reserve(nIn);

  double sumWeight = 0.0;
  Long64_t usable = 0;
  for (Long64_t i = 0; i < nIn; ++i) {
    tin->GetEntry(i);

    bool hasSelectedParticle = false;
    const double vxInM = eval(fVx) * 1.0e-3;
    const double vyInM = eval(fVy) * 1.0e-3;
    const bool inAhcal =
        !ahcalregion ||
        (std::abs(vxInM - 0.7) < 0.75 && std::abs(vyInM - 0.3) < 0.75);

    if (inAhcal) {
      const int nParticles = fPdg.GetNdata();
      for (int ip = 0; ip < nParticles; ++ip) {
        const int pdg = static_cast<int>(eval(fPdg, ip));
        const int st = static_cast<int>(eval(fStatus, ip));
        if (onlyFinalMuons && st != 1) {
          continue;
        }
        if (onlyFinalMuons && std::abs(pdg) != 13) {
          continue;
        }
        hasSelectedParticle = true;
        break;
      }
    }

    const double weight = eval(fWeight);
    if (hasSelectedParticle && weight > 0.0 && std::isfinite(weight)) {
      sumWeight += weight;
      ++usable;
    }
    cumulative.push_back(sumWeight);
  }

  if (sumWeight <= 0.0) {
    std::cerr << "No positive weights were found for selected particles."
              << std::endl;
    return;
  }

  TRandom3 rng(seed);
  std::vector<Long64_t> sampledCounts(nIn, 0);
  for (Long64_t i = 0; i < nOut; ++i) {
    const double target = rng.Uniform(sumWeight);
    Long64_t entry =
        std::lower_bound(cumulative.begin(), cumulative.end(), target) -
        cumulative.begin();
    if (entry >= nIn) {
      entry = nIn - 1;
    }
    ++sampledCounts[entry];
  }
  for (Long64_t i = 0; i < nIn; ++i) {
    if (sampledCounts[i] > 0 && cumulative[i] - cumulative[i] / sumWeight * sumWeight >= sumWeight) {
      std::cerr << "Warning: sampled entry " << i
                << " has a weight that is very close to the total sum of weights. This may indicate numerical instability." << std::endl;
    }
    if (sampledCounts[i] > 10) {
      std::cerr << "Warning: entry " << i
                << " was sampled " << sampledCounts[i]
                << " times. This may indicate that the distribution is very peaky or that there are numerical issues." << std::endl;
    }
  }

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

  TFile *out = nullptr;
  TTree *tout = nullptr;
  bool outputFailed = false;
  auto openOutput = [&](int index) {
    const TString name = outputName(output, index, nFiles);
    out = new TFile(name, "RECREATE");
    if (!out || out->IsZombie()) {
      std::cerr << "Failed to open output file: " << name << std::endl;
      if (out) {
        delete out;
      }
      out = nullptr;
      tout = nullptr;
      outputFailed = true;
      return;
    }
    out->cd();
    tout = new TTree("gFaser", "gFaser");
    tout->SetDirectory(out);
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
    std::cout << "Opened " << name << std::endl;
  };
  auto closeOutput = [&]() {
    if (!out) {
      return;
    }
    out->cd();
    if (tout) {
      tout->Write();
    }
    out->Close();
    delete out;
    tout = nullptr;
    out = nullptr;
  };

  if (nFiles < 1) {
    nFiles = 1;
  }
  const Long64_t entriesPerFile = (nOut + nFiles - 1) / nFiles;
  int fileIndex = 0;
  Long64_t filledInCurrentFile = 0;
  openOutput(fileIndex);
  if (outputFailed || !out || !tout) {
    return;
  }

  Long64_t filled = 0;
  Long64_t skippedEmpty = 0;
  Long64_t uniqueSampledEntries = 0;
  TH1D histSampledCounts("histSampledCounts", "Sampled Counts per Entry", 100, 0, 100);
  for (Long64_t entry = 0; entry < nIn; ++entry) {
    if (entry % 10000 == 0) {
      std::cout << "Processing entry " << entry << " / " << nIn
                << " (unique sampled entries so far: " << uniqueSampledEntries
                << ")" << std::endl;
    }
    const Long64_t count = sampledCounts[entry];
    if (count <= 0) {
      continue;
    }
    ++uniqueSampledEntries;
    // in.cd();
    tin->GetEntry(entry);

    px.clear();
    py.clear();
    pz.clear();
    E.clear();
    pdgc.clear();
    firstMother.clear();
    status.clear();

    // ATLAS EVNT stores positions in mm and momenta in MeV.
    // The gFaser examples use m and GeV.
    vx = eval(fVx) * 1.0e-3;
    vy = eval(fVy) * 1.0e-3;
    vz = eval(fVz) * 1.0e-3;
    const int nParticles = fPx.GetNdata();
    for (int ip = 0; ip < nParticles; ++ip) {
      const int pdg = static_cast<int>(eval(fPdg, ip));
      const int st = static_cast<int>(eval(fStatus, ip));
      if (onlyFinalMuons && st != 1) {
        continue;
      }
      if (onlyFinalMuons && std::abs(pdg) != 13) {
        continue;
      }
      if (ahcalregion) {
        bool inAhcal = (std::abs(vx-0.7) < 0.75 && std::abs(vy-0.3) < 0.75);
        if (!inAhcal) {
          continue;
        }
      }

      const double pxi = eval(fPx, ip) * 1.0e-3;
      const double pyi = eval(fPy, ip) * 1.0e-3;
      const double pzi = eval(fPz, ip) * 1.0e-3;
      const double mi = eval(fMass, ip) * 1.0e-3;
      const double ei = std::sqrt(pxi * pxi + pyi * pyi + pzi * pzi + mi * mi);

      px.push_back(pxi);
      py.push_back(pyi);
      pz.push_back(pzi);
      E.push_back(ei);
      pdgc.push_back(pdg);
      firstMother.push_back(0);
      status.push_back(st);
    }

    if (px.empty()) {
      skippedEmpty += count;
      continue;
    }

    histSampledCounts.Fill(count);
    for (Long64_t copy = 0; copy < count; ++copy) {
      if (smearing) {
        // Apply smearing to momentum and position
        for (size_t i = 0; i < px.size(); ++i) {
          double smearFactor_x = rng.Gaus(1.0, pSmearPercent);
          double smearFactor_y = rng.Gaus(1.0, pSmearPercent);
          double smearFactor_z = rng.Gaus(1.0, pSmearPercent);
          double pMag = std::sqrt(px[i]*px[i] + py[i]*py[i] + pz[i]*pz[i]);
          px[i] *= smearFactor_x;
          py[i] *= smearFactor_y;
          pz[i] *= smearFactor_z;
          E[i] = std::sqrt(px[i]*px[i] + py[i]*py[i] + pz[i]*pz[i] + (E[i]*E[i] - pMag*pMag));
        }
        vx += rng.Gaus(0.0, xSmearSigma_m);
        vy += rng.Gaus(0.0, xSmearSigma_m);
        vz += rng.Gaus(0.0, xSmearSigma_m);
      }
      if (filledInCurrentFile >= entriesPerFile && fileIndex + 1 < nFiles) {
        closeOutput();
        ++fileIndex;
        filledInCurrentFile = 0;
        openOutput(fileIndex);
        if (outputFailed || !out || !tout) {
          closeOutput();
          return;
        }
      }
      out->cd();
      tout->Fill();
      ++filled;
      ++filledInCurrentFile;
    }
  }
  histSampledCounts.SaveAs("histSampledCounts.root");
  closeOutput();

  std::cout << "Input entries: " << nIn << std::endl;
  std::cout << "Entries with positive weight: " << usable << std::endl;
  std::cout << "Sum of weights: " << sumWeight << std::endl;
  std::cout << "Unique sampled entries: " << uniqueSampledEntries << std::endl;
  std::cout << "Skipped sampled entries with no selected particles: "
            << skippedEmpty << std::endl;
  std::cout << "Wrote " << filled << " entries to " << nFiles
            << " file(s) with prefix " << output << std::endl;
}

int main(){
  convert_evnt_to_gfaser();
  return 0;
}
