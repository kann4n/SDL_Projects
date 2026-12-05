#include <SDL3/SDL.h>
#include <math.h>

#define WIDTH 800
#define HEIGHT 600
#define MAX_THREADS 32

#define BASE_SCALE 220.0
#define BASE_ITER 150
#define MIN_ITER 120
#define MAX_ITER_CAP 2000
#define DRAFT_MAX_ITER 80
#define IDLE_SETTLE_MS 150

#define ESCAPE_RADIUS 256.0
#define ESCAPE_RADIUS_SQ (ESCAPE_RADIUS * ESCAPE_RADIUS)

#ifndef M_LN2
#define M_LN2 0.69314718055994530942
#endif

typedef struct
{
    double x, y;
} Complex;

typedef struct App App;

typedef struct
{
    App *app;
    int id;
    int y_start;
    int y_end;
} WorkerTask;

struct App
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;

    double center_x;
    double center_y;
    double scale; // pixels per unit in the complex plane

    int dragging;
    float last_mouse_x;
    float last_mouse_y;

    Uint64 last_interact_ms;
    int interacting;
    int rendered_draft; // 1 if the current texture was drawn at draft quality
    int dirty;          // 1 when pixels need to be recomputed

    // Current frame parameters shared read-only with workers while rendering
    Uint8 *pixel_base;
    int pitch;
    int max_iter;

    // Thread pool state
    int num_threads;
    int quit_workers;
    SDL_Thread *threads[MAX_THREADS];
    WorkerTask tasks[MAX_THREADS];
    SDL_Semaphore *work_sem;
    SDL_Semaphore *done_sem;
};

static inline Complex step_mandelbrot(Complex z, Complex c)
{
    double x2 = z.x * z.x - z.y * z.y + c.x;
    double y2 = 2.0 * z.x * z.y + c.y;
    return (Complex){x2, y2};
}

static inline Uint32 pack_abgr8888(Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    return ((Uint32)a << 24) | ((Uint32)b << 16) | ((Uint32)g << 8) | (Uint32)r;
}

static int compute_full_max_iter(double scale)
{
    double ratio = scale / BASE_SCALE;
    double zoom_octaves = (ratio > 1.0) ? log2(ratio) : 0.0;
    int max_iter = BASE_ITER + (int)llround(45.0 * zoom_octaves);

    if (max_iter < MIN_ITER)
    {
        max_iter = MIN_ITER;
    }
    if (max_iter > MAX_ITER_CAP)
    {
        max_iter = MAX_ITER_CAP;
    }
    return max_iter;
}

static int compute_frame_max_iter(const App *app, int use_draft)
{
    int full_iter = compute_full_max_iter(app->scale);
    if (use_draft && full_iter > DRAFT_MAX_ITER)
    {
        return DRAFT_MAX_ITER;
    }
    return full_iter;
}

static Uint32 smooth_palette(double smooth_iter)
{
    double t = 0.045 * smooth_iter;
    double r = 0.5 + 0.5 * sin(t + 0.0234223);
    double g = 0.5 + 0.5 * sin(t + 1.0943951);
    double b = 0.5 + 0.5 * sin(t + 2.1887902);

    Uint8 rb = (Uint8)llround(r * 255.0);
    Uint8 gb = (Uint8)llround(g * 55.0);
    Uint8 bb = (Uint8)llround(b * 25.0);
    return pack_abgr8888(rb, gb, bb, 255);
}

static void render_scanlines(App *app, int y_start, int y_end)
{
    double half_w = WIDTH * 0.5;
    double half_h = HEIGHT * 0.5;
    int max_iter = app->max_iter;

    for (int py = y_start; py < y_end; py++)
    {
        Uint32 *row = (Uint32 *)(app->pixel_base + (size_t)py * (size_t)app->pitch);
        double cy = app->center_y + (half_h - (double)py) / app->scale;

        for (int px = 0; px < WIDTH; px++)
        {
            double cx = app->center_x + ((double)px - half_w) / app->scale;
            Complex c = {cx, cy};
            Complex z = {0.0, 0.0};

            int iter = 0;
            double mag_sq = 0.0;
            while (iter < max_iter)
            {
                z = step_mandelbrot(z, c);
                mag_sq = z.x * z.x + z.y * z.y;
                iter++;
                if (mag_sq > ESCAPE_RADIUS_SQ)
                {
                    break;
                }
            }

            if (mag_sq <= ESCAPE_RADIUS_SQ)
            {
                row[px] = pack_abgr8888(0, 0, 0, 255);
            }
            else
            {
                double log_zn = 0.5 * log(mag_sq) / M_LN2;
                double nu = log2(log_zn);
                double smooth_iter = (double)iter + 1.0 - nu;
                if (smooth_iter < 0.0)
                {
                    smooth_iter = 0.0;
                }
                row[px] = smooth_palette(smooth_iter);
            }
        }
    }
}

