#include "Chip8.h"
#include <SDL2/SDL_events.h>
#include <climits>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>

void Chip8::initialize() {
    // Program counter starts at 0x200
    pc = 0x200;
    opcode = 0x0;
    I = 0x0;
    sp = 0;

    {
        // Clear display
        gfx.fill(0);

        // Clear stack
        stack.fill(0);

        // Clear registers V0-VF
        V.fill(0);

        // Clear memory
        memory.fill(0);

        // Clear keys
        key.fill(0);
    }

    // Load fontset
    for (byte i = 0x000; i < 80; ++i)
        memory[i] = fontset[i];

    // Reset timers
    delay_timer = 0;
    sound_timer = 0;

    // Clear screen once
    draw_flag = true;
}

void Chip8::cycle() {
    /* Fetch Opcode
     *
     * Each is 2 bytes long, but each memory address only has one, so it has to
     * be divided between 2 address, then merged.
     *
     * Ex: 0xA2 and 0xF0
     * 0xA2 << 8 => 0xA200 | 0xFO = 0xA2F0
     */
    opcode = memory[pc] << 8 | memory[pc + 1];

    this->decode(opcode);

    // Update timers
    if (delay_timer > 0)
        delay_timer--;

    if (sound_timer > 0) {
        if (sound_timer == 1)
            printf("BEEP!\n");
        sound_timer--;
    }
}

bool Chip8::load(std::string program_name) {
    // Load the program into the memory and start
    // filling the memory at location: 0x200 == 512.
    const std::string root_path{ROOT_PATH};
    const std::string filepath{root_path + "/assets/roms/" + program_name +
                               ".rom"};
    std::ifstream rom(filepath, std::ios_base::in | std::ios_base::binary);
    if (!rom) {
        // Print an error and exit
        std::cerr << "Uh oh, " << filepath
                  << " could not be opened for writing!\n";
        return false;
    }

    std::uintmax_t filesize = std::filesystem::file_size(filepath);

    byte* b = &memory[0x200];
    rom.read(reinterpret_cast<char*>(b), filesize);

    return true;
}

