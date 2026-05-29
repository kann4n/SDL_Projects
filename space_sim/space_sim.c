#include "body.h"
#include "textures.h"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <stdio.h>

// Clean execution utility wrapper
void cleanup(SDL_Window *win, SDL_Renderer *ren)
{
    free_game_textures();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    SDL_Log("Resources cleaned and program terminated.");
}

void init_bodies(Body *bodies)
{
    bodies[SUN] = (Body){
        .name = "Sun",
        .orbit_speed = 0.0f,
        .orbit_radius = 0.0f,
        .angle = 0,
        .texture = get_texture(SUN),
        .rect = {550, 400, 100, 100},
        .parent = NULL
    };
    bodies[MERCURY] = (Body){
        .name = "Mercury",
        .orbit_speed = 1.1f,
        .orbit_radius = 100.0f,
        .angle = 0,
        .texture = get_texture(MERCURY),
        .rect = {0, 0, 20, 20},
        .parent = &bodies[SUN]
    };
    bodies[VENUS] = (Body){
        .name = "Venus",
        .orbit_speed = 0.8f,
        .orbit_radius = 150.0f,
        .angle = 0,
        .texture = get_texture(VENUS),
        .rect = {0, 0, 30, 30},
        .parent = &bodies[SUN]
    };
    bodies[EARTH] = (Body){
        .name = "Earth",
        .orbit_speed = 0.6f,
        .orbit_radius = 250.0f,
        .angle = 0,
        .texture = get_texture(EARTH),
        .rect = {0, 0, 40, 40},
        .parent = &bodies[SUN]
    };
    bodies[MOON] = (Body){
        .name = "Moon",
        .orbit_speed = 2.0f,
        .orbit_radius = 50.0f,
        .angle = 0,
        .texture = get_texture(MOON),
        .rect = {0, 0, 10, 10},
        .parent = &bodies[EARTH]
    };
    bodies[MARS] = (Body){
        .name = "Mars",
        .orbit_speed = 0.5f,
        .orbit_radius = 350.0f,
        .angle = 0,
        .texture = get_texture(MARS),
        .rect = {0, 0, 40, 40},
        .parent = &bodies[SUN]
    };
}

int main(int argc, char *argv[])
{
    // 1. Initialize core SDL Video Subsystem
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("Video Init Error: %s", SDL_GetError());
        return -1;
    }

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;

    // 2. Create target window and hardware-accelerated context
    if (!SDL_CreateWindowAndRenderer("Space Sim", SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_RESIZABLE, &window, &renderer))
    {
        SDL_Log("Window Init Error: %s", SDL_GetError());
        SDL_Quit();
        return -2;
    }
    
    // Enable VSync to cap render cycles to display rate refresh timings
    SDL_SetRenderVSync(renderer, 1); 

    // 3. Load all system textures via our dedicated asset module
    if (!load_game_textures(renderer)) {
        // Safe early termination path if file IO configurations fail
        cleanup(window, renderer);
        return -3;
    }

    // Camera initial settings
    Camera main_cam = {.x = 550, .y = 400, .zoom = 1.0f};
    int running = 1;

    // Physics ticks setup
    Uint64 last_ticks = SDL_GetTicks();
    Uint64 current_ticks;
    float delta = 0.016f;

    // 4. Set up space simulations mappings mapped via precise enums
    Body bodies[BODY_COUNT] = {0};
    init_bodies(bodies);

    // Calculate static anchor point vectors based on Sun's initial rectangle bounding configurations
    float planetCenterPoint[2] = {
        (bodies[SUN].rect.x + bodies[SUN].rect.w / 2.0f),
        (bodies[SUN].rect.y + bodies[SUN].rect.h / 2.0f)
    };

    // Optimization check: Cache complex vector trails/orbits if flag config is enabled
    if (DRAW_ORBITS)
    {
        create_orbit_textures(renderer, bodies, BODY_COUNT);
    }

    // Core Game Simulation Loop
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
                running = 0;

            if (event.type == SDL_EVENT_MOUSE_WHEEL)
            {
                if (event.wheel.y > 0)
                    main_cam.zoom *= 1.01f; // Precise zoom step context scaling
                else if (event.wheel.y < 0)
                    main_cam.zoom *= 0.99f;
            }
        }

        // Accurate Delta Time computations
        current_ticks = SDL_GetTicks();
        delta = (current_ticks - last_ticks) / 1000.0f;
        last_ticks = current_ticks;

        // --- Update State Pipelines ---
        for (int i = 0; i < BODY_COUNT; i++)
        {
            update_body(&bodies[i], delta, planetCenterPoint[0], planetCenterPoint[1]);
        }

        // --- Render Pipeline ---
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Reset to pure deep space black canvas
        SDL_RenderClear(renderer);

        // Optional rendering pass: Trace orbital patterns back to back
        if (DRAW_ORBITS)
        {
            for (int i = 0; i < BODY_COUNT; i++)
            {
                draw_orbit_optimized(renderer, &bodies[i], planetCenterPoint[0], planetCenterPoint[1]);
            }
        }

        // Render celestial objects based on dynamic projection updates
        for (int i = 0; i < BODY_COUNT; i++)
        {
            float sX, sY;
            // Map absolute simulation environment coordinate locations to camera relative viewport positions
            world_to_screen(bodies[i].rect.x, bodies[i].rect.y, &main_cam, &sX, &sY);

            SDL_FRect draw_rect = {
                sX, 
                sY,
                bodies[i].rect.w * main_cam.zoom, 
                bodies[i].rect.h * main_cam.zoom
            };

            // Blit updated orbital sprites down to graphics frame buffer
            SDL_RenderTextureRotated(renderer, bodies[i].texture, NULL, &draw_rect, bodies[i].angle * 0.5f, NULL, SDL_FLIP_NONE);
        }

        // Swap execution graphics buffers
        SDL_RenderPresent(renderer);
    }

    // 5. Finalize clear operations sequence safely
    cleanup(window, renderer);
    return 0;
}