#pragma once

#include "Fourier.hpp"

#include <filesystem>
#include <string>
#include <vector>

struct SampleSet {
    std::string name;
    std::vector<Sample> samples;
};

std::vector<SampleSet> makeBuiltInSamples(std::size_t count = 512);
SampleSet loadCsvSamples(const std::filesystem::path& path);
std::vector<Sample> normalizeSamples(const std::vector<Sample>& samples);
