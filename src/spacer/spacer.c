#include "game.h"
#include <SDL3/SDL.h>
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
    float enemys_spawn_delay = 2.0f;
    struct Game game;
    init_game(&game);
    Uint64 lastTime = SDL_GetTicksNS();
    float dt;
    while (!game.quit)
    {
        // dt
        Uint64 currentTime = SDL_GetTicksNS();
        dt = (float)(currentTime - lastTime) / 1000000000.0f; // convert to sec
        lastTime = currentTime;
        if (dt > 0.2f) dt = 0.2f; // caped dt
        // handle inputs & controls
        handle_events(&game);
        handle_controls(&game, dt);
        // update variables
        if (!game_start)
        {
            enemys_spawn_delay -= dt;
            if (enemys_spawn_delay <= 0.0f)
            {
                game_start = true;
                init_enemies(&game);
            }
        }
        update_enemies(&game, dt);
        update_bullets(game.player_bullets, MAX_BULLETS, dt);
        update_bullets(game.enemy_bullets, MAX_BULLETS, dt);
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
