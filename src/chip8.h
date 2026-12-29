#ifndef CHIP8_H
#define CHIP8_H 1

#include "stack.h"
#include <stdbool.h>
#include <stdint.h>

#define MEMSIZE 4096
#define PROGRAM_START 0x200
#define FONT_START 0x50
#define EMU_WIDTH 64
#define EMU_HEIGHT 32


typedef struct {
    uint8_t mem[MEMSIZE];
    uint8_t registers[16];
    uint8_t delay_timer;
    uint8_t sound_timer;
    uint8_t keypad[16];
    uint8_t prev_keypad[16];
    uint16_t index_register;
    uint16_t pC;
    uint32_t frameBuffer[EMU_WIDTH * EMU_HEIGHT];
    Stack *stack;

} Chip8;

bool chip8_init(Chip8 *data);
bool chip8_load_rom(Chip8 *data, const char *path);
void chip8_emulate_cycle(Chip8 *data);
void chip8_cleanup(Chip8 *data);

char *get_filename(const char *path);
char *get_extention(const char *path);

#endif
