#include "chip8.h"
#include "stack.h"
#include <stdio.h>
#include <string.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_Log.h>

#define NN(o) (o & 0x00ff)
#define NNN(o) (o & 0x0fff)


bool chip8_init(Chip8 *data){

    memset(data->mem, 0, sizeof(data->mem));
    memset(data->registers, 0, sizeof(data->registers));
    memset(data->keypad, 0, sizeof(data->keypad));
    memset(data->prev_keypad, 0, sizeof(data->keypad));
    memset(data->frameBuffer, 0, sizeof(data->frameBuffer));

    data->delay_timer = 0;
    data->sound_timer = 0;
    data->pC = PROGRAM_START;

    if (data->stack)
    {
        destroy_stack(data->stack);
    }
    data->stack = create_stack(128);

    uint8_t font[80] = 
        {
                0xF0, 0x90, 0x90, 0x90, 0xF0,
                0x20, 0x60, 0x20, 0x20, 0x70,
                0xF0, 0x10, 0xF0, 0x80, 0xF0,
                0xF0, 0x10, 0xF0, 0x10, 0xF0,
                0x90, 0x90, 0xF0, 0x10, 0x10,
                0xF0, 0x80, 0xF0, 0x10, 0xF0,
                0xF0, 0x80, 0xF0, 0x90, 0xF0,
                0xF0, 0x10, 0x20, 0x40, 0x40,
                0xF0, 0x90, 0xF0, 0x90, 0xF0,
                0xF0, 0x90, 0xF0, 0x10, 0xF0,
                0xF0, 0x90, 0xF0, 0x90, 0x90,
                0xE0, 0x90, 0xE0, 0x90, 0xE0,
                0xF0, 0x80, 0x80, 0x80, 0xF0,
                0xE0, 0x90, 0x90, 0x90, 0xE0,
                0xF0, 0x80, 0xF0, 0x80, 0xF0,
                0xF0, 0x80, 0xF0, 0x80, 0x80
        };

    //load font into memory
    for(int i=0; i<80;i++){
        data->mem[FONT_START + i] = font[i];
    }

    return true;
}

bool chip8_load_rom(Chip8 *data, const char *path){
    size_t rom_size;
    uint8_t *rom_data = (uint8_t*)SDL_LoadFile(path, &rom_size);

    if (rom_data == NULL)
    {
        SDL_Log("error opening file: %s", SDL_GetError());
        return false;
    }

    if (strcmp(get_extention(path), "ch8"))
    {
        return false;
    }

    SDL_Log("ROM '%s' %llu Bytes Loaded. \n",get_filename(path),  rom_size);

    chip8_init(data);

    for (int i=0; (size_t)i < rom_size; i++)
    {
        data->mem[PROGRAM_START+i] = *(rom_data + i);
    }

    SDL_free(rom_data);
    return true;
}

void chip8_cleanup(Chip8 *data)
{
    destroy_stack(data->stack);
}

