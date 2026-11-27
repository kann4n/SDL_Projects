#include "textures.h"
#include <SDL3_image/SDL_image.h>
#include <stdio.h>

// Standard filenames
static const char* texture_filenames[BODY_COUNT] = {
    [SUN]     = "sun.png",
    [MERCURY] = "mercury.png",
    [VENUS]   = "venus.png",
    [EARTH]   = "earth.png",
    [MOON]    = "moon.png",
    [MARS]    = "mars.png"
};

static SDL_Texture* texture_cache[BODY_COUNT] = { NULL };

bool load_game_textures(SDL_Renderer *renderer) {
    // 1. Get the built-in SDL3 base execution path
    const char *base_path = SDL_GetBasePath();
    const char *texture_path = "../imgs/textures/space_sim/";
    if (!base_path) {
        SDL_Log("SDL3 Filesystem Error: Could not determine base path: %s", SDL_GetError());
        return false;
    }

    char full_path[512];

    for (int i = 0; i < BODY_COUNT; i++) {
        if (texture_filenames[i] == NULL) {
            SDL_Log("Asset Config Error: Missing filename entry for texture ID %d", i);
            return false;
        }

        snprintf(full_path, sizeof(full_path), "%s%s%s", base_path, texture_path, texture_filenames[i]);

        texture_cache[i] = IMG_LoadTexture(renderer, full_path);
        if (!texture_cache[i]) {
            SDL_Log("Failed to load asset: %s", SDL_GetError());
            return false;
        }
    }
    return true;
}

SDL_Texture* get_texture(BodyTex id) {
    if (id < 0 || id >= BODY_COUNT) {
        return NULL;
    }
    return texture_cache[id];
}

void free_game_textures(void) {
    printf("Destroying system textures: ");
    for (int i = 0; i < BODY_COUNT; i++) {
        if (texture_cache[i] != NULL) {
            SDL_DestroyTexture(texture_cache[i]);
            texture_cache[i] = NULL;
            printf("%d ", i);
        }
    }
    printf("\n");
}
