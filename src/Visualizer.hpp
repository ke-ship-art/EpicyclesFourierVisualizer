#pragma once

#include "Fourier.hpp"
#include "Samples.hpp"

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <string>
#include <vector>

class Visualizer {
public:
    void run(const std::string& inputPath = "", const std::string& screenshotPath = "");

private:
    void loadBuiltIns();
    void setActiveSamples(std::size_t index);
    void loadCsvInput();
    void recomputeFourier();
    void resetTrace();
    void handleEvent(const sf::Event& event, sf::RenderWindow& window);
    void update(double dt);
    void render(sf::RenderTarget& window);
    void renderEpicycles(sf::RenderTarget& target, const sf::FloatRect& canvas);
    void renderTrace(sf::RenderTarget& target, const sf::FloatRect& canvas);
    void renderPanel(sf::RenderTarget& target, const sf::FloatRect& panel);
    void drawText(sf::RenderTarget& target, const std::string& text, float x, float y,
                  unsigned int size, sf::Color color);
    sf::Vector2f toScreen(Sample point, const sf::FloatRect& canvas) const;
    sf::Color componentColor(std::size_t index, float alpha = 255.0f) const;

    std::vector<SampleSet> sampleSets_;
    std::size_t activeSet_ = 0;
    std::vector<FourierComponent> components_;
    std::vector<Sample> trace_;
    std::size_t vectorCount_ = 80;
    double time_ = 0.0;
    double speed_ = 0.18;
    bool paused_ = false;
    bool showCircles_ = true;
    bool showVectors_ = true;
    bool showTrace_ = true;
    std::string inputPath_ = "data/input.csv";
    std::string status_ = "Ready";
    sf::Font font_;
};
