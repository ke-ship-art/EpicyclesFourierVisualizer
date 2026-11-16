#include "Visualizer.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {

constexpr unsigned int windowWidth = 1280;
constexpr unsigned int windowHeight = 780;
constexpr float panelWidth = 300.0f;
constexpr double pi = 3.14159265358979323846;

sf::Color hsv(float hue, float saturation, float value, float alpha = 255.0f) {
    hue = std::fmod(hue, 360.0f);
    if (hue < 0.0f) {
        hue += 360.0f;
    }

    const float chroma = value * saturation;
    const float x = chroma * (1.0f - std::fabs(std::fmod(hue / 60.0f, 2.0f) - 1.0f));
    const float match = value - chroma;

    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    if (hue < 60.0f) {
        r = chroma;
        g = x;
    } else if (hue < 120.0f) {
        r = x;
        g = chroma;
    } else if (hue < 180.0f) {
        g = chroma;
        b = x;
    } else if (hue < 240.0f) {
        g = x;
        b = chroma;
    } else if (hue < 300.0f) {
        r = x;
        b = chroma;
    } else {
        r = chroma;
        b = x;
    }

    return {
        static_cast<sf::Uint8>((r + match) * 255.0f),
        static_cast<sf::Uint8>((g + match) * 255.0f),
        static_cast<sf::Uint8>((b + match) * 255.0f),
        static_cast<sf::Uint8>(std::clamp(alpha, 0.0f, 255.0f)),
    };
}

bool loadSystemFont(sf::Font& font) {
    const std::vector<std::string> candidates = {
        "assets/font.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
    };

    for (const auto& candidate : candidates) {
        if (std::filesystem::exists(candidate) && font.loadFromFile(candidate)) {
            return true;
        }
    }
    return false;
}

} // namespace

void Visualizer::run(const std::string& inputPath, const std::string& screenshotPath) {
    if (!inputPath.empty()) inputPath_ = inputPath;
    loadBuiltIns();
    if (!inputPath.empty()) loadCsvInput();
    if (!loadSystemFont(font_)) throw std::runtime_error("No UI font found. Place a font at assets/font.ttf.");

    sf::RenderWindow window(sf::VideoMode(windowWidth, windowHeight), "Epicycles Fourier Visualizer");
    window.setFramerateLimit(60);

    sf::Clock clock;
    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            handleEvent(event, window);
        }

        const double dt = clock.restart().asSeconds();
        update(dt);

        window.clear(sf::Color(14, 17, 23));
        render(window);
        window.display();
        if (!screenshotPath.empty()) { sf::RenderTexture capture; if(!capture.create(window.getSize().x,window.getSize().y)) throw std::runtime_error("Could not create screenshot target."); capture.clear(sf::Color(14,17,23)); render(capture); capture.display(); if(!capture.getTexture().copyToImage().saveToFile(screenshotPath)) throw std::runtime_error("Could not save screenshot."); return; }
    }
}

void Visualizer::loadBuiltIns() {
    sampleSets_ = makeBuiltInSamples();
    setActiveSamples(0);
}

void Visualizer::setActiveSamples(std::size_t index) {
    if (sampleSets_.empty()) {
        return;
    }
    activeSet_ = index % sampleSets_.size();
    recomputeFourier();
    resetTrace();
    status_ = "Loaded " + sampleSets_[activeSet_].name;
}

void Visualizer::loadCsvInput() {
    try {
        const auto loaded = loadCsvSamples(std::filesystem::path(inputPath_));
        if (sampleSets_.empty()) {
            sampleSets_.push_back(loaded);
        } else if (sampleSets_.back().name == loaded.name) {
            sampleSets_.back() = loaded;
        } else {
            sampleSets_.push_back(loaded);
        }
        setActiveSamples(sampleSets_.size() - 1);
        status_ = "Loaded " + std::filesystem::path(inputPath_).filename().string();
    } catch (const std::exception& error) {
        status_ = error.what();
    }
}

