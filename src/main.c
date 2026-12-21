#include <SDL3/SDL_events.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "chip8.h"

#define FPS_INTERVAL 1000 / 60
#define PITCH EMU_WIDTH * 4

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

void quit();


int main(int argc, char *argv[]){
    Chip8 chip8 = {{0}, {0}, 0, 0,  {0}, 0, 0, {0}, NULL};
    char run_emulator = 1;
    SDL_Scancode keymap[16] = {
        SDL_SCANCODE_X,
        SDL_SCANCODE_1,
        SDL_SCANCODE_2,
        SDL_SCANCODE_3,
        SDL_SCANCODE_Q,
        SDL_SCANCODE_W,
        SDL_SCANCODE_E,
        SDL_SCANCODE_A,
        SDL_SCANCODE_S,
        SDL_SCANCODE_D,
        SDL_SCANCODE_Z,
        SDL_SCANCODE_C,
        SDL_SCANCODE_4,
        SDL_SCANCODE_R,
        SDL_SCANCODE_F,
        SDL_SCANCODE_V
    };
    SDL_Texture *pTexture;
    char run = 1;

    SDL_SetHint(SDL_HINT_LOGGING, "verbose");
    if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)){
        SDL_Log("Error initializing SDL: %s", SDL_GetError());
        return EXIT_FAILURE;
    }

    if(!SDL_CreateWindowAndRenderer("Splash", EMU_WIDTH*10, EMU_HEIGHT*10, 0, &window, &renderer)){
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return EXIT_FAILURE;
    }

    chip8_init(&chip8);

    //TODO: grab Rom Path from command line arguments
    chip8_load_rom(&chip8, "roms/octojam7title.ch8");

    pTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, EMU_WIDTH, EMU_HEIGHT);
    SDL_SetTextureScaleMode(pTexture, SDL_SCALEMODE_NEAREST);
    SDL_Log("hello world%d", 5);

    while(run)
    {
        SDL_Event event;
        while(SDL_PollEvent(&event))
        {
            switch(event.type)
            {
                case SDL_EVENT_QUIT:
                    chip8_cleanup(&chip8);
                    quit();
                    run_emulator = 0;
                    run = 0;
                    break;

                case SDL_EVENT_DROP_FILE:
                    chip8_load_rom(&chip8, event.drop.data);
                    break;

                case SDL_EVENT_KEY_DOWN:
                    if (event.key.scancode == SDL_SCANCODE_SPACE)
                    {
                        run_emulator ^= 1;
                    }
                    else if (event.key.scancode == SDL_SCANCODE_RIGHT)
                    {
                        chip8_emulate_cycle(&chip8);
                    } 
                    else if (event.key.scancode == SDL_SCANCODE_LEFT){
                        chip8.pC -= 4;
                        chip8_emulate_cycle(&chip8);
                    }
                    for (uint8_t i=0;i<16;i++)
                    {
                        if (event.key.scancode == keymap[i])
                        {
                            chip8.keypad[i] = 1;
                        }
                    }
                    break;

                case SDL_EVENT_KEY_UP:
                    for (uint8_t i=0;i<16;i++)
                    {
                        if (event.key.scancode == keymap[i])
                        {
                            chip8.keypad[i] = 0;
                        }
                    }
                    break;


            }
        }


        if (run_emulator)
        {
            for (int i=0;i < 11;i++)
            {
                chip8_emulate_cycle(&chip8);
            }
        }

        if (chip8.delay_timer > 0)
        {
            chip8.delay_timer--;
        }

        if (chip8.sound_timer > 0)
        {
            chip8.sound_timer--;
        }

       // printf("buffer: %x ", chip8.frameBuffer[48]);
        // ABGR8888
        SDL_UpdateTexture(pTexture, NULL, chip8.frameBuffer, PITCH);
        // for (int i=0;i<64*32;i++){
            // printf("%d ", chip8.frameBuffer[i]);
        // }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);

        // SDL_SetRenderDrawColor(renderer, 255, 255, 0, SDL_ALPHA_OPAQUE);
        // SDL_RenderDebugText(renderer, 100, 100, "hello world !");

        SDL_RenderTexture(renderer, pTexture, NULL, NULL);
        SDL_RenderPresent(renderer);
        SDL_Delay(FPS_INTERVAL);
    }

    return EXIT_SUCCESS;
}

void quit(){
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
}


