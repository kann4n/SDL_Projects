#include <SDL3/SDL.h>
#include "game.h"
#include <stdbool.h>
#include <stdlib.h>

int main()
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("Error: SDL_Init - %s", SDL_GetError());
        exit(EXIT_FAILURE);
    }
    if (!SDL_CreateWindowAndRenderer("Spacer", SCRN_WIDTH, SCRN_HEIGHT, 0, &window, &renderer))
    {
        SDL_Log("Error: SDL_CreateWindowAndRenderer - %s", SDL_GetError());
        SDL_Quit();
        exit(EXIT_FAILURE);
    }
    bool game_start = false;
    struct Game game;
    init_game(&game);
    Uint64 lastTime = SDL_GetTicksNS();
    float dt;
    while (!game.quit)
    {
        // dt
        Uint64 currentTime = SDL_GetTicksNS();
        dt = (float)(currentTime - lastTime) / 1000000000.0f;
        lastTime = currentTime;
        // handle inputs & controls
        handle_events(&game);
        handle_controls(&game, dt);
        // update variables
        update_bullets(game.player_bullets, MAX_BULLETS, dt);
        update_bullets(game.enemy_bullets, MAX_BULLETS, dt);
        if (!game_start && currentTime > 2000000000) // 2 sec
        {
            game_start = true;
            init_enemies(&game);
        }
        if (game_start)
            update_enemies(&game, dt);        
        // clear screen
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        // draw screen
        draw_game(renderer, &game);
        // render screen
        SDL_RenderPresent(renderer);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
