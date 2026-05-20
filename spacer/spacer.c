#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdlib.h>

#define SCRN_WIDTH 800
#define SCRN_HEIGHT 600
#define MAX_ENEMYS 64
#define MAX_BULLETS 256

SDL_Window *window;
SDL_Renderer *renderer;

// simple helping typdefs
typedef struct
{
    float x, y;
} Vector;

typedef struct
{
    float w, h;
} Size;

// structs for game data
struct Bullet
{
    Vector pos;
    Vector dir;
    Size size;
    bool is_active;
};

struct Sprite
{
    bool show_hitbox;
    bool hide_texture;
    bool is_dead;
    int health;
    Vector pos;
    Size size;
};

struct Game
{
    bool quit;
    bool mute;
    struct Sprite player;
    struct Sprite enemys[MAX_ENEMYS];
    struct Bullet player_bullets[MAX_BULLETS];
    struct Bullet enemy_bullets[MAX_BULLETS];
};

// functions
void init_game(struct Game *game)
{
    // sets quit, mute, and every inside items to 0
    SDL_memset(game, 0, sizeof(struct Game));
    // init player
    game->player.health = 100;
    game->player.pos = (Vector){20, SCRN_HEIGHT / 2.0f};
    game->player.size = (Size){30, 30};
    game->player.is_dead = false;
    // init enemys
    for (int i = 0; i < MAX_ENEMYS; i++)
    {
        float randX = SDL_randf();
        float randY = SDL_randf();
        float enemy_offsetX = 2.0f;
        game->enemys[i].is_dead = true;
        game->enemys[i].health = 10;
        game->enemys[i].pos.x = SCRN_WIDTH + randX * enemy_offsetX * SCRN_WIDTH;
        game->enemys[i].pos.y = randY * SCRN_HEIGHT;
        game->enemys[i].size = (Size){10, 10};
    }
    // init bullets to not active
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        game->player_bullets[i].is_active = false;
        game->enemy_bullets[i].is_active = false;
    }
}

int main()
{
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

    struct Game game;
    init_game(&game);
    while (!game.quit)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                game.quit = true;
                break;
            }
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        SDL_RenderPresent(renderer);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
