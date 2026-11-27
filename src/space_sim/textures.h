#ifndef TEXTURES_H
#define TEXTURES_H

#include <SDL3/SDL.h>
#include <stdbool.h>
#include "body.h"

bool load_game_textures(SDL_Renderer *renderer);
SDL_Texture* get_texture(BodyTex id);
void free_game_textures(void);

#endif