void Visualizer::recomputeFourier() {
    if (sampleSets_.empty()) {
        return;
    }
    components_ = sortByAmplitude(computeDft(sampleSets_[activeSet_].samples));
    vectorCount_ = std::clamp<std::size_t>(vectorCount_, 1, std::max<std::size_t>(1, components_.size()));
}

void Visualizer::resetTrace() {
    trace_.clear();
    time_ = 0.0;
}

void Visualizer::handleEvent(const sf::Event& event, sf::RenderWindow& window) {
    if (event.type == sf::Event::Closed) {
        window.close();
        return;
    }
    if (event.type == sf::Event::Resized) {
        window.setView(sf::View(sf::FloatRect(0, 0, std::max(800u,event.size.width), std::max(780u,event.size.height))));
        return;
    }
    if (event.type == sf::Event::MouseWheelScrolled) {
        vectorCount_ = event.mouseWheelScroll.delta > 0 ? std::min(vectorCount_+1,components_.size()) : std::max<std::size_t>(1,vectorCount_-1);
        resetTrace(); return;
    }
    if (event.type != sf::Event::KeyPressed) {
        return;
    }

    switch (event.key.code) {
    case sf::Keyboard::Escape:
        window.close();
        break;
    case sf::Keyboard::Space:
        paused_ = !paused_;
        break;
    case sf::Keyboard::Right:
        setActiveSamples(activeSet_ + 1);
        break;
    case sf::Keyboard::Left:
        setActiveSamples(activeSet_ + sampleSets_.size() - 1);
        break;
    case sf::Keyboard::Up:
        vectorCount_ = std::min(vectorCount_ + 5, components_.size());
        resetTrace();
        break;
    case sf::Keyboard::Down:
        vectorCount_ = vectorCount_ > 5 ? vectorCount_ - 5 : 1;
        resetTrace();
        break;
    case sf::Keyboard::LBracket:
        speed_ = std::max(0.02, speed_ * 0.8);
        break;
    case sf::Keyboard::RBracket:
        speed_ = std::min(2.0, speed_ * 1.25);
        break;
    case sf::Keyboard::C:
        showCircles_ = !showCircles_;
        break;
    case sf::Keyboard::V:
        showVectors_ = !showVectors_;
        break;
    case sf::Keyboard::T:
        showTrace_ = !showTrace_;
        break;
    case sf::Keyboard::R:
        resetTrace();
        break;
    case sf::Keyboard::L:
        loadCsvInput();
        break;
    default:
        break;
    }
}

void Visualizer::update(double dt) {
    if (paused_ || components_.empty()) {
        return;
    }

    time_ += dt * speed_;
    if (time_ >= 1.0) {
        time_ = std::fmod(time_, 1.0);
        trace_.clear();
    }

    trace_.push_back(reconstructPoint(components_, time_, vectorCount_));
    const std::size_t maxTrace = sampleSets_.empty() ? 512 : sampleSets_[activeSet_].samples.size() * 2;
    if (trace_.size() > maxTrace) {
        trace_.erase(trace_.begin(), trace_.begin() + static_cast<std::ptrdiff_t>(trace_.size() - maxTrace));
    }
}

void Visualizer::render(sf::RenderTarget& window) {
    const auto size = window.getView().getSize();
    const sf::FloatRect canvas(0.0f, 0.0f, size.x - panelWidth, size.y);
    const sf::FloatRect panel(size.x - panelWidth, 0.0f, panelWidth, size.y);

    sf::RectangleShape canvasBack({canvas.width, canvas.height});
    canvasBack.setPosition(canvas.left, canvas.top);
    canvasBack.setFillColor(sf::Color(12, 15, 21));
    window.draw(canvasBack);

    sf::RectangleShape panelBack({panel.width, panel.height});
    panelBack.setPosition(panel.left, panel.top);
    panelBack.setFillColor(sf::Color(22, 27, 36));
    window.draw(panelBack);

    if (!sampleSets_.empty()) {
        sf::VertexArray outline(sf::LineStrip);
        for (const auto& sample : sampleSets_[activeSet_].samples) outline.append(sf::Vertex(toScreen(sample, canvas),sf::Color(150,165,190,75)));
        window.draw(outline);
    }
    renderTrace(window, canvas);
    renderEpicycles(window, canvas);
    renderPanel(window, panel);
}

