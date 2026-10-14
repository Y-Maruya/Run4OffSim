#include "response.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#ifdef AHCAL_WITH_ROOT
#include <TFile.h>
#include <TObjString.h>
#include <TTree.h>
#include <memory>
#endif

// Internal machine-generated format. User configuration is YAML via simulate.py.
struct Job {
    ahcal::Config c;
    std::uint64_t seed = 12345;
    double scan_min = 0.01, scan_max = 1000;
    int points = 200, samples = 1000;
    bool log_spacing = true;
    std::string metadata_path;
};
Job read_job(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot read resolved job");
    Job j; int sat, fluct, log;
    if (!(in >> j.seed >> j.c.mip_mev >> j.c.pe_per_mip >> j.c.pe_per_mip_sigma >> j.c.gain >> j.c.pixels
          >> j.c.capacitance_pf >> j.c.max_charge_fc >> j.c.noise_fc >> j.c.threshold_fc
          >> sat >> fluct >> j.c.threshold_pixels >> j.c.scale)) throw std::runtime_error("Invalid resolved job header");
    if (sat < 0 || sat > 2) throw std::runtime_error("Invalid saturation enum");
    j.c.saturation = static_cast<ahcal::Saturation>(sat); j.c.fluctuations = fluct;
    for (double& p : j.c.p) if (!(in >> p)) throw std::runtime_error("Invalid empirical coefficients");
    if (!(in >> j.scan_min >> j.scan_max >> j.points >> j.samples >> log)) throw std::runtime_error("Invalid scan settings");
    j.log_spacing = log;
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(in, j.metadata_path);
    j.c.validate();
    if (!std::isfinite(j.scan_min) || !std::isfinite(j.scan_max) || j.scan_min < 0 ||
        j.scan_max <= j.scan_min || j.points < 2 || j.samples < 1 || (j.log_spacing && j.scan_min <= 0))
        throw std::runtime_error("Invalid scan range");
    return j;
}
struct Moments {
    int n = 0; double mean = 0, m2 = 0;
    void add(double x) { ++n; const double d = x-mean; mean += d/n; m2 += d*(x-mean); }
    double rms() const { return std::sqrt(std::max(0.0, m2/n)); }
};
void curve(const Job& j, const std::string& output) {
    std::ofstream out(output);
    if (!out) throw std::runtime_error("Cannot create CSV");
    out << std::setprecision(17);
    out << "true_mip,true_edep_mev,expected_pe,noiseless_assumed_mip,mean_assumed_mip,rms_assumed_mip,mean_before_asic_mip,mean_fired_pixels,mean_charge_before_fc,mean_charge_after_fc,clip_fraction,below_threshold_fraction\n";
    ahcal::Response model(j.c, j.seed);
    for (int i = 0; i < j.points; ++i) {
        const double t = static_cast<double>(i)/(j.points-1);
        const double x = j.log_spacing ? std::exp(std::log(j.scan_min)*(1-t)+std::log(j.scan_max)*t)
                                      : j.scan_min*(1-t)+j.scan_max*t;
        const auto expected = model.digitize_mip(x, true);
        Moments reco, before, fired, q_before, q_after; int clipped = 0, below = 0;
        for (int k=0; k<j.samples; ++k) {
            const auto r = model.digitize_mip(x);
            reco.add(r.assumed_mip); before.add(r.mip_before_asic); fired.add(r.fired_pixels);
            q_before.add(r.charge_before_fc); q_after.add(r.charge_after_fc);
            clipped += r.clipped; below += r.below_threshold;
        }
        out << x << ',' << x*j.c.mip_mev << ',' << expected.expected_pe << ',' << expected.assumed_mip << ','
            << reco.mean << ',' << reco.rms() << ',' << before.mean << ',' << fired.mean << ','
            << q_before.mean << ',' << q_after.mean << ',' << static_cast<double>(clipped)/j.samples << ','
            << static_cast<double>(below)/j.samples << '\n';
    }
    out.close(); if (!out) throw std::runtime_error("CSV write failed");
}
#ifdef AHCAL_WITH_ROOT
template<class T> void bind(TTree* tree, const char* name, T* address) {
    if (!tree->GetBranch(name) || tree->SetBranchAddress(name, address) < 0)
        throw std::runtime_error(std::string("Missing or incompatible branch: ")+name);
}
void root_file(const Job& j, const std::string& input, const std::string& output) {
    auto in = std::unique_ptr<TFile>(TFile::Open(input.c_str(), "READ"));
    if (!in || in->IsZombie()) throw std::runtime_error("Cannot open input ROOT file");
    TTree* source = nullptr; in->GetObject("treeEvt", source);
    if (!source) throw std::runtime_error("Input ROOT file has no treeEvt");
    int event_id;
    std::vector<int> *ids=nullptr, *layers=nullptr, *xs=nullptr, *ys=nullptr;
    std::vector<double>* visible=nullptr;
    bind(source,"EvtID",&event_id); bind(source,"vecHcalCellID",&ids);
    bind(source,"vecAHCALLayer",&layers); bind(source,"vecAHCALCellX",&xs);
    bind(source,"vecAHCALCellY",&ys); bind(source,"vecHcalVisibleEdepCell",&visible);
    auto out = std::unique_ptr<TFile>(TFile::Open(output.c_str(), "RECREATE"));
    if (!out || out->IsZombie()) throw std::runtime_error("Cannot create output ROOT file");
    out->cd();
    // Preserve every input branch, including truth information outside HCAL.
    TTree* tree = source->CloneTree(0);
    if (!tree) throw std::runtime_error("Cannot clone input tree");
    std::vector<double> true_mip, assumed_mip, pixels, q_before, q_noisy, q_after, e_before, digi;
    std::vector<int> clipped_flags, below_flags;
    double digi_sum=0, before_sum=0; int clipped_count=0, below_count=0;
    auto branch = [&](const char* name, auto* address) {
        if (tree->GetBranch(name)) throw std::runtime_error(std::string("Digitization branch already exists: ")+name);
        tree->Branch(name,address);
    };
    branch("vecHcalTrueMIP",&true_mip); branch("vecHcalAssumedMIP",&assumed_mip);
    branch("vecHcalSiPMPixels",&pixels); branch("vecHcalChargeBeforeRangeFC",&q_before);
    branch("vecHcalChargeNoisyFC",&q_noisy); branch("vecHcalChargeAfterRangeFC",&q_after);
    branch("vecHcalEnergyBeforeRangeCell",&e_before); branch("vecHcalDigiEnergyCell",&digi);
    branch("vecHcalClipped",&clipped_flags); branch("vecHcalBelowThreshold",&below_flags);
    branch("HcalEnergyBeforeRangeSum",&before_sum); branch("HcalDigiEnergySum",&digi_sum);
    branch("HcalClippedCellCount",&clipped_count); branch("HcalBelowThresholdCellCount",&below_count);
    ahcal::Response model(j.c,j.seed);
    for (Long64_t n=0; n<source->GetEntries(); ++n) {
        if (source->GetEntry(n)<=0 || !ids || !layers || !xs || !ys || !visible)
            throw std::runtime_error("Cannot read input event "+std::to_string(n));
        const auto size=visible->size();
        if (ids->size()!=size || layers->size()!=size || xs->size()!=size || ys->size()!=size)
            throw std::runtime_error("HCAL vector sizes differ in event "+std::to_string(n));
        true_mip.clear(); assumed_mip.clear(); pixels.clear(); q_before.clear(); q_noisy.clear();
        q_after.clear(); e_before.clear(); digi.clear(); clipped_flags.clear(); below_flags.clear();
        digi_sum=before_sum=0; clipped_count=below_count=0;
        for (size_t k=0;k<size;++k) {
            if (layers->at(k)<0) throw std::runtime_error("Negative HCAL layer");
            const auto r=model.digitize_mev(visible->at(k));
            true_mip.push_back(r.true_mip); assumed_mip.push_back(r.assumed_mip);
            pixels.push_back(r.fired_pixels); q_before.push_back(r.charge_before_fc);
            q_noisy.push_back(r.charge_noisy_fc); q_after.push_back(r.charge_after_fc);
            e_before.push_back(r.mip_before_asic*j.c.mip_mev); digi.push_back(r.assumed_mip*j.c.mip_mev);
            clipped_flags.push_back(r.clipped); below_flags.push_back(r.below_threshold);
            before_sum += e_before.back(); digi_sum += digi.back();
            clipped_count += r.clipped; below_count += r.below_threshold;
        }
        if (tree->Fill()<0) throw std::runtime_error("ROOT tree fill failed");
    }
    out->cd();
    if (tree->Write()<=0) throw std::runtime_error("ROOT tree write failed");
    TObjString* geometry=nullptr; in->GetObject("Run4GeometryConfig",geometry);
    if (geometry) geometry->Write("Run4GeometryConfig");
    std::ifstream meta(j.metadata_path);
    if (!meta) throw std::runtime_error("Cannot read resolved config metadata");
    std::string text((std::istreambuf_iterator<char>(meta)),{});
    TObjString config(text.c_str()); config.Write("DigitizationConfig");
    out->Close(); source->ResetBranchAddresses();
}
#endif
int main(int argc, char** argv) {
    try {
        if (argc<4) throw std::runtime_error("Internal usage: engine job curve output | engine job root input output");
        const Job job=read_job(argv[1]); const std::string mode=argv[2];
        if (mode=="curve" && argc==4) curve(job,argv[3]);
        else if (mode=="root" && argc==5) {
#ifdef AHCAL_WITH_ROOT
            root_file(job,argv[3],argv[4]);
#else
            throw std::runtime_error("Engine built without ROOT support");
#endif
        } else throw std::runtime_error("Invalid engine arguments");
        return 0;
    } catch (const std::exception& e) { std::cerr << "ahcal-response: " << e.what() << '\n'; return 1; }
}
