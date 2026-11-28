#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <signal.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#define SLEEP_MS(ms) Sleep(ms)
#else
#include <unistd.h>
#define SLEEP_MS(ms) usleep((ms) * 1000)
#endif

#include "physics.h"
#include "renderer.h"

static volatile bool running = true;
void handle_sigint(int sig) { (void)sig; running = false; }

int main(int argc, char **argv) {
    bool is_3d = false;
    bool use_term = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--3d") == 0) is_3d = true;
        else if (strcmp(argv[i], "--term") == 0) use_term = true;
        else {
            printf("Usage: %s [--3d] [--term]\n", argv[0]);
            return 1;
        }
    }

    signal(SIGINT, handle_sigint);
    srand((unsigned int)time(NULL));

    SimWorld *world = world_create(32, is_3d, (Vec3){10.0f, 10.0f, 10.0f});

    for (int i = 0; i < 15; i++) {
        Body b = {
            .pos = {(float)(rand() % 14 - 7), (float)(rand() % 14 - 7), (float)(rand() % 14 - 7)},
            .vel = {(float)(rand() % 10 - 5), (float)(rand() % 10 - 5), (float)(rand() % 10 - 5)},
            .radius = 0.6f,
            .mass = 1.0f,
            .restitution = 0.92f,
            .symbol = 'O'
        };
        world_add_body(world, b);
    }

    Renderer renderer = use_term ? get_terminal_renderer() : get_window_renderer();
    int w = use_term ? 80 : 800;
    int h = use_term ? 24 : 800;

    if (!renderer.init(w, h, "C Collision Simulator")) {
        fprintf(stderr, "Failed to initialize renderer.\n");
        world_destroy(world);
        return 1;
    }

    const float dt = 0.016f; // ~60 FPS
    while (running && renderer.poll_events(world, dt)) {
        world_step(world, dt);
        renderer.render(world);
        SLEEP_MS(16);
    }

    renderer.cleanup();
    world_destroy(world);
    return 0;
}
