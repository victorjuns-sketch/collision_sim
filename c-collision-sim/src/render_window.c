#include "renderer.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdlib.h>

static SDL_Window *win = NULL;
static SDL_Renderer *ren = NULL;
static int win_w = 800;
static int win_h = 800;

// Default isometric-like orthographic angles (radians)
static float cam_yaw = 0.615f;   // ~35.26 deg
static float cam_pitch = 0.463f; // ~26.5 deg

// Window motion tracking for inertial shake
static int prev_wx = 0, prev_wy = 0;
static float prev_wvx = 0.0f, prev_wvy = 0.0f;
static bool has_prev_pos = false;

typedef struct {
    Vec3 cam_pos;
    float radius;
} RenderItem;

static int cmp_depth(const void *a, const void *b) {
    float za = ((const RenderItem *)a)->cam_pos.z;
    float zb = ((const RenderItem *)b)->cam_pos.z;
    return (za < zb) - (za > zb); // Farther (larger Z) drawn first
}

static bool win_init(int width, int height, const char *title) {
    win_w = width;
    win_h = height;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           win_w, win_h, SDL_WINDOW_SHOWN);
    if (!win) return false;
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!ren) return false;

    SDL_GetWindowPosition(win, &prev_wx, &prev_wy);
    has_prev_pos = true;
    return true;
}

static bool win_poll(SimWorld *world, float dt) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) return false;
        if (e.type == SDL_KEYDOWN) {
            switch (e.key.keysym.sym) {
                case SDLK_ESCAPE: return false;
                case SDLK_LEFT:  case SDLK_a: cam_yaw -= 0.08f; break;
                case SDLK_RIGHT: case SDLK_d: cam_yaw += 0.08f; break;
                case SDLK_UP:    case SDLK_w: cam_pitch -= 0.08f; break;
                case SDLK_DOWN:  case SDLK_s: cam_pitch += 0.08f; break;
                case SDLK_r: cam_yaw = 0.615f; cam_pitch = 0.463f; break;
            }
        }
    }

    if (win && world && dt > 1e-5f) {
        int wx = 0, wy = 0;
        SDL_GetWindowPosition(win, &wx, &wy);
        if (has_prev_pos) {
            // Convert pixels to simulation units and invert Y (screen down vs world up)
            float px_to_world = 0.04f;
            float wvx = ((float)(wx - prev_wx) * px_to_world) / dt;
            float wvy = (-(float)(wy - prev_wy) * px_to_world) / dt;

            float wax = (wvx - prev_wvx) / dt;
            float way = (wvy - prev_wvy) / dt;

            // Clamp extreme spikes so alt-tabbing or snapping doesn't launch balls to infinity
            float shake_gain = 0.35f;
            Vec3 shake_accel = {-wax * shake_gain, -way * shake_gain, 0.0f};
            float mag = vec_len(shake_accel);
            float max_accel = 180.0f;
            if (mag > max_accel) {
                shake_accel = vec_scale(shake_accel, max_accel / mag);
            }

            world_apply_shake(world, shake_accel, dt);
            prev_wvx = wvx;
            prev_wvy = wvy;
        }
        prev_wx = wx;
        prev_wy = wy;
        has_prev_pos = true;
    }

    return true;
}

static void project_ortho(Vec3 p, Vec3 bounds, bool is_3d, int *sx, int *sy) {
    Vec3 v = is_3d ? vec_rotate_yx(p, cam_yaw, cam_pitch) : p;
    float margin = is_3d ? 1.75f : 1.0f;
    float scale = fminf((win_w - 80) / (2.0f * bounds.x * margin),
                        (win_h - 80) / (2.0f * bounds.y * margin));

    *sx = win_w / 2 + (int)(v.x * scale);
    *sy = win_h / 2 - (int)(v.y * scale);
}

