#include "Fourier.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

constexpr double pi = 3.14159265358979323846;

int signedFrequency(std::size_t k, std::size_t n) {
    if (k <= n / 2) {
        return static_cast<int>(k);
    }
    return static_cast<int>(k) - static_cast<int>(n);
}

} // namespace

std::vector<FourierComponent> computeDft(const std::vector<Sample>& samples) {
    std::vector<FourierComponent> components;
    const std::size_t n = samples.size();
    if (n == 0) {
        return components;
    }

    if (n > 4096) throw std::runtime_error("At most 4096 samples are supported.");
    for (const auto& v : samples) if (!std::isfinite(v.real()) || !std::isfinite(v.imag()) || std::abs(v.real()) > 1e12 || std::abs(v.imag()) > 1e12) throw std::runtime_error("Invalid Fourier sample.");
    components.reserve(n);
    if ((n & (n - 1)) == 0) {
        auto values = samples;
        for (std::size_t i = 1, j = 0; i < n; ++i) {
            std::size_t bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap(values[i], values[j]);
        }
        for (std::size_t length = 2; length <= n; length <<= 1) {
            const Sample root(std::cos(-2*pi/length), std::sin(-2*pi/length));
            for (std::size_t offset = 0; offset < n; offset += length) {
                Sample w(1, 0);
                for (std::size_t j = 0; j < length/2; ++j) {
                    const auto u = values[offset+j], v = values[offset+j+length/2]*w;
                    values[offset+j] = u+v; values[offset+j+length/2] = u-v; w *= root;
                }
            }
        }
        for (std::size_t k = 0; k < n; ++k) {
            const auto coefficient = values[k] / static_cast<double>(n);
            components.push_back({signedFrequency(k,n),std::abs(coefficient),std::arg(coefficient),coefficient});
        }
        return components;
    }
    for (std::size_t k = 0; k < n; ++k) {
        Sample sum = {0.0, 0.0};
        for (std::size_t sampleIndex = 0; sampleIndex < n; ++sampleIndex) {
            const double angle = -2.0 * pi * static_cast<double>(k) *
                                 static_cast<double>(sampleIndex) / static_cast<double>(n);
            sum += samples[sampleIndex] * Sample(std::cos(angle), std::sin(angle));
        }

        const Sample coefficient = sum / static_cast<double>(n);
        components.push_back({
            signedFrequency(k, n),
            std::abs(coefficient),
            std::arg(coefficient),
            coefficient,
        });
    }

    return components;
}

std::vector<FourierComponent> sortByAmplitude(std::vector<FourierComponent> components) {
    std::stable_sort(components.begin(), components.end(),
                     [](const FourierComponent& lhs, const FourierComponent& rhs) {
                         return lhs.amplitude > rhs.amplitude;
                     });
    return components;
}

Sample reconstructPoint(const std::vector<FourierComponent>& components, double t, std::size_t count) {
    const std::size_t limit = std::min(count, components.size());
    Sample point = {0.0, 0.0};

    for (std::size_t i = 0; i < limit; ++i) {
        const auto& component = components[i];
        const double angle = 2.0 * pi * static_cast<double>(component.frequency) * t + component.phase;
        point += Sample(component.amplitude * std::cos(angle), component.amplitude * std::sin(angle));
    }

    return point;
}
