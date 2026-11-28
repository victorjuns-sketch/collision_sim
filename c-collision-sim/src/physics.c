#include "physics.h"
#include <stdlib.h>

SimWorld* world_create(int capacity, bool is_3d, Vec3 bounds) {
    SimWorld *w = malloc(sizeof(SimWorld));
    w->bodies = malloc(sizeof(Body) * capacity);
    w->count = 0;
    w->capacity = capacity;
    w->is_3d = is_3d;
    w->bounds = bounds;
    w->gravity = (Vec3){0.0f, -9.81f, 0.0f};
    return w;
}

void world_destroy(SimWorld *w) {
    free(w->bodies);
    free(w);
}

void world_add_body(SimWorld *w, Body b) {
    if (w->count >= w->capacity) return;
    if (!w->is_3d) {
        b.pos.z = 0.0f;
        b.vel.z = 0.0f;
    }
    w->bodies[w->count++] = b;
}

static void resolve_walls(SimWorld *w, Body *b) {
    float *pos[3] = {&b->pos.x, &b->pos.y, &b->pos.z};
    float *vel[3] = {&b->vel.x, &b->vel.y, &b->vel.z};
    float max_b[3] = {w->bounds.x, w->bounds.y, w->bounds.z};
    int axes = w->is_3d ? 3 : 2;

    for (int i = 0; i < axes; i++) {
        if (*pos[i] - b->radius < -max_b[i]) {
            *pos[i] = -max_b[i] + b->radius;
            *vel[i] = -(*vel[i]) * b->restitution;
        } else if (*pos[i] + b->radius > max_b[i]) {
            *pos[i] = max_b[i] - b->radius;
            *vel[i] = -(*vel[i]) * b->restitution;
        }
    }
}

static void resolve_pair(Body *a, Body *b) {
    Vec3 delta = vec_sub(b->pos, a->pos);
    float dist = vec_len(delta);
    float min_dist = a->radius + b->radius;

    if (dist >= min_dist || dist < 1e-6f) return;

    Vec3 normal = vec_scale(delta, 1.0f / dist);
    float overlap = min_dist - dist;

    // Positional correction
    float inv_mass_a = 1.0f / a->mass;
    float inv_mass_b = 1.0f / b->mass;
    float inv_mass_sum = inv_mass_a + inv_mass_b;

    a->pos = vec_sub(a->pos, vec_scale(normal, overlap * (inv_mass_a / inv_mass_sum)));
    b->pos = vec_add(b->pos, vec_scale(normal, overlap * (inv_mass_b / inv_mass_sum)));

    // Impulse resolution
    Vec3 rel_vel = vec_sub(b->vel, a->vel);
    float vel_along_normal = vec_dot(rel_vel, normal);
    if (vel_along_normal > 0) return;

    float e = fminf(a->restitution, b->restitution);
    float j = -(1.0f + e) * vel_along_normal / inv_mass_sum;

    Vec3 impulse = vec_scale(normal, j);
    a->vel = vec_sub(a->vel, vec_scale(impulse, inv_mass_a));
    b->vel = vec_add(b->vel, vec_scale(impulse, inv_mass_b));
}

void world_step(SimWorld *w, float dt) {
    for (int i = 0; i < w->count; i++) {
        Body *b = &w->bodies[i];
        b->vel = vec_add(b->vel, vec_scale(w->gravity, dt));
        b->pos = vec_add(b->pos, vec_scale(b->vel, dt));
        resolve_walls(w, b);
    }
    for (int i = 0; i < w->count; i++) {
        for (int j = i + 1; j < w->count; j++) {
            resolve_pair(&w->bodies[i], &w->bodies[j]);
        }
    }
}

void world_apply_shake(SimWorld *w, Vec3 accel, float dt) {
    if (!w) return;
    for (int i = 0; i < w->count; i++) {
        Body *b = &w->bodies[i];
        if (!w->is_3d) {
            b->vel.x += accel.x * dt;
            b->vel.y += accel.y * dt;
        } else {
            b->vel = vec_add(b->vel, vec_scale(accel, dt));
        }
    }
}
