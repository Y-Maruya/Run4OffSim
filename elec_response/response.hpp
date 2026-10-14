#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <stdexcept>

namespace ahcal {
constexpr double electron_fc = 1.602176634e-4;
enum class Saturation { None, Occupancy, Empirical };
struct Config {
    double mip_mev = 0.4505, pe_per_mip = 13, pe_per_mip_sigma = 0, gain = 360000;
    std::int64_t pixels = 7284;
    double capacitance_pf = 100, max_charge_fc = 320000;
    double noise_fc = 0, threshold_fc = 0;
    Saturation saturation = Saturation::Occupancy;
    bool fluctuations = true;
    // Original attached fit: scale, threshold and p0...p4.
    double scale = 1, threshold_pixels = 0;
    double p[5] = {7284, 0, 0, 0, 0};
    void validate() const {
        for (double x : {mip_mev, pe_per_mip, gain, capacitance_pf, max_charge_fc, scale, p[0]})
            if (!std::isfinite(x) || x <= 0) throw std::runtime_error("Invalid positive response parameter");
        for (double x : {pe_per_mip_sigma, noise_fc, threshold_fc, threshold_pixels})
            if (!std::isfinite(x) || x < 0) throw std::runtime_error("Invalid nonnegative response parameter");
        if (pixels <= 0 || pixels > 1000000000LL || threshold_fc >= max_charge_fc)
            throw std::runtime_error("Invalid pixel count or threshold >= charge range");
        for (double x : p) if (!std::isfinite(x)) throw std::runtime_error("Invalid empirical coefficient");
        if (p[1] < 0 || p[1] > 1 || p[2] < 0 || p[3] < -1 || p[4] <= -1)
            throw std::runtime_error("Invalid empirical fit coefficients");
        if (!std::isfinite(gain * electron_fc * pe_per_mip) || gain * electron_fc * pe_per_mip <= 0)
            throw std::runtime_error("Response normalization overflow");
    }
};
struct Cell {
    double true_mip, expected_pe, fired_pixels;
    double charge_before_fc, charge_noisy_fc, charge_after_fc;
    double mip_before_asic, assumed_mip;
    bool clipped, below_threshold;
};
inline double empirical(double n, const Config& c) {
    if (n == 0 || n <= c.threshold_pixels) return n;
    const auto* p = c.p;
    const double term = -std::expm1(-n / p[0]);
    const double result = c.scale * ((1-p[1])*p[0]*term + p[1]*n)
        * (p[2]+1)/(p[2]+n/(p[0]*term))
        * (1+p[3]*std::exp(-n/p[0])) * (1+p[4]);
    if (!std::isfinite(result) || result < 0) throw std::runtime_error("Invalid empirical SiPM response");
    return result;
}
class Response {
    Config c_;
    std::mt19937_64 rng_;
public:
    Response(Config c, std::uint64_t seed) : c_(c), rng_(seed) { c_.validate(); }
    const Config& config() const { return c_; }
    Cell digitize_mip(double mip, bool deterministic = false) {
        if (!std::isfinite(mip) || mip < 0) throw std::runtime_error("Input MIP must be finite and nonnegative");
        const bool random = c_.fluctuations && !deterministic;
        // Sample light yield once per cell; keep the nominal mean for MIP calibration.
        const double pe_per_mip = random && mip > 0 && c_.pe_per_mip_sigma > 0
            ? std::max(0.0, std::normal_distribution<double>(c_.pe_per_mip, c_.pe_per_mip_sigma)(rng_))
            : c_.pe_per_mip;
        const double mu = mip * pe_per_mip;
        if (!std::isfinite(mu) || mu > 1e15) throw std::runtime_error("Expected p.e. exceeds supported numerical range");
        double fired;
        if (c_.saturation == Saturation::Occupancy) {
            // Poisson primary detections uniformly assigned to N pixels.
            // Occupied pixels are exactly Binomial(N, 1-exp(-mu/N)).
            const double prob = -std::expm1(-mu / c_.pixels);
            fired = random ? static_cast<double>(std::binomial_distribution<std::int64_t>(c_.pixels, prob)(rng_))
                           : c_.pixels * prob;
        } else {
            fired = random ? static_cast<double>(std::poisson_distribution<std::int64_t>(mu)(rng_)) : mu;
            if (c_.saturation == Saturation::Empirical) {
                const bool fitted = fired > c_.threshold_pixels;
                fired = empirical(fired, c_);
                // Retain rounding from the original digitizer only for stochastic runs.
                if (random && fitted) fired = std::round(fired);
            }
        }
        const double spe_fc = c_.gain * electron_fc;
        const double before = spe_fc * fired;
        double noisy = before;
        if (!deterministic && c_.noise_fc > 0)
            noisy += std::normal_distribution<double>(0, c_.noise_fc)(rng_);
        if (!std::isfinite(noisy)) throw std::runtime_error("SiPM charge overflow");
        const bool below = noisy < c_.threshold_fc;
        const double after = below ? 0 : std::clamp(noisy, 0.0, c_.max_charge_fc);
        const double norm = spe_fc * c_.pe_per_mip;
        return {mip, mu, fired, before, noisy, after, before/norm, after/norm,
                noisy > c_.max_charge_fc, below};
    }
    Cell digitize_mev(double mev) { return digitize_mip(mev / c_.mip_mev); }
};
} // namespace ahcal
