# Epicycles Fourier Visualizer Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a C++ SFML desktop app that animates Fourier epicycles from built-in examples and optional CSV paths.

**Architecture:** Math, sample loading, and rendering are separated. DFT produces signed-frequency coefficients, sample generators and CSV import produce normalized complex paths, and the visualizer owns SFML window state, controls, and drawing.

**Tech Stack:** C++17, CMake, SFML 2.x, standard library tests using a tiny custom assertion runner.

---

## File Structure

- `CMakeLists.txt`: finds SFML, builds `epicycles` and `fourier_tests`.
- `src/Fourier.hpp`, `src/Fourier.cpp`: complex sample alias, Fourier component struct, DFT, sorting, reconstruction.
- `src/Samples.hpp`, `src/Samples.cpp`: built-in examples, CSV parser, normalization.
- `src/Visualizer.hpp`, `src/Visualizer.cpp`: SFML app state, event handling, animation update, rendering.
- `src/main.cpp`: launches the visualizer.
- `tests/fourier_tests.cpp`: validates DFT and CSV parsing behavior.
- `README.md`: usage, build steps, controls, CSV format.

## Tasks

### Task 1: Project Skeleton

**Files:**
- Create: `CMakeLists.txt`
- Create: `src/main.cpp`
- Create: `README.md`

- [ ] Create a CMake project requiring C++17, SFML graphics/window/system, an `epicycles` executable, and a `fourier_tests` executable.
- [ ] Add a minimal `main.cpp` that includes `Visualizer.hpp` and calls `run()`.
- [ ] Add README instructions for configuring and building with CMake.

### Task 2: Fourier Core

**Files:**
- Create: `src/Fourier.hpp`
- Create: `src/Fourier.cpp`
- Create: `tests/fourier_tests.cpp`

- [ ] Define `using Sample = std::complex<double>;`.
- [ ] Define `struct FourierComponent { int frequency; double amplitude; double phase; Sample coefficient; };`.
- [ ] Implement `computeDft(const std::vector<Sample>& samples)` with normalized coefficients and signed frequencies.
- [ ] Implement `sortByAmplitude(std::vector<FourierComponent>)`.
- [ ] Implement `reconstructPoint(const std::vector<FourierComponent>& components, double t, std::size_t count)`.
- [ ] Add a test that a pure cosine sequence has dominant frequency `1` or `-1`.
- [ ] Add a test that reconstructing with all coefficients returns the first sample at `t = 0`.

### Task 3: Samples and CSV Loading

**Files:**
- Create: `src/Samples.hpp`
- Create: `src/Samples.cpp`
- Modify: `tests/fourier_tests.cpp`

- [ ] Add built-in sample generators for sine blend, square-like waveform, heart path, and star path.
- [ ] Add `loadCsvSamples(const std::filesystem::path& path)` that accepts one-column or two-column numeric rows and skips unparseable header rows.
- [ ] Add normalization to center and scale samples into roughly `[-1, 1]`.
- [ ] Add tests for one-column and two-column CSV parsing using temporary files.

### Task 4: Visualizer State and Controls

**Files:**
- Create: `src/Visualizer.hpp`
- Create: `src/Visualizer.cpp`

- [ ] Define `class Visualizer` with `run()`, event handling, active sample set, Fourier components, trace buffer, and display toggles.
- [ ] Implement keyboard controls: Space, Left, Right, Up, Down, `[`, `]`, C, V, T, R, L, Escape.
- [ ] Recompute components when changing examples, loading CSV, or changing vector count.

### Task 5: SFML Rendering

**Files:**
- Modify: `src/Visualizer.cpp`

- [ ] Render the main canvas with origin, epicycle circles, vector arms, brush point, and trace.
- [ ] Render right-panel labels, current input name, speed, vector count, toggles, and spectrum bars.
- [ ] Use frequency-derived colors for components and fading colors for the trace.
- [ ] Keep the drawing scaled and centered in the main canvas.

### Task 6: Final Verification

**Files:**
- Modify: `README.md`

- [ ] Build with CMake.
- [ ] Run `fourier_tests`.
- [ ] Run the app, inspect built-in examples, and verify controls.
- [ ] Update README with any platform-specific build note discovered during verification.

## Self-Review

The plan covers built-in inputs, CSV input, Fourier coefficient generation, epicycle animation, colored rendering, controls, tests, and documentation. No placeholders remain; all core file responsibilities are explicit.
