#include "chip8.h"
#include "stack.h"
#include <string.h>

#define NN(o) (o & 0x00ff)
#define NNN(o) (o & 0x0fff)

void decimalToBinary(uint8_t num, uint8_t binary_arr[]);
void swap(uint8_t *a, uint8_t *b);


bool chip8_init(Chip8 *data){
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
    int counter = 0x50 ;
    for(int i=0; i<80;i++){
        data->mem[counter++] = font[i];
    }

    // data->frameBuffer[0+EMU_WIDTH*0] = 0xff0000ff;

    return true;
}

bool chip8_load_rom(Chip8 *data, char *path){
    FILE *Fptr = fopen(path, "rb");
    int ch;
    data->pC = PROGRAM_START;
    uint16_t p_end = data->pC;

    if (Fptr == NULL){
        fprintf(stderr, "FILE not found");
        return false;
    }

    while((ch = fgetc(Fptr)) != EOF){
        data->mem[p_end++] = ch;
    }

    for(int i=0;i<8;i++){
        printf("%X ", data->mem[0x250+i]);
    }
    fclose(Fptr);
    return true;
}

void chip8_emulate_cycle(Chip8 *data){
    static int cycle = 1;
    printf("\n-- cycle %d PC:%X --\n", cycle++, data->pC);
    uint16_t opcode = (data->mem[data->pC] << 8) | (data->mem[data->pC + 1]);
    uint16_t nibble[4] = {0};

    //Mask out the individuals nibbles
    nibble[0] = opcode & 0xF000;
    nibble[1] = (opcode & 0x0F00) >> 8;
    nibble[2] = (opcode & 0x00F0) >> 4;
    nibble[3] = opcode & 0x000F;
    data->pC += 2;

    if (opcode == 0x00e0){
        memset(data->frameBuffer, 0, sizeof(data->frameBuffer) / sizeof(data->frameBuffer[0]));
    }
    switch (opcode & 0xF000){
        case 0x0000:
            switch(nibble[3])
            {
                case 0x0000:
                    memset(data->frameBuffer, 0, sizeof(data->frameBuffer));
                    break;

                case 0x000e:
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
                    break;

                case 2:
                    data->registers[nibble[1]] &= data->registers[nibble[2]];
                    break;

                case 3:
                    data->registers[nibble[1]] ^= data->registers[nibble[2]];
                    break;

                case 4:
                    data->registers[nibble[1]] += data->registers[nibble[2]];
                    break;

                case 5:
                    data->registers[nibble[1]] -= data->registers[nibble[2]];
                    break;

                case 6:

                    data->registers[nibble[1]] >>= 1;
                    break;

                case 7:
                    data->registers[nibble[1]] = data->registers[nibble[2]] - data->registers[nibble[1]] ;
                    break;

                case 0xe:
                    data->registers[nibble[1]] <<= 1;
                    break;
            }
            break;

        case 0xa000:
            // This sets the index register I to the value NNN.
            data->index_register = NNN(opcode);
            break;

        case 0xe000:
            //Skip if key
            switch (nibble[2]){
                case 9:
                    //EX9E
                    //skip one instruction if the key corresponding to the value in VX is pressed.
                    if (data->keypad[data->registers[nibble[1]]]){
                        data->pC += 2;
                    }
                    break;
                case 0xa:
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
                        if (data->keypad[i]){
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
                    break;
                case 0x0065:
                    //FX65
                    //Read registers v0 through vx from memory starting at I
                    for (uint8_t i=0;i <= nibble[1];i++)
                    {
                        data->registers[i] = data->mem[data->index_register + i];
                    }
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
            printf("\nsprite_len = 0x%x , %d\n", nibble[3], nibble[3]);
            x %= EMU_WIDTH;
            y %= EMU_HEIGHT;
            data->registers[0xF] = 0;

            for (uint8_t row=0; row < sprite_len; row++){
                uint8_t byte_data = data->mem[data->index_register + row];
                printf("byte = %x\n", byte_data);
                y++;

                for (uint8_t col=0; col < 8; col++){
                    int frameIndex = x + col + y*EMU_WIDTH;
                    uint8_t pixel = (byte_data & (0x80>>col)) >> (7 - col);
                    printf("\ni = %d x:%d y:%d\n", x + col + y*EMU_WIDTH, x, y);
                    data->frameBuffer[frameIndex] ^= pixel * 0xffffffff;
                    if (data->frameBuffer[frameIndex] & pixel){
                        data->registers[0xF] = 1;
                    }

                }
            }

          break;

        default:
            break;
    }

    if (data->delay_timer > 0)
    {
        data->delay_timer--;
    }
    if (data->sound_timer > 0)
    {
        data->sound_timer--;
    }


    for (int i=0; i<16;i++){
        printf("reg[%x] = %d\n", i, data->registers[i]);
    }
    printf("index register = %x, %d", data->index_register, data->index_register);


}

void decimalToBinary(uint8_t num, uint8_t binary_arr[]){
    int i = 0;
    uint8_t remainder = 0;
    uint8_t divisor = 2;
    int left, right;

    while (num > 0){
        remainder = num % divisor;
        num = num / divisor;
        binary_arr[i] = remainder;
        i++;
    }
    left = 0;
    right = 8 - 1;
    while(left < right){
        swap(&binary_arr[left], &binary_arr[right]);
        left++;
        right--;
    }
}

void swap(uint8_t *a, uint8_t *b){
    uint8_t temp = *a;
    *a = *b;
    *b = temp;
}
