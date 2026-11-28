#ifndef PHYSICS_H
#define PHYSICS_H

#include <stdbool.h>
#include "math_vec.h"

typedef struct {
    Vec3 pos;
    Vec3 vel;
    float radius;
    float mass;
    float restitution; // Bounciness (0.0 to 1.0)
    char symbol;       // For terminal rendering
} Body;

typedef struct {
    Body *bodies;
    int count;
    int capacity;
    bool is_3d;
    Vec3 bounds;       // Half-extents of simulation box
    Vec3 gravity;
} SimWorld;

SimWorld* world_create(int capacity, bool is_3d, Vec3 bounds);
void world_destroy(SimWorld *w);
void world_add_body(SimWorld *w, Body b);
void world_step(SimWorld *w, float dt);
void world_apply_shake(SimWorld *w, Vec3 accel, float dt);

#endif
