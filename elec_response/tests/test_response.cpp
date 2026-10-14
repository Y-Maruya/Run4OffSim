#include "../response.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <string>
void close(double a,double b,double tol) { if (std::abs(a-b)>tol) throw std::runtime_error("Mismatch: "+std::to_string(a)+" vs "+std::to_string(b)); }
int main() {
    ahcal::Config c; c.fluctuations=false;
    ahcal::Response model(c,10);
    close(model.digitize_mip(0).assumed_mip,0,0);
    close(model.digitize_mip(1e-8).assumed_mip,1e-8,1e-16);
    const double N=c.pixels,mu=100*c.pe_per_mip;
    close(model.digitize_mip(100).fired_pixels,N*(1-std::exp(-mu/N)),1e-10);
    close(model.digitize_mip(1e8).assumed_mip,c.max_charge_fc/(c.gain*ahcal::electron_fc*c.pe_per_mip),1e-10);
    // Separate gain (charge per pixel) from light yield and occupancy.
    c.saturation=ahcal::Saturation::None;
    ahcal::Response linear(c,1);
    close(linear.digitize_mev(c.mip_mev).assumed_mip,1,1e-12);
    c.gain=180000; ahcal::Response half_gain(c,1);
    close(half_gain.digitize_mip(100).assumed_mip,100,1e-12);
    close(half_gain.digitize_mip(10000).assumed_mip,2*linear.digitize_mip(10000).assumed_mip,1e-10);
    // Poisson occupancy mean and variance, from 150k independent pulses.
    c=ahcal::Config{}; c.max_charge_fc=1e12;
    ahcal::Response mc(c,123), duplicate(c,123);
    close(mc.digitize_mip(10).fired_pixels,duplicate.digitize_mip(10).fired_pixels,0);
    const double prob=-std::expm1(-130.0/c.pixels);
    const double mean=c.pixels*prob,variance=mean*(1-prob);
    double sum=0,sum2=0; const int trials=150000;
    for(int i=0;i<trials;++i) { const double x=mc.digitize_mip(10).fired_pixels; sum+=x;sum2+=x*x; }
    close(sum/trials,mean,6*std::sqrt(variance/trials));
    close(sum2/trials-(sum/trials)*(sum/trials),variance,.03*variance);
    // Gaussian light-yield spread is sampled per cell and does not change calibration.
    c=ahcal::Config{}; c.saturation=ahcal::Saturation::None; c.max_charge_fc=1e12;
    c.pe_per_mip_sigma=2;
    ahcal::Response spread(c,42), same_spread(c,42);
    close(spread.digitize_mip(1).expected_pe,same_spread.digitize_mip(1).expected_pe,0);
    const double fixed_mean=c.pe_per_mip;
    double yield_sum=0,yield_sum2=0;
    for (int i=0;i<trials;++i) {
        const auto r=spread.digitize_mip(1);
        yield_sum+=r.expected_pe; yield_sum2+=r.expected_pe*r.expected_pe;
    }
    close(yield_sum/trials,fixed_mean,0.04);
    close(yield_sum2/trials-(yield_sum/trials)*(yield_sum/trials),4,0.1);
    close(spread.digitize_mip(1,true).expected_pe,fixed_mean,0);
    c.fluctuations=false;
    close(ahcal::Response(c,42).digitize_mip(1).expected_pe,fixed_mean,0);
    c.fluctuations=true; c.pe_per_mip_sigma=30;
    ahcal::Response wide_spread(c,42);
    for (int i=0;i<1000;++i) assert(wide_spread.digitize_mip(1).expected_pe>=0);
    c.pe_per_mip_sigma=-1;
    bool invalid_sigma=false;
    try { ahcal::Response invalid(c,1); } catch(const std::exception&) {invalid_sigma=true;} assert(invalid_sigma);
    c.pe_per_mip_sigma=0;
    // Threshold versus clipping, and stable empirical response at zero/tiny input.
    c.fluctuations=false;c.saturation=ahcal::Saturation::None;c.threshold_fc=100;
    ahcal::Response threshold(c,1); assert(threshold.digitize_mip(.01).below_threshold);
    close(threshold.digitize_mip(.01).assumed_mip,0,0);
    c=ahcal::Config{};c.fluctuations=false;c.saturation=ahcal::Saturation::Empirical;
    close(ahcal::Response(c,1).digitize_mip(0).assumed_mip,0,0);
    assert(std::isfinite(ahcal::Response(c,1).digitize_mip(1e-10).assumed_mip));
    bool failed=false;
    try { model.digitize_mip(-1); } catch(const std::exception&) {failed=true;} assert(failed);
    failed=false;
    try { model.digitize_mip(std::numeric_limits<double>::quiet_NaN()); } catch(const std::exception&) {failed=true;} assert(failed);
    std::cout<<"C++ response physics checks passed\n";
}
