#include <cmath>
#include <iostream>
#include <vector>

#include "TFile.h"
#include "TH3D.h"
#include "TRandom3.h"
#include "TTree.h"

// Sample independent single-muon events from p_theta_phi in an input ROOT file.
// The source histogram has p [GeV], theta [mrad], and phi [rad].
void sample_p_theta_phi(const char *input = "evnt_p_theta.root",
                        const char *output =
                            "/afs/cern.ch/work/y/ymaruya/private/AHCALDatalink/Sim/Fluka/muon_onepos/muon_flux_vtx750_350_5000_1000000.gfaser.root",
                        Long64_t nOut = 1000000,
                        UInt_t seed = 12345,
                        int pdg = -13,
                        double vertexXmm = 750.0,
                        double vertexYmm = 350.0,
                        double vertexZmm = 5000.0)
{
  TFile in(input, "READ");
  if (in.IsZombie()) {
    std::cerr << "Failed to open input file: " << input << std::endl;
    return;
  }

  auto *pThetaPhi = static_cast<TH3D *>(in.Get("p_theta_phi"));
  if (!pThetaPhi || pThetaPhi->Integral() <= 0.0) {
    std::cerr << "A non-empty TH3D named p_theta_phi is required in: "
              << input << std::endl;
    return;
  }

  TFile out(output, "RECREATE");
  if (out.IsZombie()) {
    std::cerr << "Failed to create output file: " << output << std::endl;
    return;
  }

  // The requested vertex is specified in mm; gFaser stores positions in m.
  double vx = vertexXmm * 1.0e-3;
  double vy = vertexYmm * 1.0e-3;
  double vz = vertexZmm * 1.0e-3;
  std::vector<double> px;
  std::vector<double> py;
  std::vector<double> pz;
  std::vector<double> E;
  std::vector<int> pdgc;
  std::vector<int> firstMother;
  std::vector<int> status;

  TTree tree("gFaser", "Independent single-muon samples from p_theta_phi");
  tree.Branch("vx", &vx);
  tree.Branch("vy", &vy);
  tree.Branch("vz", &vz);
  tree.Branch("px", &px);
  tree.Branch("py", &py);
  tree.Branch("pz", &pz);
  tree.Branch("E", &E);
  tree.Branch("pdgc", &pdgc);
  tree.Branch("firstMother", &firstMother);
  tree.Branch("status", &status);

  constexpr double muonMassGeV = 0.1056583755;
  TRandom3 rng(seed);
  for (Long64_t i = 0; i < nOut; ++i) {
    double p = 0.0;
    double thetaMrad = 0.0;
    double phi = 0.0;
    pThetaPhi->GetRandom3(p, thetaMrad, phi, &rng);

    const double theta = thetaMrad * 1.0e-3;
    const double pt = p * std::sin(theta);
    px = {pt * std::cos(phi)};
    py = {pt * std::sin(phi)};
    pz = {p * std::cos(theta)};
    E = {std::sqrt(p * p + muonMassGeV * muonMassGeV)};
    pdgc = {pdg};
    firstMother = {0};
    status = {1};
    tree.Fill();
  }

  out.cd();
  tree.Write();
  out.Close();
  std::cout << "Wrote " << nOut << " sampled single-muon events to "
            << output << " at vertex (" << vertexXmm << ", " << vertexYmm
            << ", " << vertexZmm << ") mm" << std::endl;
}
