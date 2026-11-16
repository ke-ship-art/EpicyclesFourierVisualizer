#include "Fourier.hpp"
#include "Samples.hpp"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

constexpr double pi = 3.14159265358979323846;

void require(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

void test_cosine_has_dominant_unit_frequency() {
    std::vector<Sample> samples;
    constexpr int sampleCount = 64;
    samples.reserve(sampleCount);
    for (int n = 0; n < sampleCount; ++n) {
        samples.emplace_back(std::cos(2.0 * pi * n / sampleCount), 0.0);
    }

    const auto components = sortByAmplitude(computeDft(samples));
    require(!components.empty(), "DFT should return components");
    require(std::abs(components.front().frequency) == 1,
            "dominant cosine frequency should be +1 or -1");
    require(std::abs(components.front().amplitude - 0.5) < 1e-9,
            "dominant cosine amplitude should be 0.5");
}

void test_full_reconstruction_matches_first_sample_at_zero_time() {
    const std::vector<Sample> samples = {
        {1.0, 2.0},
        {-0.5, 0.25},
        {0.75, -1.25},
        {2.0, 0.0},
    };

    const auto components = computeDft(samples);
    const auto reconstructed = reconstructPoint(components, 0.0, components.size());

    require(std::abs(reconstructed.real() - samples.front().real()) < 1e-9,
            "reconstructed real value at t=0 should match first sample");
    require(std::abs(reconstructed.imag() - samples.front().imag()) < 1e-9,
            "reconstructed imaginary value at t=0 should match first sample");
}

void test_one_column_csv_loads_as_waveform_path() {
    const auto path = std::filesystem::temp_directory_path() / "epicycles_one_column.csv";
    {
        std::ofstream file(path);
        file << "value\n";
        file << "0\n";
        file << "1\n";
        file << "0\n";
        file << "-1\n";
    }

    const auto loaded = loadCsvSamples(path);
    require(loaded.samples.size() == 4, "one-column CSV should load four samples");
    require(loaded.name.find("epicycles_one_column") != std::string::npos,
            "loaded CSV should keep the file stem in its display name");
    require(std::abs(loaded.samples.front().real() + 1.0) < 1e-9,
            "one-column CSV should map first sample to left edge after normalization");
}

void test_two_column_csv_loads_as_path() {
    const auto path = std::filesystem::temp_directory_path() / "epicycles_two_column.csv";
    {
        std::ofstream file(path);
        file << "x,y\n";
        file << "0,0\n";
        file << "2,0\n";
        file << "2,2\n";
        file << "0,2\n";
    }

    const auto loaded = loadCsvSamples(path);
    require(loaded.samples.size() == 4, "two-column CSV should load four path points");
    require(std::abs(loaded.samples.front().real() + 1.0) < 1e-9,
            "two-column CSV should center first x at -1");
    require(std::abs(loaded.samples.front().imag() + 1.0) < 1e-9,
            "two-column CSV should center first y at -1");
}

} // namespace

int main() {
    test_cosine_has_dominant_unit_frequency();
    test_full_reconstruction_matches_first_sample_at_zero_time();
    test_one_column_csv_loads_as_waveform_path();
    test_two_column_csv_loads_as_path();

    const auto invalid = std::filesystem::temp_directory_path() / "epicycles_invalid.csv";
    for (const auto& content : {"x,y\nNaN,1\n", "value\nInf\n", "value\n1\n2,3\n", "x,y\n1,bad\n"}) {
        { std::ofstream file(invalid); file << content; }
        bool rejected = false; try { loadCsvSamples(invalid); } catch (const std::exception&) { rejected = true; }
        require(rejected, "bad CSV must be rejected instead of silently changed");
    }
    const auto zero = computeDft(normalizeSamples({{2,2},{2,2},{2,2},{2,2}}));
    for (const auto& c : zero) require(std::isfinite(c.amplitude) && c.amplitude == 0, "constant path should have finite zero amplitude");
    for (const auto n : {1, 7, 16, 31, 64}) {
        std::vector<Sample> input;
        for (int i=0;i<n;++i) input.emplace_back(std::sin(i*.31),std::cos(i*.27));
        const auto coefficients=computeDft(input);
        for (int i=0;i<n;++i) require(std::abs(reconstructPoint(coefficients,double(i)/n,n)-input[i])<1e-8,"FFT and general DFT must reconstruct every input point");
    }
    bool limited=false;try{computeDft(std::vector<Sample>(4097));}catch(const std::exception&){limited=true;}
    require(limited,"oversized transforms must be bounded");
    std::filesystem::remove(invalid);
    std::cout << "All Fourier tests passed.\n";
    return 0;
}
