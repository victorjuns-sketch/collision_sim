#include "renderer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int term_w = 80;
static int term_h = 24;
static char *buffer = NULL;

static float cam_yaw = 0.615f;
static float cam_pitch = 0.463f;

static bool term_init(int width, int height, const char *title) {
    (void)title;
    term_w = width;
    term_h = height;
    buffer = malloc(term_w * term_h);
    printf("\033[?25l\033[2J");
    return buffer != NULL;
}

static bool term_poll(SimWorld *world, float dt) {
    (void)world;
    (void)dt;
    return true;
}

static void project_term(Vec3 p, Vec3 bounds, bool is_3d, int *sx, int *sy, float *depth) {
    Vec3 v = is_3d ? vec_rotate_yx(p, cam_yaw, cam_pitch) : p;
    float margin = is_3d ? 1.75f : 1.0f;
    float nx = v.x / (bounds.x * margin);
    float ny = v.y / (bounds.y * margin);

    *sx = (int)((nx + 1.0f) * 0.5f * (term_w - 3)) + 1;
    *sy = (int)((1.0f - (ny + 1.0f) * 0.5f) * (term_h - 3)) + 1;
    *depth = v.z;
}

static void draw_term_line(int x0, int y0, int x1, int y1, char ch) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (1) {
        if (x0 > 0 && x0 < term_w - 1 && y0 > 0 && y0 < term_h - 1) {
            if (buffer[y0 * term_w + x0] == ' ')
                buffer[y0 * term_w + x0] = ch;
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static void term_render(const SimWorld *w) {
    memset(buffer, ' ', term_w * term_h);

    if (!w->is_3d) {
        for (int x = 0; x < term_w; x++) {
            buffer[x] = '-';
            buffer[(term_h - 1) * term_w + x] = '-';
        }
        for (int y = 0; y < term_h; y++) {
            buffer[y * term_w] = '|';
            buffer[y * term_w + (term_w - 1)] = '|';
        }
    } else {
        // Draw 3D orthographic bounding cube edges
        Vec3 bx = w->bounds;
        Vec3 corners[8] = {
            {-bx.x, -bx.y, -bx.z}, { bx.x, -bx.y, -bx.z},
            { bx.x,  bx.y, -bx.z}, {-bx.x,  bx.y, -bx.z},
            {-bx.x, -bx.y,  bx.z}, { bx.x, -bx.y,  bx.z},
            { bx.x,  bx.y,  bx.z}, {-bx.x,  bx.y,  bx.z}
        };
        int edges[12][2] = {
            {0,1},{1,2},{2,3},{3,0},
            {4,5},{5,6},{6,7},{7,4},
            {0,4},{1,5},{2,6},{3,7}
        };

        for (int i = 0; i < 12; i++) {
            int x0, y0, x1, y1;
            float d0, d1;
            project_term(corners[edges[i][0]], bx, true, &x0, &y0, &d0);
            project_term(corners[edges[i][1]], bx, true, &x1, &y1, &d1);
            draw_term_line(x0, y0, x1, y1, '.');
        }
    }

    // Draw bodies
    for (int pass = 0; pass < w->count; pass++) {
        int sx, sy;
        float depth;
        project_term(w->bodies[pass].pos, w->bounds, w->is_3d, &sx, &sy, &depth);

        if (sx > 0 && sx < term_w - 1 && sy > 0 && sy < term_h - 1) {
            char c = w->bodies[pass].symbol;
            if (w->is_3d) {
                c = (depth < -w->bounds.z * 0.4f) ? '@' :
                    (depth >  w->bounds.z * 0.4f) ? 'o' : 'O';
            }
            buffer[sy * term_w + sx] = c;
        }
    }

    printf("\033[H");
    for (int y = 0; y < term_h; y++) {
        fwrite(&buffer[y * term_w], 1, term_w, stdout);
        putchar('\n');
    }
    printf("Mode: %s | Bodies: %d | Ctrl+C to exit\n",
           w->is_3d ? "3D Orthographic" : "2D Orthographic", w->count);
    fflush(stdout);
}

static void term_cleanup(void) {
    printf("\033[?25h\n");
    free(buffer);
}

Renderer get_terminal_renderer(void) {
    return (Renderer){term_init, term_poll, term_render, term_cleanup};
}
