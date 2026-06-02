# Epicycles Fourier Visualizer Design

## Goal

Build a C++ desktop program that visualizes Fourier reconstruction with epicycles. It should animate connected rotating vectors whose radii, angular velocities, and initial angles come from Fourier coefficients, then use the final endpoint as a brush that redraws the original waveform or two-dimensional path.

## Recommended Approach

Use SFML for a native 2D window and rendering. Keep the math code independent from the renderer so DFT, CSV parsing, sample generation, and animation state can be tested without opening a window.

## User Experience

The window uses a main canvas plus a right panel. The canvas shows the origin, connected circles, rotating vector arms, the active brush point, and the traced path. The right panel shows the selected input, number of vectors, playback state, speed, color mode, and a frequency magnitude preview.

Keyboard controls:

- `Space`: pause or resume animation.
- `Left` / `Right`: switch built-in examples.
- `Up` / `Down`: increase or decrease vector count.
- `[` / `]`: slow down or speed up animation.
- `C`: toggle circle visibility.
- `V`: toggle vector arm visibility.
- `T`: toggle trace visibility.
- `R`: reset animation.
- `L`: load `data/input.csv` if present.
- `Escape`: quit.

## Inputs

Built-in examples:

- Sine blend waveform.
- Square-like waveform.
- Heart path.
- Star path.

CSV input:

- One numeric column is treated as a time-domain waveform. Points become `(time, value)`.
- Two numeric columns are treated as a two-dimensional path `(x, y)`.
- A header row is allowed and ignored when it cannot be parsed as numbers.

## Fourier Model

Represent samples as complex numbers. Compute DFT coefficients with:

`X[k] = sum(n=0..N-1, x[n] * exp(-i * 2pi * k * n / N)) / N`

Map DFT bins to signed frequencies so negative frequencies rotate in the opposite direction. Sort coefficients by descending amplitude for drawing, while preserving each coefficient's signed frequency and phase.

Each epicycle component has:

- `frequency`: signed integer frequency bin.
- `amplitude`: coefficient magnitude.
- `phase`: coefficient angle.

At time `t`, its vector is:

`amplitude * exp(i * (frequency * 2pi * t + phase))`

The endpoint after summing the active components is the brush location.

## Rendering

Use a dark neutral background with high-contrast colored geometry. Component hue is derived from frequency index, radius opacity is lower than vector opacity, and trace points fade by age. The right-panel spectrum bars use amplitude for height and brightness.

The canvas normalizes imported or generated samples to fit comfortably inside the available drawing area. For one-dimensional waveforms, time is mapped to horizontal position and amplitude to vertical position before the DFT step so the same epicycle engine can draw everything as a 2D path.

## Files

- `CMakeLists.txt`: build configuration.
- `src/main.cpp`: application entry point and event loop.
- `src/Fourier.hpp`, `src/Fourier.cpp`: sample type, DFT, sorting, reconstruction helpers.
- `src/Samples.hpp`, `src/Samples.cpp`: built-in sample generation and CSV loading.
- `src/Visualizer.hpp`, `src/Visualizer.cpp`: animation state, controls, and SFML rendering.
- `tests/fourier_tests.cpp`: small command-line tests for DFT and CSV parsing.
- `data/input.csv`: optional user-provided CSV path input.
- `README.md`: build, run, controls, CSV format.

## Verification

Build the project with CMake. Run the command-line Fourier tests. Run the SFML app and verify that built-in examples animate, the brush draws the target path, controls respond, and `L` loads `data/input.csv` when present.
