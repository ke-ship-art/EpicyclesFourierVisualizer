#include "Visualizer.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
int main(int argc, char** argv) {
    try {
        std::string input, screenshot;
        for(int i=1;i<argc;++i){if(std::string(argv[i])=="--screenshot"){if(++i>=argc)throw std::runtime_error("--screenshot needs a PNG path");screenshot=argv[i];}else input=argv[i];}
        Visualizer visualizer; visualizer.run(input,screenshot); return 0;
    } catch(const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