static void draw_filled_circle(int cx, int cy, int r) {
    for (int dy = -r; dy <= r; dy++) {
        int dx = (int)sqrtf((float)(r * r - dy * dy));
        SDL_RenderDrawLine(ren, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

static void draw_circle_outline(int cx, int cy, int r) {
    for (int i = 0; i < 32; i++) {
        float a0 = (float)i * 2.0f * 3.1415926f / 32.0f;
        float a1 = (float)(i + 1) * 2.0f * 3.1415926f / 32.0f;
        SDL_RenderDrawLine(ren,
            cx + (int)(cosf(a0) * r), cy + (int)(sinf(a0) * r),
            cx + (int)(cosf(a1) * r), cy + (int)(sinf(a1) * r));
    }
}

static void win_render(const SimWorld *w) {
    SDL_SetRenderDrawColor(ren, 18, 18, 24, 255);
    SDL_RenderClear(ren);

    float margin = w->is_3d ? 1.75f : 1.0f;
    float scale = fminf((win_w - 80) / (2.0f * w->bounds.x * margin),
                        (win_h - 80) / (2.0f * w->bounds.y * margin));

    if (!w->is_3d) {
        SDL_SetRenderDrawColor(ren, 80, 80, 100, 255);
        SDL_Rect border = {
            win_w / 2 - (int)(w->bounds.x * scale),
            win_h / 2 - (int)(w->bounds.y * scale),
            (int)(2.0f * w->bounds.x * scale),
            (int)(2.0f * w->bounds.y * scale)
        };
        SDL_RenderDrawRect(ren, &border);
    } else {
        // Draw 3D wireframe cube
        Vec3 bx = w->bounds;
        Vec3 corners[8] = {
            {-bx.x, -bx.y, -bx.z}, { bx.x, -bx.y, -bx.z},
            { bx.x,  bx.y, -bx.z}, {-bx.x,  bx.y, -bx.z},
            {-bx.x, -bx.y,  bx.z}, { bx.x, -bx.y,  bx.z},
            { bx.x,  bx.y,  bx.z}, {-bx.x,  bx.y,  bx.z}
        };
        int edges[12][2] = {
            {0,1},{1,2},{2,3},{3,0}, // Back face
            {4,5},{5,6},{6,7},{7,4}, // Front face
            {0,4},{1,5},{2,6},{3,7}  // Connecting edges
        };

        SDL_SetRenderDrawColor(ren, 85, 95, 120, 255);
        for (int i = 0; i < 12; i++) {
            int x0, y0, x1, y1;
            project_ortho(corners[edges[i][0]], bx, true, &x0, &y0);
            project_ortho(corners[edges[i][1]], bx, true, &x1, &y1);
            SDL_RenderDrawLine(ren, x0, y0, x1, y1);
        }
    }

    // Transform and depth-sort bodies for Painter's Algorithm
    RenderItem *items = malloc(sizeof(RenderItem) * w->count);
    for (int i = 0; i < w->count; i++) {
        items[i].cam_pos = w->is_3d
            ? vec_rotate_yx(w->bodies[i].pos, cam_yaw, cam_pitch)
            : w->bodies[i].pos;
        items[i].radius = w->bodies[i].radius;
    }
    if (w->is_3d) {
        qsort(items, w->count, sizeof(RenderItem), cmp_depth);
    }

    // Draw bodies (constant screen radius = true orthographic projection)
    for (int i = 0; i < w->count; i++) {
        int sx = win_w / 2 + (int)(items[i].cam_pos.x * scale);
        int sy = win_h / 2 - (int)(items[i].cam_pos.y * scale);
        int sr = (int)(items[i].radius * scale);
        if (sr < 2) sr = 2;

        float norm_z = w->is_3d
            ? 0.5f - (items[i].cam_pos.z / (3.5f * w->bounds.z))
            : 0.85f;
        if (norm_z < 0.2f) norm_z = 0.2f;
        if (norm_z > 1.0f) norm_z = 1.0f;

        Uint8 r_col = (Uint8)(60 * norm_z);
        Uint8 g_col = (Uint8)(190 * norm_z);
        Uint8 b_col = (Uint8)(255 * norm_z);

        SDL_SetRenderDrawColor(ren, r_col, g_col, b_col, 255);
        draw_filled_circle(sx, sy, sr);

        SDL_SetRenderDrawColor(ren, 220, 240, 255, 255);
        draw_circle_outline(sx, sy, sr);
    }

    free(items);
    SDL_RenderPresent(ren);
}

static void win_cleanup(void) {
    if (ren) SDL_DestroyRenderer(ren);
    if (win) SDL_DestroyWindow(win);
    SDL_Quit();
}

Renderer get_window_renderer(void) {
    return (Renderer){win_init, win_poll, win_render, win_cleanup};
}
