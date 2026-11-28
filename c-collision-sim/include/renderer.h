#ifndef RENDERER_H
#define RENDERER_H

#include <stdbool.h>
#include "physics.h"

typedef struct {
    bool (*init)(int width, int height, const char *title);
    bool (*poll_events)(SimWorld *world, float dt); // Returns false if user requests quit
    void (*render)(const SimWorld *world);
    void (*cleanup)(void);
} Renderer;

Renderer get_terminal_renderer(void);
Renderer get_window_renderer(void);

#endif