void Visualizer::renderEpicycles(sf::RenderTarget& target, const sf::FloatRect& canvas) {
    Sample center = {0.0, 0.0};
    const std::size_t limit = std::min(vectorCount_, components_.size());

    sf::CircleShape originDot(4.0f);
    originDot.setOrigin(4.0f, 4.0f);
    originDot.setPosition(toScreen(center, canvas));
    originDot.setFillColor(sf::Color(220, 230, 240));
    target.draw(originDot);

    for (std::size_t i = 0; i < limit; ++i) {
        const auto& component = components_[i];
        const auto centerScreen = toScreen(center, canvas);
        const float scale = std::min(canvas.width, canvas.height) * 0.34f;
        const float radius = static_cast<float>(component.amplitude) * scale;
        const double angle = 2.0 * pi * static_cast<double>(component.frequency) * time_ + component.phase;
        const Sample next = center + Sample(component.amplitude * std::cos(angle),
                                            component.amplitude * std::sin(angle));
        const auto nextScreen = toScreen(next, canvas);
        const auto color = componentColor(i);

        if (showCircles_ && radius > 0.25f) {
            sf::CircleShape circle(radius);
            circle.setOrigin(radius, radius);
            circle.setPosition(centerScreen);
            circle.setFillColor(sf::Color::Transparent);
            circle.setOutlineThickness(1.0f);
            circle.setOutlineColor(componentColor(i, 68.0f));
            target.draw(circle);
        }

        if (showVectors_) {
            sf::Vertex line[] = {
                sf::Vertex(centerScreen, sf::Color(color.r, color.g, color.b, 205)),
                sf::Vertex(nextScreen, sf::Color(color.r, color.g, color.b, 235)),
            };
            target.draw(line, 2, sf::Lines);
        }

        center = next;
    }

    sf::CircleShape brush(5.0f);
    brush.setOrigin(5.0f, 5.0f);
    brush.setPosition(toScreen(center, canvas));
    brush.setFillColor(sf::Color(111, 232, 190));
    target.draw(brush);
}

void Visualizer::renderTrace(sf::RenderTarget& target, const sf::FloatRect& canvas) {
    if (!showTrace_ || trace_.size() < 2) {
        return;
    }

    sf::VertexArray lines(sf::LineStrip, trace_.size());
    for (std::size_t i = 0; i < trace_.size(); ++i) {
        const float age = static_cast<float>(i) / static_cast<float>(trace_.size() - 1);
        lines[i].position = toScreen(trace_[i], canvas);
        lines[i].color = hsv(160.0f + 90.0f * age, 0.62f, 0.95f, 55.0f + 190.0f * age);
    }
    target.draw(lines);
}

