#include "Fourier.hpp"

#include <algorithm>
#include <cmath>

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

    components.reserve(n);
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
