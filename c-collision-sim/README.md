# C Collision Simulator (2D / 3D)

A lightweight rigid-body collision simulator written in C11 featuring decoupled physics, orthographic 3D projection, window-shake inertia physics, and dual rendering backends (Terminal ASCII/ANSI & SDL2 Window).

## Dependencies
- `gcc` or `clang`
- `libsdl2-dev` (Ubuntu/Debian) or `sdl2` (Homebrew/MSYS2)

## Build & Run
```bash
make
./collision_sim              # 2D Window mode
./collision_sim --3d         # 3D Orthographic Window mode
./collision_sim --term       # 2D Terminal mode
./collision_sim --3d --term  # 3D Orthographic Terminal mode
```

## Controls (Window Mode)
- **Arrow Keys / WASD**: Orbit orthographic camera in 3D mode
- **R**: Reset 3D camera angle
- **Drag / Shake Window**: Applies inertial force to the bodies inside
- **Esc**: Quit
