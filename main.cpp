#include <iostream>
#include <fstream>   // std::ofstream — for writing files (like Python's open(..., 'w'))
#include <cmath>
#include <chrono>    // C++ timing library (like Python's time module)
#include <thread>    // std::this_thread::sleep_for

#include "Grid.h"
#include "Renderer.h"

// ============================================================
//  Simulation parameters — tweak freely!
// ============================================================
constexpr int   GRID_ROWS  = 150;
constexpr int   GRID_COLS  = 150;
constexpr int   WIN_W      = 800;
constexpr int   WIN_H      = 800;
constexpr float DIFFUSION  = 0.251f;  // how fast pressure spreads
constexpr int   TARGET_FPS = 5000;

// ============================================================
//  One simulation step: simple diffusion (averaging neighbours).
//
//  This is a placeholder physics kernel — easy to swap out for
//  Navier-Stokes, advection, etc. later.
//
//  We pass two grids (current, next) and write results into 'next'
//  so we don't read and write the same grid simultaneously.
//  This is "double-buffering" and is essential for correct PDE solving.
// ============================================================
void simulate_step(const Grid<float>& cur, Grid<float>& nxt) {
    int R = cur.rows();
    int C = cur.cols();

    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            // Gather neighbours, clamping at boundaries (Neumann BC)
            float up    = cur(std::max(r-1, 0),   c);
            float down  = cur(std::min(r+1, R-1), c);
            float left  = cur(r, std::max(c-1, 0));
            float right = cur(r, std::min(c+1, C-1));
            float self  = cur(r, c);

            // Weighted average: DIFFUSION controls how much neighbours pull
            float laplacian = (up + down + left + right - 4.0f * self);
            nxt(r, c) = self + DIFFUSION * laplacian;
        }
    }
}

// ============================================================
//  Initialise: Gaussian pressure bumps at two locations.
//  Good demo of how spatial patterns spread and diffuse.
// ============================================================
void init_pressure(Grid<float>& grid) {
    int R = grid.rows();
    int C = grid.cols();

    // Background pressure (like 1013 hPa, but normalised to ~0.3)
    grid.fill(0.3f);

    // Lambda (anonymous function) — C++ equivalent of Python's lambda,
    // but can capture local variables from the enclosing scope with [=].
    auto add_gaussian = [&](float cr, float cc, float amplitude, float sigma) {
        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                float dr = (r - cr * R);
                float dc = (c - cc * C);
                float dist2 = dr*dr + dc*dc;
                grid(r, c) += amplitude * std::exp(-dist2 / (2.0f * sigma * sigma));
            }
        }
    };

    add_gaussian(0.35f, 0.3f,  0.7f, 5.0f);   // high pressure system (left)
    add_gaussian(0.65f, 0.7f, -0.25f, 4.0f);  // low  pressure system (right)
}

// ============================================================
//  main() — entry point (like if __name__ == "__main__": in Python)
// ============================================================
int main() {
    std::cout << "Atmospheric Pressure Simulation\n";
    std::cout << "Grid: " << GRID_ROWS << " x " << GRID_COLS << "\n";
    std::cout << "Press any key to quit.\n";

    // Declare two grids — "double buffer" pattern.
    // 'auto' lets the compiler infer the type (like Python, but resolved at compile time).
    Grid<float> current(GRID_ROWS, GRID_COLS);
    Grid<float> next(GRID_ROWS, GRID_COLS);

    init_pressure(current);

    // Open the window
    Renderer renderer(WIN_W, WIN_H, "Atmospheric Pressure Simulation");

    // Frame timing: target a fixed FPS
    using clock = std::chrono::steady_clock;
    auto frame_duration = std::chrono::milliseconds(1000 / TARGET_FPS);

    // Open a CSV file for logging.
    // std::ofstream is C++'s file writer — like Python's open('log.csv', 'w').
    // It closes automatically when it goes out of scope (RAII again!).
    std::ofstream log_file("pressure_log.csv");
    if (!log_file.is_open())
        std::cerr << "Warning: could not open pressure_log.csv for writing\n";
    else
        log_file << "step,min,max\n";  // CSV header

    int step = 0;
    while (renderer.is_open()) {
        auto frame_start = clock::now();

        // 1. Handle window events (close button, key presses)
        if (!renderer.poll_events()) break;

        // 2. Run one physics step
        simulate_step(current, next);

        // 3. Swap buffers: next becomes current for the next iteration.
        //    std::swap on vectors is O(1) — just pointer swaps internally.

        if (step % 2000 == 1) {
            current.swap(next);

            // 4. Draw
            renderer.draw(current);   // auto_scale=true by default
        }

        // 5. Pace to target FPS
        auto elapsed = clock::now() - frame_start;
        // if (elapsed < frame_duration)
        //     std::this_thread::sleep_for(frame_duration - elapsed);

        // if (++step % 1 == 0 && log_file.is_open())
        //     log_file << step << ","
        //              << current.min_value() << ","
        //              << current.max_value() << "\n";
        if (step % 2000== 0) {
            double elapseT = elapsed.count() / 1000000.0;
            std::cout << "Step " << step << "\n";
            std::cout << "del_t: " << elapseT << " ms\n";
            std::cout << "freq: " << 1000 / elapseT << " Hz\n";
            std::cout << "\n";
        }
        // '\n' is preferred over std::endl here — endl flushes the buffer every
        // write which is slow. '\n' lets the OS batch the writes efficiently.
        ++step;
    }

    std::cout << "Simulation ended after " << step << " steps.\n";
    return 0;
}