void Visualizer::renderPanel(sf::RenderTarget& target, const sf::FloatRect& panel) {
    const float x = panel.left + 20.0f;
    float y = panel.top + 24.0f;

    drawText(target, "Epicycles", x, y, 26, sf::Color(235, 240, 248));
    y += 42.0f;
    drawText(target, sampleSets_.empty() ? "No samples" : sampleSets_[activeSet_].name, x, y, 18,
             sf::Color(126, 213, 255));
    y += 34.0f;

    std::ostringstream speedText;
    speedText << std::fixed << std::setprecision(2) << speed_;
    drawText(target, paused_ ? "Paused" : "Playing", x, y, 16, paused_ ? sf::Color(255, 202, 111) : sf::Color(111, 232, 190));
    y += 26.0f;
    drawText(target, "Vectors: " + std::to_string(vectorCount_) + "/" + std::to_string(components_.size()), x, y, 15,
             sf::Color(212, 220, 232));
    y += 24.0f;
    drawText(target, "Speed: " + speedText.str(), x, y, 15, sf::Color(212, 220, 232));
    y += 24.0f;
    drawText(target, std::string("Circles: ") + (showCircles_ ? "on" : "off"), x, y, 15, sf::Color(212, 220, 232));
    y += 24.0f;
    drawText(target, std::string("Vectors: ") + (showVectors_ ? "on" : "off"), x, y, 15, sf::Color(212, 220, 232));
    y += 24.0f;
    drawText(target, std::string("Trace: ") + (showTrace_ ? "on" : "off"), x, y, 15, sf::Color(212, 220, 232));
    y += 42.0f;

    drawText(target, "Spectrum", x, y, 18, sf::Color(235, 240, 248));
    y += 34.0f;

    const float barAreaWidth = panel.width - 40.0f;
    const float barAreaHeight = 150.0f;
    const std::size_t bars = std::min<std::size_t>(components_.size(), 48);
    const double maxAmplitude = components_.empty() ? 1.0 : std::max(1e-12, components_.front().amplitude);
    for (std::size_t i = 0; i < bars; ++i) {
        const float width = barAreaWidth / static_cast<float>(bars);
        const float normalized = static_cast<float>(components_[i].amplitude / maxAmplitude);
        sf::RectangleShape bar({std::max(2.0f, width - 2.0f), barAreaHeight * normalized});
        bar.setPosition(x + static_cast<float>(i) * width, y + barAreaHeight - bar.getSize().y);
        bar.setFillColor(componentColor(i, 220.0f));
        target.draw(bar);
    }
    y += barAreaHeight + 34.0f;

    drawText(target, "Controls", x, y, 18, sf::Color(235, 240, 248));
    y += 30.0f;
    drawText(target, "Space pause/play", x, y, 13, sf::Color(178, 188, 204));
    y += 20.0f;
    drawText(target, "Left/Right sample", x, y, 13, sf::Color(178, 188, 204));
    y += 20.0f;
    drawText(target, "Up/Down or wheel: vectors", x, y, 13, sf::Color(178, 188, 204));
    y += 20.0f;
    drawText(target, "[ ] speed", x, y, 13, sf::Color(178, 188, 204));
    y += 20.0f;
    drawText(target, "C V T toggles", x, y, 13, sf::Color(178, 188, 204));
    y += 20.0f;
    drawText(target, "R reset, L load CSV", x, y, 13, sf::Color(178, 188, 204));

    drawText(target, status_, x, panel.top + panel.height - 48.0f, 12, sf::Color(145, 156, 176));
}

void Visualizer::drawText(sf::RenderTarget& target, const std::string& text, float x, float y,
                          unsigned int size, sf::Color color) {
    if (!font_.getInfo().family.empty()) {
        sf::Text drawable(text, font_, size);
        drawable.setPosition(x, y);
        drawable.setFillColor(color);
        target.draw(drawable);
    }
}

sf::Vector2f Visualizer::toScreen(Sample point, const sf::FloatRect& canvas) const {
    const float scale = std::min(canvas.width, canvas.height) * 0.34f;
    const float centerX = canvas.left + canvas.width * 0.5f;
    const float centerY = canvas.top + canvas.height * 0.52f;
    return {
        centerX + static_cast<float>(point.real()) * scale,
        centerY - static_cast<float>(point.imag()) * scale,
    };
}

sf::Color Visualizer::componentColor(std::size_t index, float alpha) const {
    const float hue = std::fmod(205.0f + static_cast<float>(index) * 29.0f, 360.0f);
    return hsv(hue, 0.72f, 0.96f, alpha);
}
