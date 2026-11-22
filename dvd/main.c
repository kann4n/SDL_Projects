#include <SDL3/SDL.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_surface.h>
#include <wchar.h>

#define WIDTH 1000
#define HEIGHT 600
#define EPS 0.1f
#define F 0.0f

int main() {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *window = SDL_CreateWindow("Step 1", WIDTH, HEIGHT, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    SDL_SetRenderVSync(renderer, 1);

    SDL_Surface *surface = SDL_LoadPNG("imgs/textures/dvd/dvd.png");
    if (!surface) {
        SDL_Log("Failed to load dvd.png: %s", SDL_GetError());
        return 1;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface); // no longer needed anyway
    if (!texture) {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        return 1;
    }  
    
    SDL_FRect distRect = {0, 0, 100, 100}; // x, y, w, h

    float vx = WIDTH / 7.0f, vy = HEIGHT / 11.0f;

    Uint64 last, now;
    last = SDL_GetTicks();
    float dt;
    int running = 1;
    while (running) {
        // find dt
        now = SDL_GetTicks();
        dt = (now - last) / 1000.0f; // to get sec diff
        last = now;

        // get events
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = 0;
                break;
            }
        }
        // update

        distRect.x += vx * dt;
        distRect.y += vy * dt;

        if (distRect.x < 0) {
            vx *= -(1 - F);
            distRect.x = 0;
        } else if (distRect.x + distRect.w > WIDTH) {
            vx *= -(1 - F);
            distRect.x = WIDTH - distRect.w;
        }

        if (distRect.y < 0) {
            vy *= -(1 - F);
            distRect.y = 0;
        } else if (distRect.y + distRect.h > HEIGHT) {
            vy *= -(1 - F);
            distRect.y = HEIGHT - distRect.h;
        }

        if (SDL_fabsf(vx) < EPS)
            vx = 0;
        if (SDL_fabsf(vy) < EPS)
            vy = 0;

        // clear
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer);

        // Draw
        SDL_RenderTexture(renderer, texture, NULL, &distRect);

        // render everything
        SDL_RenderPresent(renderer);
    }
    
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_Quit();
    return 0;
}
