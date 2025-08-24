#pragma once

/*
Memory map:
    0x000-0x1FF - Chip 8 interpreter (contains font set in emu)
    0x050-0x0A0 - Used for the built in 4x5 pixel font set (0-F)
    0x200-0xFFF - Program ROM and work RAM
*/

#include <SDL2/SDL_events.h>
#include <array>
#include <string>
#include <unordered_map>

using byte = unsigned char;

class Chip8 {
  public:
    // 4K bytes
    std::array<byte, 4096> memory{};

    // CPU registers: The Chip 8 has 15 8-bit general purpose registers named
    // from V0 to VE. The 16th register(VF) is used for the ‘carry flag’.
    std::array<byte, 16> V{};

    // Index register I and a program counter (pc). Both can have a value from
    // 0x000 to 0xFFF(12 bits)
    unsigned short I{};
    unsigned short pc{};

    // Screen has a total of 2048 pixels, each with a state of 0 or 1
    std::array<byte, 64 * 32> gfx{};

    // Timer registers that count at 60 Hz.
    // When set above zero they will count down to zero
    byte delay_timer{};
    byte sound_timer{};

    // Screen should be update?
    bool draw_flag{false};

  private:
    // 35 opcodes total, all 2 bytes long
    // declared here for optimization purposes
    unsigned short opcode{};

    std::array<unsigned short, 16> stack{};
    // Stack pointer
    unsigned short sp{};

    // Chip 8 has a HEX based keypad (0x0-0xF)
    std::array<byte, 16> key{};

    const std::array<byte, 80> fontset = {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };

    // From keyboard to chip8's keypad
    const std::unordered_map<const SDL_KeyCode, const byte> input_mapping{
        {SDLK_1, 0x1}, {SDLK_2, 0x2}, {SDLK_3, 0x3}, //
        {SDLK_q, 0x4}, {SDLK_w, 0x5}, {SDLK_e, 0x6}, //
        {SDLK_a, 0x7}, {SDLK_s, 0x8}, {SDLK_d, 0x9}, //
        {SDLK_z, 0xA}, {SDLK_x, 0x0}, {SDLK_c, 0xB}, //
        {SDLK_4, 0xC}, {SDLK_r, 0xD}, {SDLK_f, 0xE}, {SDLK_v, 0xF},
    };

  public:
    Chip8() = default;
    Chip8(Chip8&&) = default;
    Chip8(const Chip8&) = default;
    Chip8& operator=(Chip8&&) = delete;
    Chip8& operator=(const Chip8&) = delete;
    ~Chip8() = default;

    // Initialize registers and memory
    void initialize();
    bool load(std::string program_name);
    void cycle();
    // Store key press state (Press and Release)
    bool set_keys();

  private:
    // Decode and execute opcode
    void decode(const unsigned short opcode);
};
