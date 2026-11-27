#ifndef GAME_H
#define GAME_H

#include <SDL3/SDL.h>

#define SCRN_WIDTH 800   // screen width
#define SCRN_HEIGHT 600  // screen height
#define MAX_ENEMYS 64    // max enemys
#define MAX_BULLETS 128  // must be greater than MAX_ENEMYS
#define PLYR_SPEED 300   // pixels per sec
#define BULLET_SPEED 400 // pixels per sec
#define ENEMY_SPEED 200  // pixels per sec

typedef struct
{
    float x, y;
} Vector;

typedef struct
{
    float w, h;
} Size;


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


// init game variables like size, position, and health status
void init_game(struct Game *game);

void init_enemies(struct Game *game);

void fire_bullet(struct Bullet *b, struct Sprite sprite);

void handle_events(struct Game *game);

void handle_controls(struct Game *game, float dt);

void update_bullets(struct Bullet *bullet, int bulletCount, float dt);

void update_enemies(struct Game *game, float dt);

void draw_sprite(SDL_Renderer *renderer, struct Sprite sprite);

void draw_sprites(SDL_Renderer *renderer, struct Sprite *sprites, int spriteCount);

void draw_bullets(SDL_Renderer *renderer, struct Bullet *bullet, int bulletCount);

void draw_game(SDL_Renderer *renderer, struct Game *game);

#endif