#include "Chip8.h"
#include "SDL2/SDL.h"
#include <SDL2/SDL_pixels.h>
#include <cmath>
#include <iostream>

#define WINDOW_WIDTH 64
#define WINDOW_HEIGHT 32

SDL_Window* window;
SDL_Renderer* renderer;

constexpr int SCREEN_FPS = 60;
// In ms
constexpr int SCREEN_TICKS_PER_FRAME = 1000 / SCREEN_FPS;

int screen_modifier{10};
int screen_width{WINDOW_WIDTH * screen_modifier};
int screen_height{WINDOW_HEIGHT * screen_modifier};

#ifndef ROOT_PATH
#error "ROOT_PATH undeclared. Must be set when building."
#define ROOT_PATH "./"
#endif

// TODO: Too slow or too fast

// False if fail
bool init_gfx() {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError()
                  << std::endl;
        goto cleanup;
    }

    std::cout << ROOT_PATH << '\n';

    // Create a window
    window = SDL_CreateWindow("Chip8 emu", SDL_WINDOWPOS_UNDEFINED,
                              SDL_WINDOWPOS_UNDEFINED, screen_width,
                              screen_height, SDL_WINDOW_SHOWN);

    if (!window) {
        std::cerr << "Window could not be created! SDL_Error: "
                  << SDL_GetError() << std::endl;
        goto cleanup;
    }

    // Create a renderer
    renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    /*window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);*/
    if (!renderer) {
        std::cerr << "Renderer could not be created! SDL_Error: "
                  << SDL_GetError() << std::endl;
        goto cleanup;
    }

    return true;

cleanup:
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return false;
};

void draw_graphics(const Chip8 chip8) {
    SDL_Color color{255, 255, 255, 255};

    // Clear screen
    SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
    SDL_RenderClear(renderer);

    float rec_w = static_cast<float>(screen_width) / WINDOW_WIDTH;   // Width
    float rec_h = static_cast<float>(screen_height) / WINDOW_HEIGHT; // Height

    int y = 0;
    for (int i = 0; i < chip8.gfx.size(); i++) {
        chip8.gfx[i] == 0 ? color = {0, 0, 0, 255}
                          : color = {255, 255, 255, 255};

        if (i % 64 == 0 && i > 0)
            y++;

        SDL_FRect square{.x = std::fmod((i * rec_w),
                                        static_cast<float>(WINDOW_WIDTH *
                                                           screen_modifier)), //
                         .y = y * rec_h,                                      //
                         .w = rec_w,
                         .h = rec_h};

        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

        // Draw the square
        SDL_RenderFillRectF(renderer, &square);
    }

    SDL_RenderPresent(renderer);
}

int main(int argc, char** argv) {
    // Init
    {
        if (!init_gfx())
            return 1;
    }

    Chip8 chip8{};
    std::cout << "Starting..." << '\n';

    // TODO: Setup render system and register input callbacks

    // Initialize the Chip8 system and load game into memory
    chip8.initialize();

    std::string game_name{argc < 2 ? "pong" : argv[1]};
    if (!chip8.load(game_name))
        goto cleanup;

    // Emulation loop
    while (true) {
        // Event handler
        SDL_Event e;

        // Handle events on queue
        while (SDL_PollEvent(&e) != 0) {
            // User requests quit
            if (e.type == SDL_QUIT) {
                goto cleanup;
            }
        }

        // One cycle
        chip8.cycle();

        //  If draw flag is set, update the screen
        if (chip8.draw_flag) {
            draw_graphics(chip8);
            // Processed frame
            chip8.draw_flag = false;
        }

        // Store key press state (Press and Release)
        if (!chip8.set_keys())
            break;
    }

cleanup:
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
