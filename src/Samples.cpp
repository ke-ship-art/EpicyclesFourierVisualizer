#include "Samples.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

constexpr double pi = 3.14159265358979323846;

bool parseDouble(const std::string& text, double& value) {
    std::size_t parsed = 0;
    try {
        value = std::stod(text, &parsed);
    } catch (...) {
        return false;
    }

    while (parsed < text.size() && std::isspace(static_cast<unsigned char>(text[parsed]))) {
        ++parsed;
    }
    return parsed == text.size() && std::isfinite(value) && std::abs(value) <= 1e12;
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> cells;
    std::stringstream stream(line);
    std::string cell;
    while (std::getline(stream, cell, ',')) {
        cells.push_back(cell);
    }
    return cells;
}

SampleSet makeWaveform(const std::string& name, std::size_t count, const std::vector<double>& yValues) {
    std::vector<Sample> samples;
    samples.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double x = count <= 1 ? 0.0 : -1.0 + 2.0 * static_cast<double>(i) / static_cast<double>(count - 1);
        samples.emplace_back(x, yValues[i]);
    }
    return {name, normalizeSamples(samples)};
}

} // namespace

std::vector<Sample> normalizeSamples(const std::vector<Sample>& samples) {
    if (samples.empty()) {
        return {};
    }

    if (samples.size() > 4096) throw std::runtime_error("At most 4096 samples are supported.");
    for (const auto& sample : samples) {
        if (!std::isfinite(sample.real()) || !std::isfinite(sample.imag()) || std::abs(sample.real()) > 1e12 || std::abs(sample.imag()) > 1e12)
            throw std::runtime_error("Samples must be finite and within +/-1e12.");
    }
    double minX = samples.front().real();
    double maxX = samples.front().real();
    double minY = samples.front().imag();
    double maxY = samples.front().imag();

    for (const auto& sample : samples) {
        minX = std::min(minX, sample.real());
        maxX = std::max(maxX, sample.real());
        minY = std::min(minY, sample.imag());
        maxY = std::max(maxY, sample.imag());
    }

    const double centerX = minX * 0.5 + maxX * 0.5;
    const double centerY = minY * 0.5 + maxY * 0.5;
    const double spanX = maxX - minX;
    const double spanY = maxY - minY;
    const double scale = std::max(spanX, spanY) * 0.5;
    const double safeScale = scale > 0.0 ? scale : 1.0;

    std::vector<Sample> normalized;
    normalized.reserve(samples.size());
    for (const auto& sample : samples) {
        normalized.emplace_back((sample.real() - centerX) / safeScale,
                                (sample.imag() - centerY) / safeScale);
    }
    return normalized;
}

std::vector<SampleSet> makeBuiltInSamples(std::size_t count) {
    std::vector<SampleSet> sets;

    std::vector<double> sineY(count);
    std::vector<double> squareY(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double t = 2.0 * pi * static_cast<double>(i) / static_cast<double>(count);
        sineY[i] = 0.62 * std::sin(t) + 0.26 * std::sin(3.0 * t + 0.6) + 0.12 * std::sin(7.0 * t);
        squareY[i] = std::sin(t) >= 0.0 ? 0.75 : -0.75;
    }
    sets.push_back(makeWaveform("Sine blend", count, sineY));
    sets.push_back(makeWaveform("Square wave", count, squareY));

    std::vector<Sample> heart;
    heart.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double t = 2.0 * pi * static_cast<double>(i) / static_cast<double>(count);
        const double x = 16.0 * std::pow(std::sin(t), 3.0);
        const double y = 13.0 * std::cos(t) - 5.0 * std::cos(2.0 * t) -
                         2.0 * std::cos(3.0 * t) - std::cos(4.0 * t);
        heart.emplace_back(x, y);
    }
    sets.push_back({"Heart path", normalizeSamples(heart)});

    std::vector<Sample> star;
    star.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double t = 2.0 * pi * static_cast<double>(i) / static_cast<double>(count);
        const double radius = 0.62 + 0.34 * std::cos(5.0 * t);
        star.emplace_back(radius * std::cos(t), radius * std::sin(t));
    }
    sets.push_back({"Star path", normalizeSamples(star)});

    return sets;
}

SampleSet loadCsvSamples(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Could not open CSV file: " + path.string());
    }

    if (std::filesystem::file_size(path) > 2 * 1024 * 1024) throw std::runtime_error("CSV exceeds 2 MiB.");
    std::vector<double> oneColumn;
    std::vector<Sample> twoColumn;
    std::string line;
    std::size_t lineNumber = 0, columns = 0, count = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        if(lineNumber == 1 && line.rfind("\xEF\xBB\xBF",0) == 0) line.erase(0,3);
        const auto last = line.find_last_not_of(" \t\r");
        if(last != std::string::npos && line[last] == ',') throw std::runtime_error("Empty CSV column at line " + std::to_string(lineNumber));
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        auto cells = splitCsvLine(line);
        for (auto& cell : cells) {
            const auto first = cell.find_first_not_of(" \t\r");
            cell = first == std::string::npos ? "" : cell.substr(first, cell.find_last_not_of(" \t\r") - first + 1);
        }
        if (count == 0 && columns == 0 && (cells == std::vector<std::string>{"x", "y"} || cells == std::vector<std::string>{"value"} || cells == std::vector<std::string>{"y"})) { columns = cells.size(); continue; }
        double first = 0, second = 0;
        if ((cells.size() != 1 && cells.size() != 2) || (columns && cells.size() != columns) ||
            !parseDouble(cells[0], first) || (cells.size() == 2 && !parseDouble(cells[1], second)))
            throw std::runtime_error("Invalid or mixed-column CSV at line " + std::to_string(lineNumber));
        columns = cells.size();
        if (++count > 4096) throw std::runtime_error("CSV exceeds 4096 samples at line " + std::to_string(lineNumber));
        if (columns == 2) twoColumn.emplace_back(first, second); else oneColumn.push_back(first);
    }

    if (!twoColumn.empty()) {
        return {path.stem().string(), normalizeSamples(twoColumn)};
    }

    if (!oneColumn.empty()) {
        std::vector<Sample> waveform;
        waveform.reserve(oneColumn.size());
        for (std::size_t i = 0; i < oneColumn.size(); ++i) {
            const double x = oneColumn.size() <= 1
                                 ? 0.0
                                 : -1.0 + 2.0 * static_cast<double>(i) /
                                              static_cast<double>(oneColumn.size() - 1);
            waveform.emplace_back(x, oneColumn[i]);
        }
        return {path.stem().string(), normalizeSamples(waveform)};
    }

    throw std::runtime_error("CSV did not contain numeric samples: " + path.string());
}