void chip8_emulate_cycle(Chip8 *data){
    static int cycle = 1;
    uint16_t opcode = (data->mem[data->pC] << 8) | (data->mem[data->pC + 1]);
    uint16_t nibble[4] = {0};

    //Mask out the individuals nibbles
    nibble[0] = opcode & 0xF000;
    nibble[1] = (opcode & 0x0F00) >> 8;
    nibble[2] = (opcode & 0x00F0) >> 4;
    nibble[3] = opcode & 0x000F;
    data->pC += 2;

    switch (opcode & 0xF000){
        case 0x0000:
            switch(NN(opcode))
            {
                case 0x00E0:
                    memset(data->frameBuffer, 0, sizeof(data->frameBuffer));
                    break;

                case 0x00EE:
                    pop(data->stack, &data->pC);
                    break;
            }
            break;

        case 0x1000:
            // set pC to NNN 12 bit addresss
            data->pC = NNN(opcode);
            break;

        case 0x2000:
            //2NNN
            // call subroutine at nnn.
            push(data->stack, data->pC);
            data->pC = NNN(opcode);
            break;

        case 0xB000:
            data->pC = NNN(opcode) + data->registers[0];
            break;

        case 0xC000:
            //CXNN
            //This instruction generates a random number, binary ANDs it with the value NN
            data->registers[nibble[1]] = SDL_rand_bits() & NN(opcode);
            break;

        case 0x3000:
            //3xnn
            //if vx == nn skip
            if ( data->registers[nibble[1]] == NN(opcode)){
                data->pC += 2;
            }
            break;

        case 0x4000:
            //4xnn
            //if vx != nn skip
            if ( data->registers[nibble[1]] != NN(opcode)){
                data->pC += 2;
            }
            break;

        case 0x5000:
            //5xy0
            //if vx == vy skip
            if ( data->registers[nibble[1]] == data->registers[nibble[2]]){
                data->pC += 2;
            }
            break;

        case 0x6000:
            //6XNN
            // Simply set the register VX to the value NN.
            data->registers[nibble[1]] = NN(opcode);
            break;

        case 0x7000:
            // Add the value NN to VX.
            data->registers[nibble[1]] += NN(opcode);
            break;

        case 0x8000:
            //8xy0
            switch (nibble[3]){
                case 0:
                    data->registers[nibble[1]] = data->registers[nibble[2]];
                    break;

                case 1:
                    data->registers[nibble[1]] |= data->registers[nibble[2]];
                    data->registers[0xf] = 0;
                    break;

                case 2:
                    data->registers[nibble[1]] &= data->registers[nibble[2]];
                    data->registers[0xf] = 0;
                    break;

                case 3:
                    data->registers[nibble[1]] ^= data->registers[nibble[2]];
                    data->registers[0xf] = 0;
                    break;

                case 4:
                    if ((data->registers[nibble[1]] + data->registers[nibble[2]]) > 255)
                    {
                        data->registers[0xf] = 1;
                    } else {
                        data->registers[0xf] = 0;
                    }

                    data->registers[nibble[1]] += data->registers[nibble[2]];
                    break;

                case 5:
                    if (data->registers[nibble[1]] < data->registers[nibble[2]])
                    {
                        data->registers[0xf] = 0;
                    } else {
                        data->registers[0xf] = 1;
                    }

                    data->registers[nibble[1]] -= data->registers[nibble[2]];
                    break;

                case 6:
                    // 0x01
                    data->registers[nibble[1]] = data->registers[nibble[2]];
                    data->registers[nibble[1]] >>= 1;
                    data->registers[0xf] = data->registers[nibble[2]] & 0x01u;
                    break;

                case 7:
                    if (data->registers[nibble[1]] > data->registers[nibble[2]])
                    {
                        data->registers[0xf] = 0;
                    } else {
                        data->registers[0xf] = 1;
                    }

                    data->registers[nibble[1]] = data->registers[nibble[2]] - data->registers[nibble[1]] ;
                    break;

                case 0xe:
                    data->registers[nibble[1]] = data->registers[nibble[2]];
                    data->registers[nibble[1]] <<= 1;
                    data->registers[0xf] = (data->registers[nibble[2]] & 0x80u) >> 7;
                    break;
            }
            break;

        case 0x9000:
            //9XY0
            //skip next opcode if vx != vy.
            if (data->registers[nibble[1]] != data->registers[nibble[2]])
            {
                data->pC += 2;
            }
            break;

        case 0xa000:
            // This sets the index register I to the value NNN.
            data->index_register = NNN(opcode);
            break;

        case 0xe000:
            //Skip if key
            switch (NN(opcode)){
                case 0x009E:
                    //EX9E
                    //skip one instruction if the key corresponding to the value in VX is pressed.
                    if (data->keypad[data->registers[nibble[1]]]){
                        data->pC += 2;
                    }
                    break;
                case 0x00A1:
                    //EXA1
                    //skips if the key corresponding to the value in VX is not pressed.
                    if (!data->keypad[data->registers[nibble[1]]]){
                        data->pC += 2;
                    }
                    break;
                }
            break;

        case 0xf000:
            switch(NN(opcode))
            {
                case 0x0007:
                    //FX07
                    //Set Vx = delay timer value.
                    data->registers[nibble[1]] = data->delay_timer;
                    break;
                case 0x000A:
                    //FX0A
                    //Wait for a key press, store the value of the key in Vx.
                    data->pC -= 2;
                    for(uint8_t i=0;i<16;i++)
                    {
                        if (!data->keypad[i] && data->prev_keypad[i]){
                            data->registers[nibble[1]] = i;
                            data->pC += 2;
                        }
                    }
                    break;
                case 0x0015:
                    //FX15
                    data->delay_timer = data->registers[nibble[1]];
                case 0x0018:
                    //FX18
                    //Set sound timer = Vx.
                    data->sound_timer = data->registers[nibble[1]];
                    break;
                case 0x001e:
                    //FX1E
                    //Set I = I + Vx.
                    data->index_register += data->registers[nibble[1]];
                    break;
                case 0x0029:
                    //FX29
                    //Set I = location of sprite for digit Vx.
                    uint8_t character_order = data->registers[nibble[1]] & 0x0F;

                    if (data->mem[FONT_START + character_order*5])
                    {
                        data->index_register = FONT_START + character_order*5;
                    }
                    break;
                case 0x0033:
                    //FX33
                    //Store BCD representation of Vx in memory locations I, I+1, and I+2
                    uint8_t vx = data->registers[nibble[1]];
                    for(int i=2; i>=0;i--)
                    {
                        data->mem[data->index_register + i] = vx % 10;
                        vx /= 10;
                    }
                    break;
                case 0x0055:
                    //FX55
                    //Store registers v0 through vx in memory starting at I
                    for (uint8_t i=0;i <= nibble[1];i++)
                    {
                       data->mem[data->index_register + i] = data->registers[i];
                    }
                    data->index_register += nibble[1] + 1;
                    break;
                case 0x0065:
                    //FX65
                    //Read registers v0 through vx from memory starting at I
                    for (uint8_t i=0;i <= nibble[1];i++)
                    {
                        data->registers[i] = data->mem[data->index_register + i];
                    }
                    data->index_register += nibble[1] + 1;
                    break;
            }
            break;

        case 0xd000:
            // DXYN
            // the drawing instruction
            // the index register holds an 8 bit sprite thats drawn horizantly
            // drawn by treating 0 bits as transparent, and all the 1 bits will “flip”

            uint8_t x = data->registers[nibble[1]];
            uint8_t y = data->registers[nibble[2]];
            uint8_t sprite_len = nibble[3];
            x %= EMU_WIDTH;
            y %= EMU_HEIGHT;
            data->registers[0xF] = 0;

            for (uint8_t row=0; row < sprite_len; row++)
            {
                uint8_t byte_data = data->mem[data->index_register + row];
                y %= EMU_HEIGHT;

                for (uint8_t col=0; col < 8; col++)
                {
                    int frameIndex = x + col + y*EMU_WIDTH;
                    uint8_t pixel = (byte_data & (0x80>>col)) >> (7 - col);
                    if (data->frameBuffer[frameIndex] & pixel)
                    {
                        data->registers[0xF] = 1;
                    }
                    data->frameBuffer[frameIndex] ^= pixel * 0xffffffff;

                }
                y++;
            }

          break;

        default:
            break;
    }

}

char *get_filename(const char *path)
{
    char *fwd = strrchr(path, '/');
    char *bwd = strrchr(path, '\\');

    path = (fwd) ? ++fwd : ++bwd;

    return path;
}

char *get_extention(const char *path)
{
    char *ext = strrchr(path, '.');
    path = (ext) ? ++ext : path;

    return path;
}

