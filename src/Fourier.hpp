#pragma once

#include <complex>
#include <cstddef>
#include <vector>

using Sample = std::complex<double>;

struct FourierComponent {
    int frequency = 0;
    double amplitude = 0.0;
    double phase = 0.0;
    Sample coefficient = {0.0, 0.0};
};

std::vector<FourierComponent> computeDft(const std::vector<Sample>& samples);
std::vector<FourierComponent> sortByAmplitude(std::vector<FourierComponent> components);
Sample reconstructPoint(const std::vector<FourierComponent>& components, double t, std::size_t count);