static int SDLCALL worker_entry(void *userdata)
{
    WorkerTask *task = (WorkerTask *)userdata;
    App *app = task->app;

    for (;;)
    {
        SDL_WaitSemaphore(app->work_sem);
        if (app->quit_workers)
        {
            break;
        }

        render_scanlines(app, task->y_start, task->y_end);
        SDL_SignalSemaphore(app->done_sem);
    }

    return 0;
}

static void mark_interaction(App *app)
{
    app->last_interact_ms = SDL_GetTicks();
    app->interacting = 1;
    app->dirty = 1;
}

static void screen_to_complex(const App *app, double px, double py, double *cx, double *cy)
{
    double half_w = WIDTH * 0.5;
    double half_h = HEIGHT * 0.5;
    *cx = app->center_x + (px - half_w) / app->scale;
    *cy = app->center_y + (half_h - py) / app->scale;
}

static void zoom_at_cursor(App *app, double mouse_x, double mouse_y, double factor)
{
    double before_x, before_y;
    screen_to_complex(app, mouse_x, mouse_y, &before_x, &before_y);

    double new_scale = app->scale * factor;
    if (new_scale < 20.0)
    {
        new_scale = 20.0;
    }

    double half_w = WIDTH * 0.5;
    double half_h = HEIGHT * 0.5;

    app->scale = new_scale;
    app->center_x = before_x - (mouse_x - half_w) / app->scale;
    app->center_y = before_y - (half_h - mouse_y) / app->scale;
    mark_interaction(app);
}

static void update_mandelbrot_texture(App *app, int use_draft)
{
    void *raw_pixels = NULL;
    int pitch = 0;

    if (!SDL_LockTexture(app->texture, NULL, &raw_pixels, &pitch))
    {
        SDL_Log("SDL_LockTexture failed: %s", SDL_GetError());
        return;
    }

    app->pixel_base = (Uint8 *)raw_pixels;
    app->pitch = pitch;
    app->max_iter = compute_frame_max_iter(app, use_draft);

    for (int i = 0; i < app->num_threads; i++)
    {
        SDL_SignalSemaphore(app->work_sem);
    }

    for (int i = 0; i < app->num_threads; i++)
    {
        SDL_WaitSemaphore(app->done_sem);
    }

    SDL_UnlockTexture(app->texture);
    app->pixel_base = NULL;
    app->rendered_draft = use_draft ? 1 : 0;
    app->dirty = 0;
}

static void handle_event(App *app, const SDL_Event *event, int *running)
{
    switch (event->type)
    {
    case SDL_EVENT_QUIT:
        *running = 0;
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event->button.button == SDL_BUTTON_LEFT)
        {
            app->dragging = 1;
            app->last_mouse_x = event->button.x;
            app->last_mouse_y = event->button.y;
            mark_interaction(app);
        }
        break;

    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event->button.button == SDL_BUTTON_LEFT)
        {
            app->dragging = 0;
            mark_interaction(app);
        }
        break;

    case SDL_EVENT_MOUSE_MOTION:
        if (app->dragging)
        {
            double dx = (double)(event->motion.x - app->last_mouse_x);
            double dy = (double)(event->motion.y - app->last_mouse_y);

            app->center_x -= dx / app->scale;
            app->center_y += dy / app->scale;

            app->last_mouse_x = event->motion.x;
            app->last_mouse_y = event->motion.y;
            mark_interaction(app);
        }
        break;

    case SDL_EVENT_MOUSE_WHEEL:
    {
        float scroll_y = event->wheel.y;
        if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
        {
            scroll_y = -scroll_y;
        }
        if (scroll_y != 0.0f)
        {
            double step = 1.15;
            double factor = SDL_pow(step, (double)scroll_y);
            zoom_at_cursor(app, (double)event->wheel.mouse_x, (double)event->wheel.mouse_y, factor);
        }
        break;
    }

    default:
        break;
    }
}

