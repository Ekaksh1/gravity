# Gravity Simulator

A realistic 3D gravity simulation built with C++ and OpenGL that models our solar system with accurate physics and stunning visualizations.

## Features

### Core Physics
- **N-body gravity simulation** using Newton's law of universal gravitation
- **Accurate celestial mechanics** with real orbital dynamics
- **Collision detection and resolution** - bodies merge when colliding
- **Realistic planet rotation** with actual angular velocities
- **Spacetime warping visualization** - grid bends near massive objects

### Visualization
- **3D OpenGL rendering** with smooth camera controls
- **Dynamic grid system** that warps based on gravitational influence
- **Procedural planet textures** with realistic surface patterns
- **Planetary rings** (Saturn included)
- **Realistic lighting and shading**
- **Trail visualization** for planetary orbits
- **Debug gravity vectors** for physics analysis

### Solar System
- Sun (star with glow effect)
- Mercury, Venus, Earth, Mars
- Jupiter, Saturn (with rings), Uranus, Neptune
- Accurate masses, densities, and orbital parameters

## Controls

| Key | Action |
|-----|--------|
| **W** | Move forward |
| **S** | Move backward |
| **A** | Strafe left |
| **D** | Strafe right |
| **Space** | Move up |
| **Left Shift** | Move down |
| **Mouse** | Look around (disabled cursor) |
| **Scroll** | Zoom in/out |
| **K** | Toggle pause |
| **Q / Esc** | Quit |

### Object Placement
| Control | Action |
|---------|--------|
| **Left Click** | Place/initialize new object |
| **Arrow Keys** | Move object position |
| **Right Click + Hold** | Increase object mass |

## Building

### Requirements
- MinGW (GCC compiler)
- GLFW3
- GLEW
- OpenGL 3.3+
- GLM (math library)

### Build Command
```bash
g++ -std=c++17 -g -DGLEW_STATIC gravity_sim.cpp -o gravity_sim.exe \
    -IC:/MinGW/include -LC:/MinGW/lib \
    -lglfw3dll -lglew32s -lopengl32 -lgdi32 -luser32 -lkernel32 -lshell32
```

### Run
```bash
./gravity_sim.exe
```

## Project Structure

```
gravity/
├── gravity_sim.cpp          # Main simulation and rendering loop
├── gravity_object.h         # Object class definition
├── gl_utils.h              # OpenGL utility functions
├── grid_utils.h            # Grid vertex generation and warping
├── 3D_test.cpp             # Alternative test file
├── Makefile                # Build configuration
└── README.md               # This file
```

## Key Implementation Details

### Gravity Calculation
Uses Schwarzschild metric for realistic spacetime warping:
```
rs = (2 * G * M) / (c^2)
warp_depth = 2 * sqrt(rs * (distance - rs))
```

### Grid Warping
The grid deforms based on gravitational influence:
- **Sun**: Larger warp radius (8000 units), full strength
- **Planets**: Smaller warp radius (3500 units), 30% strength
- Creates visual representation of spacetime curvature

### Planet Rotation
Each planet rotates at realistic rates around the Y-axis:
- Earth: 1 rotation per ~86,400 seconds
- Jupiter: ~10 hours per rotation
- Venus: Rotates backwards (retrograde)
- Uranus: Rotates backwards

### Camera System
- Free-look camera with mouse control
- Framebuffer size callback for responsive fullscreen
- Dynamic viewport adjustment

## Physics Constants

- **G** (Gravitational constant): 6.67430e-11 m³/(kg·s²)
- **c** (Speed of light): 3e8 m/s
- **Meters per world unit**: 1000
- **Simulation speed**: 18x real-time

## Performance Features

- Dynamic delta-time capping (max 0.05s)
- Efficient collision detection
- Optimized grid generation with camera-relative positioning
- Telemetry output every 0.5 seconds

## Telemetry Output

Real-time display of:
- Simulation time
- Number of bodies
- Simulation state (RUNNING/PAUSED)
- Per-body statistics:
  - Mass
  - Distance to Sun
  - Orbital speed
  - Gravity magnitude
  - Position coordinates

## Future Enhancements

- [ ] Realistic atmospheric physics
- [ ] Tidal forces
- [ ] Lagrange points visualization
- [ ] Black hole rendering
- [ ] Time acceleration slider
- [ ] Save/load simulation states
- [ ] Custom object creation UI
- [ ] Performance metrics overlay

## License

This project is open source. Feel free to use, modify, and distribute.

## Credits

Built with:
- **C++17** - Programming language
- **OpenGL 3.3** - Graphics rendering
- **GLFW3** - Window and input management
- **GLEW** - OpenGL extensions
- **GLM** - Mathematics library

## Contributing

Found a bug or want to add a feature? Contributions are welcome! Feel free to fork and submit pull requests.

---

**Enjoy exploring the cosmos!** 🌍🪐✨
