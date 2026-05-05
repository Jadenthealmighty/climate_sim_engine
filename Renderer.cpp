#include "Renderer.h"
#include <stdexcept>
#include <algorithm> 


Renderer::Renderer(int win_width, int win_height, const std::string& title)
    : win_width_(win_width), win_height_(win_height), open_(true)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());

    window_ = SDL_CreateWindow(
        title.c_str(),
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        win_width_, win_height_,
        SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window_)
        throw std::runtime_error(std::string("SDL_CreateWindow failed: ") + SDL_GetError());

    renderer_ = SDL_CreateRenderer(window_, -1,
                    SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_)
        throw std::runtime_error(std::string("SDL_CreateRenderer failed: ") + SDL_GetError());

    texture_ = SDL_CreateTexture(
        renderer_,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        win_width_, win_height_
    );
    if (!texture_)
        throw std::runtime_error(std::string("SDL_CreateTexture failed: ") + SDL_GetError());

    pixel_buf_ = new Uint32[win_width_ * win_height_]();
    //                                                  ^^ () zero-initialises
}


Renderer::~Renderer() {
    delete[] pixel_buf_;           // free the CPU buffer
    SDL_DestroyTexture(texture_);
    SDL_DestroyRenderer(renderer_);
    SDL_DestroyWindow(window_);
    SDL_Quit();
}


void Renderer::draw(const Grid<float>& grid,
                    float min_val, float max_val,
                    bool auto_scale)
{
    if (!open_) return;

    if (auto_scale) {
        min_val = grid.min_value();
        max_val = grid.max_value();
    }
    float range = (max_val - min_val);
    if (range == 0.0f) range = 1.0f;

    int grid_rows = grid.rows();
    int grid_cols = grid.cols();

    float cell_w = (float)win_width_  / grid_cols;
    float cell_h = (float)win_height_ / grid_rows;

    for (int gr = 0; gr < grid_rows; ++gr) {
        for (int gc_idx = 0; gc_idx < grid_cols; ++gc_idx) {
            float t = (grid(gr, gc_idx) - min_val) / range;
            t = std::max(0.0f, std::min(1.0f, t));

            Uint8 R, G, B;
            if (t < 0.5f) {
                float s = t * 2.0f;
                R = 0;
                G = (Uint8)(s * 255);
                B = (Uint8)((1.0f - s) * 255);
            } else {
                float s = (t - 0.5f) * 2.0f;
                R = (Uint8)(s * 255);
                G = (Uint8)((1.0f - s) * 255);
                B = 0;
            }

            Uint32 pixel = (0xFF << 24) | (R << 16) | (G << 8) | B;

            int px0 = (int)(gc_idx * cell_w),  px1 = (int)((gc_idx + 1) * cell_w);
            int py0 = (int)(gr     * cell_h),  py1 = (int)((gr     + 1) * cell_h);

            for (int py = py0; py < py1; ++py)
                for (int px = px0; px < px1; ++px)
                    pixel_buf_[py * win_width_ + px] = pixel;
        }
    }

    SDL_UpdateTexture(texture_, nullptr, pixel_buf_, win_width_ * sizeof(Uint32));
    SDL_RenderClear(renderer_);
    SDL_RenderCopy(renderer_, texture_, nullptr, nullptr);
    SDL_RenderPresent(renderer_); 
}

// ── poll_events() ──────────────────────────────────────────────────────────────
bool Renderer::poll_events() {
    if (!open_) return false;

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            open_ = false;
            return false;
        }
        if (event.type == SDL_KEYDOWN &&
            event.key.keysym.sym == SDLK_ESCAPE) {
            open_ = false;
            return false;
        }
    }
    return true;
}