void Chip8::decode(const unsigned short opcode) {
    /*
      See https://en.wikipedia.org/wiki/CHIP-8#Opcode_table

        NNN: address
        NN: 8-bit constant
        N: 4-bit constant
        X and Y: 4-bit register identifier
        PC : Program Counter
        I : 12bit register (For memory address) (Similar to void pointer);
        VN: One of the 16 available variables. N may be 0 to F (hexadecimal);
      */

    const unsigned short address{static_cast<unsigned short>(opcode & 0x0FFF)};
    const byte NN{static_cast<byte>(opcode & 0x00FF)};
    const byte N{static_cast<byte>(opcode & 0x000F)};
    const byte X{static_cast<byte>((opcode & 0x0F00) >> 8)};
    const byte Y{static_cast<byte>((opcode & 0x00F0) >> 4)};

    // First 4 bits
    switch (opcode & 0xF000) {
    // Execute Opcode
    case 0x0000: {
        // Last 4 bits
        switch (opcode & 0x000F) {
            // 0x00E0 - Clears the screen
        case 0x0000: {
            gfx.fill(0);
            draw_flag = true;
            pc += 2;
        } break;

            // 0x00EE - Returns from a subroutine
        case 0x000E: {
            sp--;
            pc = stack[sp];
            pc += 2;
        } break;

        default:
            std::cout << "Unknown opcode: 0x" << opcode << '\n';
        }

    } break;

        // 1NNN - Jumps to address NNN
    case 0x1000: {
        pc = address;
    } break;

        // 2NNN - Calls subroutine at NNN
    case 0x2000: {
        /*unsigned short address{static_cast<unsigned short>(opcode &
         * 0x0FFF)};*/
        stack[sp++] = pc;

        pc = address;
    } break;

        // 3XNN - Skips the next instruction if VX equals NN (usually the next
        // instruction is a jump to skip a code block)
    case 0x3000: {
        /*byte x{static_cast<byte>((opcode & 0x0F00) >> 8)};*/
        /*byte constant{static_cast<byte>(opcode & 0x00FF)};*/

        if (V[X] == NN)
            pc += 4;
        else
            pc += 2;
    } break;

        // 4XNN - Skips the next instruction if VX does not equal NN (usually
        // the next instruction is a jump to skip a code block)
    case 0x4000: {
        if (V[X] != NN)
            pc += 4;
        else
            pc += 2;
    } break;

        // 5XY0 - Skips the next instruction if VX equals VY (usually the next
        // instruction is a jump to skip a code block)
    case 0x5000: {
        if (V[X] == V[Y])
            pc += 4;
        else
            pc += 2;
    } break;

        // 6XNN - Sets VX to NN
    case 0x6000: {
        V[X] = NN;
        pc += 2;
    } break;

        // 7XNN - Adds NN to VX (carry flag is not changed)
    case 0x7000: {
        V[X] += NN;
        pc += 2;
    } break;

    case 0x8000: {
        switch (opcode & 0x000F) {
            // 8XY0 - Sets VX to the value of VY
        case 0x0000: {
            V[X] = V[Y];
            pc += 2;
        } break;

            // 8XY1 - Sets VX to (VX OR VY). (bitwise OR operation)
        case 0x0001: {
            V[X] |= V[Y];
            pc += 2;
        } break;

            // 8XY2 - Sets VX to (VX AND VY). (bitwise AND operation)
        case 0x0002: {
            V[X] &= V[Y];
            pc += 2;
        } break;

            // 8XY3 - Sets VX to (VX XOR VY)
        case 0x0003: {
            V[X] ^= V[Y];
            pc += 2;
        } break;

            // 8XY4 - Adds VY to VX. VF is set to 1 when there's an overflow,
            // and to 0 when there is not
        case 0x0004: {
            V[0xF] = V[X] + V[Y] > UCHAR_MAX ? 1 : 0;
            V[X] += V[Y];
            pc += 2;
        } break;

            // 8XY5 - VY is subtracted from VX. VF is set to 0 when there's an
            // underflow, and 1 when there is not. (i.e. VF set to 1 if VX >= VY
            // and 0 if not)
        case 0x0005: {
            V[0xF] = V[X] >= V[Y] ? 1 : 0;
            V[X] -= V[Y];
            pc += 2;
        } break;

            // 8XY6 - Shifts VX to the right by 1, then stores the least
            // significant bit of VX prior to the shift into VF
        case 0x0006: {
            // LSB
            V[0xF] = V[X] & 1;
            V[X] >>= 1;
            pc += 2;
        } break;

            // 8XY7 - Sets VX to VY minus VX. VF is set to 0 when there's an
            // underflow, and 1 when there is not. (i.e. VF set to 1 if VY >=
            // VX)
        case 0x0007: {
            V[0xF] = V[Y] >= V[X] ? 1 : 0;
            V[X] = V[Y] - V[X];
            pc += 2;
        } break;

            // 8XYE - Shifts VX to the left by 1, then sets VF to 1 if the most
            // significant bit of VX prior to that shift was set, or to 0 if it
            // was unset
        case 0x000E: {
            /*V[0xF] = V[X] & 0xF0 & 1000;*/
            // MSB
            // 7 = (sizeof(V[X]) in bits - 1)
            V[0xF] = V[X] >> 7;
            V[X] <<= 1;
            pc += 2;
        } break;

        default:
            std::cout << "Unknown opcode: 0x" << opcode << '\n';
        }
    } break;

        // 9XY0 - Skips the next instruction if VX does not equal VY. (Usually
        // the next instruction is a jump to skip a code block)
    case 0x9000: {
        if (V[X] != V[Y])
            pc += 4;
        else
            pc += 2;
    } break;

        // ANNN - Sets I to the address NNN
    case 0xA000: {
        I = address;
        pc += 2;
    } break;

        // BNNN - Jumps to the address NNN plus V0
    case 0xB000: {
        pc = address + V[0];
    } break;

        // CXNN - Sets VX to the result of a bitwise AND operation on a random
        // number (Typically: 0 to 255) and NN
    case 0xC000: {
        std::random_device dev;
        std::mt19937 rng(dev());
        // Range [0, 255]
        std::uniform_int_distribution<std::mt19937::result_type> dist(0, 255);

        V[X] = dist(rng) & NN;
        pc += 2;
    } break;

        /*
            DXYN - Draws a sprite at coordinate (VX, VY) that has a width of 8
            pixels and a height of N pixels. Each row of 8 pixels is read as
            bit-coded starting from memory location I; I value does not change
            after the execution of this instruction. As described above, VF is
            set to 1 if any screen pixels are flipped from set to unset when the
            sprite is drawn, and to 0 if that does not happen
        */
    case 0xD000: {
        const int x{V[X]};
        const int y{V[Y]};
        constexpr int w{8};
        const int h{N};

        /*memory[I] = 0b1100'0011;*/
        /*memory[I + 1] = 0b0011'1100;*/

        V[0xF] = 0;
        for (int row = 0; row < h; row++) {
            const byte sprite_row{memory[I + row]};
            for (int col = 0; col < w; col++) {
                // memory[I] = 8bit sprite
                const byte pixel{
                    static_cast<byte>((sprite_row >> (w - (col + 1))) & 1)};

                if (pixel) {
                    const bool collision{
                        static_cast<bool>(gfx[(x + col) + (y + row) * 64])};
                    V[0xF] = collision ? 1 : 0;

                    // Toggle pixel
                    /*gfx[(x + col) * 64 + (y + row)] = pixel;*/
                    gfx[(x + col) + (y + row) * 64] ^= 1;
                }
            }
        }

        draw_flag = true;
        pc += 2;
    } break;

    case 0xE000: {
        switch (opcode & 0x000F) {
            // EX9E - Skips the next instruction if the key stored in VX is
            // pressed (usually the next instruction is a jump to skip a code
            // block)
        case 0x000E: {
            if (key[V[X]] != 0)
                pc += 4;
            else
                pc += 2;
        } break;

            // EXA1 - Skips the next instruction if the key stored in VX is not
            // pressed (usually the next instruction is a jump to skip a code
            // block)
        case 0x0001: {
            if (key[V[X]] == 0)
                pc += 4;
            else
                pc += 2;
        } break;

        default:
            std::cout << "Unknown opcode: 0x" << opcode << '\n';
        }
    } break;

    case 0xF000: {
        switch (opcode & 0x000F) {
            // FX07 - Sets VX to the value of the delay timer
        case 0x0007: {
            V[X] = delay_timer;
            pc += 2;
        } break;

            // FX0A - A key press is awaited, and then stored in VX (blocking
            // operation, all instruction halted until next key event)
        case 0x000A: {
            bool key_press = false;

            for (int i = 0; i < 16; ++i) {
                if (key[i] != 0) {
                    V[X] = i;
                    key_press = true;
                }
            }

            // If we didn't received a keypress, skip this cycle and try again.
            if (!key_press)
                return;

            pc += 2;
        } break;

        case 0x0005: {
            switch (opcode & 0x00FF) {
                // FX15 - Sets the delay timer to VX
            case 0x0015: {
                delay_timer = V[X];
                pc += 2;
            } break;

                // FX55 - Stores from V0 to VX (including VX) in memory,
                // starting at address I. The offset from I is increased by 1
                // for each value written, but I itself is left unmodified
            case 0x0055: {
                for (int i = 0; i <= X; i++)
                    memory[I + i] = V[i];

                // On the original interpreter, when the operation is done, I =
                // I + X + 1.
                I += ((opcode & 0x0F00) >> 8) + 1;
                pc += 2;
            } break;

                // FX65 - Fills from V0 to VX (including VX) with values from
                // memory, starting at address I. The offset from I is increased
                // by 1 for each value read, but I itself is left unmodified
            case 0x0065: {
                for (int i = 0; i <= X; i++)
                    V[i] = memory[I + i];

                // On the original interpreter, when the operation is done, I =
                // I + X + 1.
                I += ((opcode & 0x0F00) >> 8) + 1;
                pc += 2;
            } break;

            default:
                std::cout << "Unknown opcode: 0x" << opcode << '\n';
            }
        } break;

            // FX18 - Sets the sound timer to VX
        case 0x0008: {
            sound_timer = V[X];
            pc += 2;
        } break;

            // FX1E - Adds VX to I. VF is not affected
        case 0x000E: {
            I += V[X];
            pc += 2;
        } break;

            // FX29 - Sets I to the location of the sprite for the character in
            // VX. Characters 0-F (in hexadecimal) are represented by a 4x5 font
        case 0x0009: {
            // 0x050 - starting point of fontset location
            // character is 4 pixels wide and 5 pixel high
            /*BUG: I = memory[0x050 + V[X] * 5];*/
            I = V[X] * 0x5;
            pc += 2;
        } break;

            // FX33 - Stores the binary-coded decimal representation of VX, with
            // the hundreds digit in memory at location in I, the tens digit at
            // location I+1, and the ones digit at location I+2
        case 0x0003: {
            memory[I] = V[X] / 100;
            memory[I + 1] = (V[X] / 10) % 10;
            memory[I + 2] = V[X] % 10;

            pc += 2;
        } break;

        default:
            std::cout << "Unknown opcode: 0x" << opcode << '\n';
        }
    } break;

    default:
        std::cout << "Unknown opcode: 0x" << opcode << '\n';
    }
}

bool Chip8::set_keys() {
    SDL_Event e{};

    while (SDL_PollEvent(&e) != 0) {
        if (e.type == SDL_QUIT) {
            return false;
        }

        if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
            SDL_KeyCode keycode{static_cast<SDL_KeyCode>(e.key.keysym.sym)};
            if (input_mapping.contains(keycode))
                key[input_mapping.at(keycode)] = e.type == SDL_KEYDOWN ? 1 : 0;
        }
    }

    return true;
};
