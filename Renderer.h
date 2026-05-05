#pragma once
#include <SDL.h>  // SDL2 — replaces X11. One header gives you window, input, and drawing.
#include <string>
#include "Grid.h"

// ============================================================
//  Renderer — opens an SDL2 window and draws a Grid<float>
//
//  SDL2's mental model is simpler than X11:
//    SDL_Window*   — the OS window
//    SDL_Renderer* — a drawing context (can use GPU via Metal on macOS)
//    SDL_Texture*  — a GPU-side image we upload pixel data into each frame
//
//  The flow each frame:
//    1. Write RGBA pixels into a CPU-side buffer
//    2. Upload buffer → SDL_Texture  (SDL_UpdateTexture)
//    3. Copy texture  → window       (SDL_RenderCopy)
//    4. Flip/present                 (SDL_RenderPresent)
//
//  This is essentially the same double-buffer idea as before,
//  just with SDL managing the GPU side for us.
// ============================================================
class Renderer {
public:
    Renderer(int win_width, int win_height, const std::string& title = "Simulation");
    ~Renderer();  // RAII: frees SDL resources automatically when object is destroyed

    // Draw the grid — values mapped to a blue→green→red heat colour scale.
    // auto_scale=true  → stretches contrast to actual data min/max each frame
    // auto_scale=false → uses the explicit min_val / max_val you pass in
    void draw(const Grid<float>& grid,
              float min_val = 0.0f, float max_val = 1.0f,
              bool auto_scale = true);

    bool is_open()    const { return open_; }
    bool poll_events();   // pump OS events; returns false if window was closed

    int width()  const { return win_width_; }
    int height() const { return win_height_; }

private:
    SDL_Window*   window_;
    SDL_Renderer* renderer_;  // Drawing context
    SDL_Texture*  texture_;   // GPU texture

    // CPU-side pixel buffer should be 4 bytes... whyyyyyyyyy do I have to do this
    Uint32* pixel_buf_;

    int  win_width_, win_height_;
    bool open_;
};