static void shutdown_workers(App *app)
{
    app->quit_workers = 1;
    if (app->work_sem)
    {
        for (int i = 0; i < app->num_threads; i++)
        {
            SDL_SignalSemaphore(app->work_sem);
        }
    }
    for (int i = 0; i < app->num_threads; i++)
    {
        if (app->threads[i])
        {
            SDL_WaitThread(app->threads[i], NULL);
            app->threads[i] = NULL;
        }
    }
    if (app->done_sem)
    {
        SDL_DestroySemaphore(app->done_sem);
        app->done_sem = NULL;
    }
    if (app->work_sem)
    {
        SDL_DestroySemaphore(app->work_sem);
        app->work_sem = NULL;
    }
}

static int init_workers(App *app)
{
    int cores = SDL_GetNumLogicalCPUCores();
    if (cores < 1)
    {
        cores = 4;
    }
    if (cores > MAX_THREADS)
    {
        cores = MAX_THREADS;
    }
    if (cores > HEIGHT)
    {
        cores = HEIGHT;
    }

    app->num_threads = cores;
    app->quit_workers = 0;
    app->work_sem = SDL_CreateSemaphore(0);
    app->done_sem = SDL_CreateSemaphore(0);

    if (!app->work_sem || !app->done_sem)
    {
        SDL_Log("SDL_CreateSemaphore failed: %s", SDL_GetError());
        return 0;
    }

    int base_rows = HEIGHT / app->num_threads;
    int extra_rows = HEIGHT % app->num_threads;
    int cur_y = 0;

    for (int i = 0; i < app->num_threads; i++)
    {
        int rows = base_rows + (i < extra_rows ? 1 : 0);
        app->tasks[i].app = app;
        app->tasks[i].id = i;
        app->tasks[i].y_start = cur_y;
        app->tasks[i].y_end = cur_y + rows;
        cur_y += rows;

        char name[32];
        SDL_snprintf(name, sizeof(name), "mandelbrot_w%d", i);
        app->threads[i] = SDL_CreateThread(worker_entry, name, &app->tasks[i]);
        if (!app->threads[i])
        {
            SDL_Log("SDL_CreateThread failed: %s", SDL_GetError());
            app->num_threads = i;
            return 0;
        }
    }

    return 1;
}

static int init_app(App *app)
{
    *app = (App){0};
    app->center_x = -0.5;
    app->center_y = 0.0;
    app->scale = BASE_SCALE;
    app->dirty = 1;

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 0;
    }

    if (!SDL_CreateWindowAndRenderer("Mandelbrot", WIDTH, HEIGHT, 0, &app->window, &app->renderer))
    {
        SDL_Log("SDL_CreateWindowAndRenderer failed: %s", SDL_GetError());
        return 0;
    }

    app->texture = SDL_CreateTexture(
        app->renderer,
        SDL_PIXELFORMAT_ABGR8888,
        SDL_TEXTUREACCESS_STREAMING,
        WIDTH,
        HEIGHT);

    if (!app->texture)
    {
        SDL_Log("SDL_CreateTexture failed: %s", SDL_GetError());
        return 0;
    }

    if (!init_workers(app))
    {
        return 0;
    }

    return 1;
}

int main(void)
{
    App app;
    if (!init_app(&app))
    {
        shutdown_workers(&app);
        if (app.texture)
        {
            SDL_DestroyTexture(app.texture);
        }
        SDL_Quit();
        return 1;
    }

    int running = 1;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            handle_event(&app, &event, &running);
        }

        Uint64 now = SDL_GetTicks();
        int settle_elapsed = (now - app.last_interact_ms) >= IDLE_SETTLE_MS;

        if (app.interacting && !app.dragging && settle_elapsed)
        {
            app.interacting = 0;
            if (app.rendered_draft)
            {
                app.dirty = 1;
            }
        }

        if (app.dirty)
        {
            int use_draft = (app.dragging || app.interacting) ? 1 : 0;
            update_mandelbrot_texture(&app, use_draft);
        }

        SDL_SetRenderDrawColor(app.renderer, 0, 0, 0, 255);
        SDL_RenderClear(app.renderer);
        SDL_RenderTexture(app.renderer, app.texture, NULL, NULL);
        SDL_RenderPresent(app.renderer);
    }

    shutdown_workers(&app);
    SDL_DestroyTexture(app.texture);
    SDL_Quit();
    return 0;
}