#include "game.h"
#include <SDL3/SDL_stdinc.h>

void init_game(struct Game *game)
{
    // sets quit, mute, and every inside items to 0
    SDL_memset(game, 0, sizeof(struct Game));
    // init player
    game->player.health = 100;
    game->player.pos = (Vector){20, SCRN_HEIGHT / 2.0f};
    game->player.size = (Size){30, 30};
    game->player.is_dead = false;

    // init bullets to not active
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        struct Bullet *player_b = &game->player_bullets[i];
        struct Bullet *enemy_b = &game->enemy_bullets[i];
        player_b->is_active = false;
        player_b->size = (Size){10, 5};
        player_b->dir = (Vector){1, 0};
        enemy_b->is_active = false;
        enemy_b->size = (Size){10, 3};
        enemy_b->dir = (Vector){-1, 0};
    }
}

void init_enemies(struct Game *game)
{
    float midY = SCRN_HEIGHT / 2.0f;
    for (int i = 0; i < MAX_ENEMYS; i++)
    {
        game->enemys[i].is_dead = false;
        game->enemys[i].health = 10;
        game->enemys[i].pos.x = SCRN_WIDTH + i * 100;
        game->enemys[i].pos.y = SDL_randf() * SCRN_HEIGHT;
        game->enemys[i].size = (Size){10, 10};
    }
}

void fire_bullet(struct Bullet *b, struct Sprite sprite)
{
    static int idx = 0;
    if (idx < MAX_BULLETS)
    {
        idx = (idx + 1) % MAX_BULLETS; // increment and also cycle around
        b[idx].is_active = true;
        // bullets start from right middle of sprite of bullet
        b[idx].pos.x = sprite.pos.x + sprite.size.w;
        b[idx].pos.y = sprite.pos.y + sprite.size.h / 2 - b[idx].size.h / 2;
    }
}

void handle_events(struct Game *game)
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_EVENT_QUIT)
        {
            game->quit = true;
            break;
        }
        if (event.type == SDL_EVENT_KEY_DOWN)
        {
            if (event.key.key == SDLK_ESCAPE)
            {
                game->quit = true;
                break;
            }
            if (event.key.key == SDLK_X)
            {
                fire_bullet(game->player_bullets, game->player);
            }
        }
    }
}

void handle_controls(struct Game *game, float dt)
{
    struct Sprite *sprite = &game->player;
    const bool *key_states = SDL_GetKeyboardState(NULL);
    // handle movement
    // handles y movements
    if (key_states[SDL_SCANCODE_W] || key_states[SDL_SCANCODE_UP])
        sprite->pos.y -= PLYR_SPEED * dt;
    if (key_states[SDL_SCANCODE_S] || key_states[SDL_SCANCODE_DOWN])
        sprite->pos.y += PLYR_SPEED * dt;
    // handles x movements
    if (key_states[SDL_SCANCODE_A] || key_states[SDL_SCANCODE_LEFT])
        sprite->pos.x -= PLYR_SPEED * dt;
    if (key_states[SDL_SCANCODE_D] || key_states[SDL_SCANCODE_RIGHT])
        sprite->pos.x += PLYR_SPEED * dt;
    // clamp pos to screen
    if (sprite->pos.x < 0)
        sprite->pos.x = 0;
    else if (sprite->pos.x + sprite->size.w > SCRN_WIDTH)
        sprite->pos.x = SCRN_WIDTH - sprite->size.w;
    if (sprite->pos.y < 0)
        sprite->pos.y = 0;
    else if (sprite->pos.y + sprite->size.h > SCRN_HEIGHT)
        sprite->pos.y = SCRN_HEIGHT - sprite->size.h;
}

void update_bullets(struct Bullet *bullet, int bulletCount, float dt)
{
    for (int i = 0; i < bulletCount; i++)
    {
        struct Bullet *b = &bullet[i];
        if (b->is_active)
        {
            b->pos.x += b->dir.x * BULLET_SPEED * dt;
            b->pos.y += b->dir.y * BULLET_SPEED * dt;
        }
        if (b->pos.x < 0 || b->pos.x > SCRN_WIDTH || b->pos.y < 0 || b->pos.y > SCRN_HEIGHT)
            b->is_active = false;
    }
}

void update_enemies(struct Game *game, float dt)
{
    for (int i = 0; i < MAX_ENEMYS; i++)
    {
        struct Sprite *enemy = &game->enemys[i];
        if (!enemy->is_dead)
        {
            game->enemys[i].pos.x -= ENEMY_SPEED * dt;
            if (enemy->pos.x < 0)
                enemy->is_dead = true;
        }
        
    }
}

void draw_sprite(SDL_Renderer *renderer, struct Sprite sprite)
{
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_FRect spriteRect = {sprite.pos.x, sprite.pos.y, sprite.size.w, sprite.size.h};
    SDL_RenderFillRect(renderer, &spriteRect);
}

void draw_sprites(SDL_Renderer *renderer, struct Sprite *sprites, int spriteCount)
{
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    for (int i = 0; i < spriteCount; i++)
    {
        if (!sprites[i].is_dead)
            draw_sprite(renderer, sprites[i]);
    }
}

void draw_bullets(SDL_Renderer *renderer, struct Bullet *bullet, int bulletCount)
{
    SDL_FRect bulletRect = {0};
    SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
    for (int i = 0; i < bulletCount; i++)
    {
        if (bullet[i].is_active)
        {
            bulletRect.x = bullet[i].pos.x;
            bulletRect.y = bullet[i].pos.y;
            bulletRect.w = bullet[i].size.w;
            bulletRect.h = bullet[i].size.h;
            SDL_RenderFillRect(renderer, &bulletRect);
        }
    }
}

void draw_game(SDL_Renderer *renderer, struct Game *game)
{
    // draw player
    draw_sprite(renderer, game->player);
    // draw enemies
    draw_sprites(renderer, game->enemys, MAX_ENEMYS);
    // draw bullets
    draw_bullets(renderer, game->player_bullets, MAX_BULLETS);
    draw_bullets(renderer, game->enemy_bullets, MAX_BULLETS);
}